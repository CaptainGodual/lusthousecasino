#include "LustHouseGameInstance.h"

#include "Dom/JsonObject.h"
#include "JsonObjectConverter.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    const FString SaveSlot = TEXT("LustHouse_Slot_01");
    const FName CheckedIn(TEXT("Lobby.CheckedIn"));

    template<typename RowType>
    UDataTable* LoadTable(UObject* Owner, const TCHAR* RelativePath)
    {
        const FString Path = FPaths::Combine(FPaths::ProjectContentDir(), RelativePath);
        UDataTable* Table = NewObject<UDataTable>(Owner);
        Table->RowStruct = RowType::StaticStruct();
        FString Json;
        TArray<TSharedPtr<FJsonValue>> Rows;
        if (!FFileHelper::LoadFileToString(Json, *Path) ||
            !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Rows))
        {
            UE_LOG(LogTemp, Error, TEXT("Could not load lobby data from %s"), *Path);
            return Table;
        }

        for (const TSharedPtr<FJsonValue>& Value : Rows)
        {
            const TSharedPtr<FJsonObject>* Object = nullptr;
            FString Name;
            RowType Row;
            if (Value->TryGetObject(Object) && (*Object)->TryGetStringField(TEXT("Name"), Name) &&
                !Name.IsEmpty() && FJsonObjectConverter::JsonObjectToUStruct(Object->ToSharedRef(), &Row))
            {
                Table->AddRow(FName(*Name), Row);
            }
            else
            {
                UE_LOG(LogTemp, Error, TEXT("Invalid row in %s"), *Path);
            }
        }
        return Table;
    }
}

void ULustHouseGameInstance::Init()
{
    Super::Init();
    Ingredients = LoadTable<FIngredientData>(this, TEXT("Data/Ingredients/DT_Ingredients.json"));
    VIPTiers = LoadTable<FVIPTierData>(this, TEXT("Data/Economy/DT_VIPTiers.json"));
    Cutaways = LoadTable<FCutawayData>(this, TEXT("Data/Media/DT_Cutaways.json"));

    const bool bExistingSave = UGameplayStatics::DoesSaveGameExist(SaveSlot, 0);
    if (bExistingSave)
    {
        ActiveSaveGame = Cast<ULustHouseSave>(UGameplayStatics::LoadGameFromSlot(SaveSlot, 0));
        bCanWriteSave = ActiveSaveGame != nullptr;
        if (!bCanWriteSave)
        {
            UE_LOG(LogTemp, Error, TEXT("Existing Lust House save could not be loaded. This session will not overwrite it."));
        }
    }
    if (!ActiveSaveGame)
    {
        ActiveSaveGame = NewObject<ULustHouseSave>(this);
    }
    RefreshTier();
    if (!bExistingSave)
    {
        RequestSave();
    }
}

void ULustHouseGameInstance::Shutdown()
{
    if (SaveTicker.IsValid())
    {
        FTSTicker::GetCoreTicker().RemoveTicker(SaveTicker);
        FlushSave(0);
    }
    Super::Shutdown();
}

void ULustHouseGameInstance::RefreshTier()
{
    int32 BestThreshold = INDEX_NONE;
    ActiveSaveGame->CurrentVIPTier = EVIPTier::Guest;
    VIPTiers->ForeachRow<FVIPTierData>(TEXT("VIP tier"),
        [this, &BestThreshold](const FName&, const FVIPTierData& Row)
        {
            if (Row.MinTokensRequired > BestThreshold && Row.MinTokensRequired <= ActiveSaveGame->VIPTokens)
            {
                BestThreshold = Row.MinTokensRequired;
                ActiveSaveGame->CurrentVIPTier = Row.TierEnum;
            }
        });
}

bool ULustHouseGameInstance::ModifyVIPTokens(int32 Delta)
{
    const int64 Total = static_cast<int64>(ActiveSaveGame->VIPTokens) + Delta;
    if (Total < 0 || Total > MAX_int32)
    {
        return false;
    }
    ActiveSaveGame->VIPTokens = static_cast<int32>(Total);
    RefreshTier();
    OnVIPTokensChanged.Broadcast(ActiveSaveGame->VIPTokens, Delta);
    RequestSave();
    return true;
}

bool ULustHouseGameInstance::UnlockCutaway(FName CutawayID)
{
    const FCutawayData* Row = Cutaways->FindRow<FCutawayData>(CutawayID, TEXT("Unlock cutaway"), false);
    if (!Row || ActiveSaveGame->UnlockedCutawayIDs.Contains(CutawayID))
    {
        return false;
    }
    ActiveSaveGame->UnlockedCutawayIDs.Add(CutawayID);
    const int32 Reward = FMath::Clamp(Row->FirstUnlockTokenBonus, 0, MAX_int32 - ActiveSaveGame->VIPTokens);
    ModifyVIPTokens(Reward);
    OnCutawayUnlocked.Broadcast(CutawayID, Row->VideoSource);
    return true;
}

void ULustHouseGameInstance::SyncCharacterChemistry(FName CharacterID, FChemistryProfile Profile, bool bBurnedOut)
{
    ActiveSaveGame->CharacterChemistryMap.Add(CharacterID, Profile);
    if (bBurnedOut)
    {
        ActiveSaveGame->BurnedOutCharacters.Add(CharacterID);
    }
    else
    {
        ActiveSaveGame->BurnedOutCharacters.Remove(CharacterID);
    }
    OnChemistrySaved.Broadcast(CharacterID, Profile);
    RequestSave();
}

FChemistryProfile ULustHouseGameInstance::GetSavedChemistry(FName CharacterID) const
{
    return ActiveSaveGame->CharacterChemistryMap.FindRef(CharacterID);
}

bool ULustHouseGameInstance::HasAccess(FName AccessTag) const
{
    bool bGranted = false;
    VIPTiers->ForeachRow<FVIPTierData>(TEXT("Lobby access"),
        [this, AccessTag, &bGranted](const FName&, const FVIPTierData& Row)
        {
            bGranted |= Row.MinTokensRequired <= ActiveSaveGame->VIPTokens &&
                (Row.UnlockedAccessTags.Contains(AccessTag) ||
                 Row.UnlockedAccessTags.Contains(FName(TEXT("Access.AllAreas"))));
        });
    return bGranted;
}

bool ULustHouseGameInstance::CheckIn()
{
    if (ActiveSaveGame->CompletedStoryFlags.Contains(CheckedIn))
    {
        return false;
    }
    ActiveSaveGame->CompletedStoryFlags.Add(CheckedIn);
    RequestSave();
    return true;
}

void ULustHouseGameInstance::RequestSave()
{
    if (SaveTicker.IsValid())
    {
        FTSTicker::GetCoreTicker().RemoveTicker(SaveTicker);
    }
    SaveTicker = FTSTicker::GetCoreTicker().AddTicker(
        FTickerDelegate::CreateUObject(this, &ULustHouseGameInstance::FlushSave), 0.5f);
}

bool ULustHouseGameInstance::FlushSave(float)
{
    SaveTicker.Reset();
    ActiveSaveGame->SaveTimestamp = FDateTime::UtcNow();
    OnSaveCompleted.Broadcast(bCanWriteSave && UGameplayStatics::SaveGameToSlot(ActiveSaveGame, SaveSlot, 0));
    return false;
}
