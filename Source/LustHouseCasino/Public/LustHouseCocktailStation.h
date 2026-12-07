#pragma once

#include "GameFramework/Actor.h"
#include "UObject/Interface.h"
#include "LustHouseTypes.h"
#include "LustHouseCocktailStation.generated.h"

class ULustHouseChemistry;

UINTERFACE(BlueprintType)
class ULustHouseInteractable : public UInterface
{
    GENERATED_BODY()
};

class ILustHouseInteractable
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
    void Interact(AActor* InteractingActor);
};

UCLASS(Abstract, Blueprintable)
class ALustHouseMiniGame : public AActor, public ILustHouseInteractable
{
    GENERATED_BODY()
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBarStateChanged, EBarState, State);

UCLASS(Blueprintable)
class ALustHouseCocktailStation : public ALustHouseMiniGame
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<ULustHouseChemistry> TargetChemistry;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FText OrderHint;
    UPROPERTY(BlueprintReadOnly) EBarState State = EBarState::Idle;
    UPROPERTY(BlueprintAssignable) FBarStateChanged OnBarStateChanged;

    virtual void Interact_Implementation(AActor* InteractingActor) override;

    UFUNCTION(BlueprintCallable) bool BeginBuild();
    UFUNCTION(BlueprintCallable) bool SelectIngredient(FName RowID);
    UFUNCTION(BlueprintCallable) bool BeginPour();
    UFUNCTION(BlueprintCallable) bool FinishPour(bool bHitSweetSpot);
    UFUNCTION(BlueprintCallable) EChemistryReaction Serve(float ShakeQuality, bool bOverShaken);
    UFUNCTION(BlueprintCallable) void ResetStation();

private:
    void SetState(EBarState NewState);

    TMap<EIngredientCategory, FName> SelectedIngredients;
    FChemistryProfile DrinkDelta;
    int32 TokenCost = 0;
    float PourMultiplier = 1.f;
    bool bPourFinished = false;
};
