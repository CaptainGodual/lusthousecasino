#pragma once

#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "LustHouseTypes.h"
#include "LustHouseLobby.generated.h"

class ACameraActor;
class SWidget;
class SVerticalBox;

UCLASS()
class ALustHouseLobbyController : public APlayerController
{
    GENERATED_BODY()

public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    void ShowTab(int32 Index);
    void Visit(int32 Index);

    UFUNCTION() void WalletChanged(int32 Total, int32 Delta);
    UFUNCTION() void ChemistryChanged(FName CharacterID, FChemistryProfile Profile);
    UFUNCTION() void GalleryChanged(FName CutawayID, TSoftObjectPtr<UMediaSource> Media);

    UPROPERTY() TObjectPtr<ACameraActor> LobbyCamera;
    TSharedPtr<SWidget> LobbyUI;
    TSharedPtr<SVerticalBox> PhoneBody;
    int32 ActiveTab = 0;
    bool bShowPhone = false;
    FText LobbyStatus;
};

UCLASS()
class ALustHouseLobbyMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ALustHouseLobbyMode();
    virtual void StartPlay() override;
};
