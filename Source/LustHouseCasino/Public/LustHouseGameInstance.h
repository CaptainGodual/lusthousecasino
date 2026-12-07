#pragma once

#include "Containers/Ticker.h"
#include "Engine/GameInstance.h"
#include "GameFramework/SaveGame.h"
#include "LustHouseTypes.h"
#include "LustHouseGameInstance.generated.h"

UCLASS()
class ULustHouseSave : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintReadOnly, SaveGame) FDateTime SaveTimestamp;
    UPROPERTY(BlueprintReadOnly, SaveGame) EVIPTier CurrentVIPTier = EVIPTier::Guest;
    UPROPERTY(BlueprintReadOnly, SaveGame) int32 CashBalance = 0;
    UPROPERTY(BlueprintReadOnly, SaveGame) int32 VIPTokens = 10;
    UPROPERTY(BlueprintReadOnly, SaveGame) TMap<FName, FChemistryProfile> CharacterChemistryMap;
    UPROPERTY(BlueprintReadOnly, SaveGame) TSet<FName> BurnedOutCharacters;
    UPROPERTY(BlueprintReadOnly, SaveGame) TSet<FName> UnlockedCutawayIDs;
    UPROPERTY(BlueprintReadOnly, SaveGame) TMap<FName, int32> OwnedInventoryItems;
    UPROPERTY(BlueprintReadOnly, SaveGame) TSet<FName> CompletedStoryFlags;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FVIPTokensChanged, int32, NewTotal, int32, Delta);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FChemistrySaved, FName, CharacterID, FChemistryProfile, Profile);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCutawayUnlocked, FName, CutawayID, TSoftObjectPtr<UMediaSource>, Media);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSaveCompleted, bool, bSuccess);

UCLASS()
class ULustHouseGameInstance : public UGameInstance
{
    GENERATED_BODY()

public:
    virtual void Init() override;
    virtual void Shutdown() override;

    UPROPERTY(BlueprintReadOnly) TObjectPtr<ULustHouseSave> ActiveSaveGame;
    UPROPERTY(BlueprintReadOnly) TObjectPtr<UDataTable> Ingredients;
    UPROPERTY(BlueprintReadOnly) TObjectPtr<UDataTable> VIPTiers;
    UPROPERTY(BlueprintReadOnly) TObjectPtr<UDataTable> Cutaways;

    UPROPERTY(BlueprintAssignable) FVIPTokensChanged OnVIPTokensChanged;
    UPROPERTY(BlueprintAssignable) FChemistrySaved OnChemistrySaved;
    UPROPERTY(BlueprintAssignable) FCutawayUnlocked OnCutawayUnlocked;
    UPROPERTY(BlueprintAssignable) FSaveCompleted OnSaveCompleted;

    UFUNCTION(BlueprintCallable) bool ModifyVIPTokens(int32 Delta);
    UFUNCTION(BlueprintCallable) bool UnlockCutaway(FName CutawayID);
    UFUNCTION(BlueprintCallable) void SyncCharacterChemistry(FName CharacterID, FChemistryProfile Profile, bool bBurnedOut);
    UFUNCTION(BlueprintPure) FChemistryProfile GetSavedChemistry(FName CharacterID) const;
    UFUNCTION(BlueprintPure) bool HasAccess(FName AccessTag) const;
    UFUNCTION(BlueprintCallable) bool CheckIn();

private:
    void RefreshTier();
    void RequestSave();
    bool FlushSave(float DeltaTime);

    FTSTicker::FDelegateHandle SaveTicker;
    bool bCanWriteSave = true;
};
