#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "MediaSource.h"
#include "LustHouseTypes.generated.h"

UENUM(BlueprintType)
enum class EIngredientCategory : uint8 { BaseSpirit, Mixer, Modifier, Garnish };

UENUM(BlueprintType)
enum class EChemistryReaction : uint8 { Neutral, Pleased, SignatureMatch, Overwhelmed };

UENUM(BlueprintType)
enum class EBarState : uint8 { Idle, OrderIntro, BuildDrink, PourAndShake, ServeAndCutaway };

UENUM(BlueprintType)
enum class EVIPTier : uint8 { Guest, HighRoller, VelvetVIP, InnerCircle };

USTRUCT(BlueprintType)
struct FChemistryProfile
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Sweetness = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Potency = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Spark = 0;

    FVector AsVector() const { return FVector(Sweetness, Potency, Spark); }
};

USTRUCT(BlueprintType)
struct FIngredientData : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) FText DisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) EIngredientCategory Category = EIngredientCategory::BaseSpirit;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UTexture2D> Icon;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor GlassLiquidColor = FLinearColor::White;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FChemistryProfile ChemistryDelta;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 VIPTokenCost = 0;
};

USTRUCT(BlueprintType)
struct FCharacterChemistryTarget
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName CharacterID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FChemistryProfile IdealMin;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FChemistryProfile IdealMax;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FChemistryProfile BurnoutThreshold;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName SignatureCutawayID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UMediaSource> SignatureCutawayVideo;
};

USTRUCT(BlueprintType)
struct FCutawayData : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) FText DisplayTitle;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName CharacterID;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Description;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UTexture2D> Thumbnail;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FText LockedHint;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UMediaSource> VideoSource;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 FirstUnlockTokenBonus = 0;
};

USTRUCT(BlueprintType)
struct FVIPTierData : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) EVIPTier TierEnum = EVIPTier::Guest;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FText TierDisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 MinTokensRequired = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor TierBadgeColor = FLinearColor::White;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float FloorPayoutMultiplier = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> UnlockedAccessTags;
};
