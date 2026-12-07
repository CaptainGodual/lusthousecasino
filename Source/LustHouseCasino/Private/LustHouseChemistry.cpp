#include "LustHouseChemistry.h"

#include "Engine/World.h"
#include "LustHouseGameInstance.h"

void ULustHouseChemistry::BeginPlay()
{
    Super::BeginPlay();
    const auto* Game = GetWorld()->GetGameInstance<ULustHouseGameInstance>();
    if (Game && CharacterData)
    {
        const FName ID = CharacterData->Target.CharacterID;
        CurrentChemistry = Game->GetSavedChemistry(ID);
        bIsBurnedOut = Game->ActiveSaveGame->BurnedOutCharacters.Contains(ID);
    }
}

EChemistryReaction ULustHouseChemistry::ApplyDrinkChemistry(FChemistryProfile Delta, float ShakeQualityMultiplier)
{
    if (!CharacterData || CharacterData->Target.CharacterID.IsNone())
    {
        return EChemistryReaction::Neutral;
    }

    const FVector Previous = CurrentChemistry.AsVector();
    CurrentChemistry.Sweetness = FMath::Clamp(CurrentChemistry.Sweetness + Delta.Sweetness, 0.f, 100.f);
    CurrentChemistry.Potency = FMath::Clamp(CurrentChemistry.Potency + Delta.Potency, 0.f, 100.f);
    CurrentChemistry.Spark = FMath::Clamp(
        CurrentChemistry.Spark + Delta.Spark * FMath::Clamp(ShakeQualityMultiplier, 0.8f, 1.25f), 0.f, 100.f);

    const FCharacterChemistryTarget& Target = CharacterData->Target;
    const FVector Current = CurrentChemistry.AsVector();
    const FVector Minimum = Target.IdealMin.AsVector();
    const FVector Maximum = Target.IdealMax.AsVector();
    const FVector Threshold = Target.BurnoutThreshold.AsVector();
    const FVector Midpoint = (Minimum + Maximum) * 0.5;
    FName ExceededAxis;
    if (Current.X > Threshold.X) ExceededAxis = FName(TEXT("Sweetness"));
    else if (Current.Y > Threshold.Y) ExceededAxis = FName(TEXT("Potency"));
    else if (Current.Z > Threshold.Z) ExceededAxis = FName(TEXT("Spark"));
    bIsBurnedOut = !ExceededAxis.IsNone();

    EChemistryReaction Reaction = EChemistryReaction::Neutral;
    if (bIsBurnedOut)
    {
        Reaction = EChemistryReaction::Overwhelmed;
    }
    else if (FBox(Minimum, Maximum).IsInsideOrOn(Current))
    {
        Reaction = EChemistryReaction::SignatureMatch;
    }
    else if (FVector::DistSquared(Current, Midpoint) < FVector::DistSquared(Previous, Midpoint))
    {
        Reaction = EChemistryReaction::Pleased;
    }

    auto* Game = GetWorld()->GetGameInstance<ULustHouseGameInstance>();
    if (Game)
    {
        Game->SyncCharacterChemistry(Target.CharacterID, CurrentChemistry, bIsBurnedOut);
    }
    if (bIsBurnedOut)
    {
        OnBurnoutTriggered.Broadcast(ExceededAxis);
    }
    else if (Reaction == EChemistryReaction::SignatureMatch && !Target.SignatureCutawayID.IsNone())
    {
        if (Game)
        {
            Game->UnlockCutaway(Target.SignatureCutawayID);
        }
        OnSignatureMatchTriggered.Broadcast(Target.SignatureCutawayID, Target.SignatureCutawayVideo);
    }
    OnChemistryUpdated.Broadcast(CurrentChemistry, Reaction);
    return Reaction;
}

ALustHouseCharacter::ALustHouseCharacter()
{
    Chemistry = CreateDefaultSubobject<ULustHouseChemistry>(TEXT("Chemistry"));
}
