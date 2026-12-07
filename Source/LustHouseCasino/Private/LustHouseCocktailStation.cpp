#include "LustHouseCocktailStation.h"

#include "LustHouseChemistry.h"
#include "LustHouseGameInstance.h"

void ALustHouseCocktailStation::Interact_Implementation(AActor*)
{
    if (State == EBarState::Idle && IsValid(TargetChemistry))
    {
        SetState(EBarState::OrderIntro);
    }
}

bool ALustHouseCocktailStation::BeginBuild()
{
    if (State != EBarState::OrderIntro)
    {
        return false;
    }
    SetState(EBarState::BuildDrink);
    return true;
}

bool ALustHouseCocktailStation::SelectIngredient(FName RowID)
{
    const auto* Game = Cast<ULustHouseGameInstance>(GetGameInstance());
    if (State != EBarState::BuildDrink || !Game)
    {
        return false;
    }
    const auto* Row = Game->Ingredients->FindRow<FIngredientData>(RowID, TEXT("Build drink"), false);
    if (!Row)
    {
        return false;
    }
    SelectedIngredients.Add(Row->Category, RowID);
    return true;
}

bool ALustHouseCocktailStation::BeginPour()
{
    const auto* Game = Cast<ULustHouseGameInstance>(GetGameInstance());
    if (State != EBarState::BuildDrink || SelectedIngredients.Num() != 4 || !Game)
    {
        return false;
    }

    DrinkDelta = FChemistryProfile();
    int64 TotalCost = 0;
    for (const auto& Selection : SelectedIngredients)
    {
        const auto* Row = Game->Ingredients->FindRow<FIngredientData>(Selection.Value, TEXT("Pour drink"), false);
        if (!Row)
        {
            return false;
        }
        DrinkDelta.Sweetness += Row->ChemistryDelta.Sweetness;
        DrinkDelta.Potency += Row->ChemistryDelta.Potency;
        DrinkDelta.Spark += Row->ChemistryDelta.Spark;
        TotalCost += FMath::Max(0, Row->VIPTokenCost);
    }
    if (TotalCost > Game->ActiveSaveGame->VIPTokens)
    {
        return false;
    }
    TokenCost = static_cast<int32>(TotalCost);
    SetState(EBarState::PourAndShake);
    return true;
}

bool ALustHouseCocktailStation::FinishPour(bool bHitSweetSpot)
{
    if (State != EBarState::PourAndShake || bPourFinished)
    {
        return false;
    }
    PourMultiplier = bHitSweetSpot ? 1.15f : 0.85f;
    bPourFinished = true;
    return true;
}

EChemistryReaction ALustHouseCocktailStation::Serve(float ShakeQuality, bool bOverShaken)
{
    auto* Game = Cast<ULustHouseGameInstance>(GetGameInstance());
    if (State != EBarState::PourAndShake || !bPourFinished || !IsValid(TargetChemistry) ||
        !TargetChemistry->CharacterData || TargetChemistry->CharacterData->Target.CharacterID.IsNone() ||
        !Game || Game->ActiveSaveGame->VIPTokens < TokenCost)
    {
        return EChemistryReaction::Neutral;
    }

    SetState(EBarState::ServeAndCutaway);
    if (TokenCost > 0 && !Game->ModifyVIPTokens(-TokenCost))
    {
        ResetStation();
        return EChemistryReaction::Neutral;
    }
    FChemistryProfile ServedDelta = DrinkDelta;
    ServedDelta.Sweetness = ServedDelta.Sweetness * PourMultiplier - (bOverShaken ? 10.f : 0.f);
    ServedDelta.Potency *= PourMultiplier;
    ServedDelta.Spark *= PourMultiplier;
    const EChemistryReaction Reaction = TargetChemistry->ApplyDrinkChemistry(ServedDelta, ShakeQuality);
    ResetStation();
    return Reaction;
}

void ALustHouseCocktailStation::ResetStation()
{
    SelectedIngredients.Reset();
    DrinkDelta = FChemistryProfile();
    TokenCost = 0;
    PourMultiplier = 1.f;
    bPourFinished = false;
    SetState(EBarState::Idle);
}

void ALustHouseCocktailStation::SetState(EBarState NewState)
{
    State = NewState;
    OnBarStateChanged.Broadcast(State);
}
