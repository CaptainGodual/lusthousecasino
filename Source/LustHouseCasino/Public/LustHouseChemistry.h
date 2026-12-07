#pragma once

#include "Components/ActorComponent.h"
#include "Engine/DataAsset.h"
#include "GameFramework/Character.h"
#include "LustHouseTypes.h"
#include "LustHouseChemistry.generated.h"

UCLASS(BlueprintType)
class ULustHouseCharacterProfile : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly) FCharacterChemistryTarget Target;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FChemistryUpdated, FChemistryProfile, Profile, EChemistryReaction, Reaction);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSignatureMatch, FName, CutawayID, TSoftObjectPtr<UMediaSource>, Media);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBurnoutTriggered, FName, Axis);

UCLASS(ClassGroup=(LustHouse), meta=(BlueprintSpawnableComponent))
class ULustHouseChemistry : public UActorComponent
{
    GENERATED_BODY()

public:
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<ULustHouseCharacterProfile> CharacterData;
    UPROPERTY(BlueprintReadOnly) FChemistryProfile CurrentChemistry;
    UPROPERTY(BlueprintReadOnly) bool bIsBurnedOut = false;
    UPROPERTY(BlueprintAssignable) FChemistryUpdated OnChemistryUpdated;
    UPROPERTY(BlueprintAssignable) FSignatureMatch OnSignatureMatchTriggered;
    UPROPERTY(BlueprintAssignable) FBurnoutTriggered OnBurnoutTriggered;

    UFUNCTION(BlueprintCallable) EChemistryReaction ApplyDrinkChemistry(FChemistryProfile Delta, float ShakeQualityMultiplier = 1);
};

UCLASS(Blueprintable)
class ALustHouseCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    ALustHouseCharacter();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<ULustHouseChemistry> Chemistry;
};
