#include "LustHouseLobby.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "LustHouseGameInstance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
    const FLinearColor Gold(0.87f, 0.64f, 0.35f);
    const FLinearColor Linen(0.91f, 0.87f, 0.81f);
    const FLinearColor Muted(0.67f, 0.62f, 0.60f);
    const FLinearColor Panel(0.025f, 0.014f, 0.023f, 0.96f);
    const FName CheckInFlag(TEXT("Lobby.CheckedIn"));

    TSharedRef<STextBlock> Label(const FText& Text, int32 Size = 13, FLinearColor Color = Linen)
    {
        return SNew(STextBlock).Text(Text).AutoWrapText(true)
            .Font(FCoreStyle::GetDefaultFontStyle(Size >= 20 ? "Bold" : "Regular", Size))
            .ColorAndOpacity(FSlateColor(Color));
    }

    TSharedRef<SButton> Action(const TCHAR* Text, FOnClicked Clicked)
    {
        return SNew(SButton).OnClicked(Clicked).ContentPadding(FMargin(10, 7))
            [Label(FText::FromString(Text), 11, Gold)];
    }

    const FVector CameraPositions[] = {
        FVector(-550, -140, 215), FVector(80, -500, 230),
        FVector(80, 580, 235), FVector(360, 0, 230)
    };
    const FVector CameraTargets[] = {
        FVector(-130, -415, 95), FVector(950, -540, 155),
        FVector(790, 500, 155), FVector(1020, 0, 190)
    };

    void BuildLobby(UWorld& World)
    {
        UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
        UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(
            nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
        if (!Cube || !BaseMaterial)
        {
            UE_LOG(LogTemp, Error, TEXT("Lobby requires the Unreal Engine basic shapes."));
            return;
        }

        auto Block = [&](FVector Position, FVector Dimensions, FLinearColor Color, float Yaw = 0.f)
        {
            AStaticMeshActor* Actor = World.SpawnActor<AStaticMeshActor>(Position, FRotator(0, Yaw, 0));
            UStaticMeshComponent* Mesh = Actor->GetStaticMeshComponent();
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetStaticMesh(Cube);
            Actor->SetActorScale3D(Dimensions / 100.0);
            UMaterialInstanceDynamic* Finish = UMaterialInstanceDynamic::Create(BaseMaterial, Actor);
            Finish->SetVectorParameterValue(TEXT("Color"), Color);
            Mesh->SetMaterial(0, Finish);
        };
        auto Lamp = [&](FVector Position, FLinearColor Color, float Intensity, float Radius)
        {
            APointLight* Actor = World.SpawnActor<APointLight>(Position, FRotator::ZeroRotator);
            UPointLightComponent* Light = CastChecked<UPointLightComponent>(Actor->GetLightComponent());
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetLightColor(Color);
            Light->SetIntensity(Intensity);
            Light->SetAttenuationRadius(Radius);
        };

        const FLinearColor Stone(0.05f, 0.04f, 0.05f);
        const FLinearColor Velvet(0.26f, 0.017f, 0.042f);
        const FLinearColor Brass(0.57f, 0.31f, 0.08f);
        const FLinearColor Wood(0.10f, 0.04f, 0.025f);
        Block({0, 0, -16}, {2400, 1600, 32}, Stone);
        Block({0, 0, 570}, {2400, 1600, 40}, Stone);
        Block({0, -810, 280}, {2400, 40, 560}, Stone);
        Block({0, 810, 280}, {2400, 40, 560}, Stone);
        Block({1190, 0, 280}, {40, 1600, 560}, Wood);
        Block({0, 0, 2}, {2300, 280, 4}, Velvet);
        for (float Side : {-1.f, 1.f})
        {
            Block({0, Side * 143, 4}, {2300, 5, 5}, Brass);
            for (int32 X = -850; X <= 1050; X += 380)
            {
                Block({static_cast<double>(X), Side * 700, 275}, {74, 74, 550}, Wood);
                Block({static_cast<double>(X), Side * 700, 38}, {96, 96, 76}, Brass);
                Block({static_cast<double>(X), Side * 700, 500}, {96, 96, 24}, Brass);
                Block({static_cast<double>(X), Side * 650, 315}, {18, 20, 100}, Gold);
                Lamp({static_cast<double>(X), Side * 592, 315}, FLinearColor(1, 0.54f, 0.27f), 1800, 460);
            }
        }

        // Reception desk, lounge seating, bar counter and penthouse doors.
        Block({-130, -420, 55}, {260, 85, 110}, Wood);
        Block({-130, -420, 113}, {280, 98, 12}, Brass);
        for (double X : {-480.0, 125.0})
        {
            Block({X, 480, 33}, {180, 105, 55}, Velvet);
            Block({X, 524, 66}, {180, 22, 82}, Velvet);
        }
        Block({1070, -520, 148}, {28, 285, 296}, Brass);
        Block({1048, -520, 145}, {30, 256, 290}, Stone);
        Block({1030, -520, 276}, {12, 253, 12}, Gold);
        Lamp({966, -520, 270}, FLinearColor(1.f, 0.70f, 0.32f), 2600, 420);
        Block({730, 520, 54}, {360, 72, 108}, Wood);
        Block({730, 520, 112}, {375, 84, 12}, Brass);
        for (double X : {600.0, 730.0, 860.0})
        {
            Block({X, 405, 35}, {22, 22, 70}, Brass);
            Block({X, 405, 72}, {55, 52, 13}, Velvet);
        }
        Block({1165, 0, 158}, {18, 318, 316}, Brass);
        Block({1152, -76, 151}, {18, 145, 302}, Velvet);
        Block({1152, 76, 151}, {18, 145, 302}, Velvet);
        for (double Y : {-18.0, 18.0})
        {
            Block({1138, Y, 144}, {15, 8, 36}, Brass);
        }
        for (double X : {-510.0, 75.0, 660.0})
        {
            Block({X, 0, 478}, {155, 155, 12}, Brass, 45);
            Block({X, 0, 497}, {8, 8, 110}, Brass);
            Lamp({X, 0, 440}, FLinearColor(1, 0.76f, 0.47f), 7400, 730);
        }
    }
}

ALustHouseLobbyMode::ALustHouseLobbyMode()
{
    DefaultPawnClass = nullptr;
    PlayerControllerClass = ALustHouseLobbyController::StaticClass();
}

void ALustHouseLobbyMode::StartPlay()
{
    BuildLobby(*GetWorld());
    Super::StartPlay();
}

void ALustHouseLobbyController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController() || !GetLocalPlayer() || !GetLocalPlayer()->ViewportClient)
    {
        return;
    }
    const FVector ArrivalPosition(-850, 0, 260);
    LobbyCamera = GetWorld()->SpawnActor<ACameraActor>(ArrivalPosition, FRotator(-3, 0, 0));
    LobbyCamera->GetCameraComponent()->SetFieldOfView(88);
    SetViewTarget(LobbyCamera);
    bAutoManageActiveCameraTarget = false;
    bShowMouseCursor = true;
    SetInputMode(FInputModeUIOnly());

    auto* Game = Cast<ULustHouseGameInstance>(GetGameInstance());
    Game->OnVIPTokensChanged.AddDynamic(this, &ALustHouseLobbyController::WalletChanged);
    Game->OnChemistrySaved.AddDynamic(this, &ALustHouseLobbyController::ChemistryChanged);
    Game->OnCutawayUnlocked.AddDynamic(this, &ALustHouseLobbyController::GalleryChanged);
    LobbyStatus = FText::FromString(Game->ActiveSaveGame->CompletedStoryFlags.Contains(CheckInFlag)
        ? TEXT("Welcome back. Your room preferences are on file.")
        : TEXT("Your shuttle has arrived. Check in at reception."));

    TSharedRef<SHorizontalBox> Destinations = SNew(SHorizontalBox);
    const TCHAR* Stops[] = {TEXT("Reception"), TEXT("Casino entrance"), TEXT("Velvet Bar"), TEXT("VIP elevators")};
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Stops); ++Index)
    {
        Destinations->AddSlot().AutoWidth().Padding(0, 0, 5, 0)
        [Action(Stops[Index], FOnClicked::CreateWeakLambda(this, [this, Index]
        {
            Visit(Index);
            return FReply::Handled();
        }))];
    }

    TSharedRef<SHorizontalBox> Tabs = SNew(SHorizontalBox);
    const TCHAR* TabNames[] = {TEXT("Wallet"), TEXT("Contacts"), TEXT("Gallery"), TEXT("Inventory"), TEXT("Messages")};
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(TabNames); ++Index)
    {
        Tabs->AddSlot().AutoWidth().Padding(0, 0, 2, 0)
        [Action(TabNames[Index], FOnClicked::CreateWeakLambda(this, [this, Index]
        {
            ShowTab(Index);
            return FReply::Handled();
        }))];
    }

    LobbyUI = SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Bottom).Padding(28)
        [
            SNew(SBorder).BorderBackgroundColor(Panel).Padding(20)
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()[Label(FText::FromString(TEXT("LUST HOUSE")), 29, Gold)]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 11)
                    [Label(FText::FromString(TEXT("THE CHEMISTRY CHRONICLES")), 11, Muted)]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)
                [
                    SNew(STextBlock).Text_Lambda([this] { return LobbyStatus; })
                        .Font(FCoreStyle::GetDefaultFontStyle("Regular", 14)).AutoWrapText(true)
                        .ColorAndOpacity(FSlateColor(Linen))
                ]
                + SVerticalBox::Slot().AutoHeight()[Destinations]
            ]
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 28, 24, 28)
        [
            SNew(SBox).WidthOverride(405).HeightOverride(430)
            [
                SNew(SBorder).BorderBackgroundColor(Panel).Padding(18)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
                        [Label(FText::FromString(TEXT("Concierge phone")), 22, Gold)]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)[Tabs]
                    + SVerticalBox::Slot().FillHeight(1)
                        [SNew(SScrollBox) + SScrollBox::Slot()[SAssignNew(PhoneBody, SVerticalBox)]]
                ]
            ]
        ];

    GetLocalPlayer()->ViewportClient->AddViewportWidgetContent(LobbyUI.ToSharedRef());
    ShowTab(0);
}

void ALustHouseLobbyController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (auto* Game = Cast<ULustHouseGameInstance>(GetGameInstance()))
    {
        Game->OnVIPTokensChanged.RemoveDynamic(this, &ALustHouseLobbyController::WalletChanged);
        Game->OnChemistrySaved.RemoveDynamic(this, &ALustHouseLobbyController::ChemistryChanged);
        Game->OnCutawayUnlocked.RemoveDynamic(this, &ALustHouseLobbyController::GalleryChanged);
    }
    if (LobbyUI && GetLocalPlayer() && GetLocalPlayer()->ViewportClient)
    {
        GetLocalPlayer()->ViewportClient->RemoveViewportWidgetContent(LobbyUI.ToSharedRef());
    }
    PhoneBody.Reset();
    LobbyUI.Reset();
    Super::EndPlay(Reason);
}

void ALustHouseLobbyController::Visit(int32 Index)
{
    auto* Game = Cast<ULustHouseGameInstance>(GetGameInstance());
    const TCHAR* Status = TEXT("");
    switch (Index)
    {
    case 0:
        Status = Game->CheckIn() ? TEXT("You're checked in. Explore the casino entrance or the Velvet Bar.")
                                 : TEXT("Reception is available throughout your stay.");
        break;
    case 1:
        Status = TEXT("The casino entrance leads to the main floor.");
        break;
    case 2:
        Status = TEXT("The Velvet Bar serves house cocktails. Top-shelf stock opens at High Roller.");
        break;
    case 3:
        Status = Game->HasAccess(FName(TEXT("Access.PenthouseSuite")))
            ? TEXT("Your Inner Circle credentials grant penthouse access.")
            : TEXT("Penthouse access requires Inner Circle status and 150 VIP tokens.");
        break;
    default:
        return;
    }
    if (IsValid(LobbyCamera))
    {
        LobbyCamera->SetActorLocationAndRotation(CameraPositions[Index],
            (CameraTargets[Index] - CameraPositions[Index]).Rotation());
    }
    LobbyStatus = FText::FromString(Status);
    ShowTab(ActiveTab);
}

void ALustHouseLobbyController::ShowTab(int32 Index)
{
    if (!PhoneBody)
    {
        return;
    }

    ActiveTab = Index;
    PhoneBody->ClearChildren();
    const auto* Game = Cast<ULustHouseGameInstance>(GetGameInstance());
    const ULustHouseSave* Save = Game->ActiveSaveGame;
    auto Add = [this](const FText& Text, int32 Size = 13, FLinearColor Color = Linen)
    {
        PhoneBody->AddSlot().AutoHeight().Padding(0, 0, 0, 9)[Label(Text, Size, Color)];
    };
    auto Meter = [this](float Fraction)
    {
        PhoneBody->AddSlot().AutoHeight().Padding(0, 0, 0, 12)
        [
            SNew(SBox).HeightOverride(7)
            [SNew(SProgressBar).Percent(FMath::Clamp(Fraction, 0.f, 1.f)).FillColorAndOpacity(Gold)]
        ];
    };

    switch (Index)
    {
    case 0:
    {
        const FVIPTierData* Current = nullptr;
        const FVIPTierData* Next = nullptr;
        Game->VIPTiers->ForeachRow<FVIPTierData>(TEXT("Wallet"),
            [&](const FName&, const FVIPTierData& Row)
            {
                if (Row.TierEnum == Save->CurrentVIPTier) Current = &Row;
                if (Row.MinTokensRequired > Save->VIPTokens &&
                    (!Next || Row.MinTokensRequired < Next->MinTokensRequired)) Next = &Row;
            });
        Add(Current ? Current->TierDisplayName : FText::FromString(TEXT("Casino Guest")), 23, Gold);
        Add(FText::FromString(FString::Printf(TEXT("Cash  %d    |    VIP tokens  %d"), Save->CashBalance, Save->VIPTokens)));
        if (Current && Next)
        {
            Add(FText::FromString(FString::Printf(TEXT("%d tokens to %s"),
                Next->MinTokensRequired - Save->VIPTokens, *Next->TierDisplayName.ToString())), 12, Muted);
            Meter(static_cast<float>(Save->VIPTokens - Current->MinTokensRequired) /
                (Next->MinTokensRequired - Current->MinTokensRequired));
        }
        if (Current)
        {
            for (const FName& Tag : Current->UnlockedAccessTags)
            {
                Add(FText::FromName(Tag), 11, Muted);
            }
        }
        break;
    }
    case 1:
    {
        const FName Mint(TEXT("Char_Mint"));
        const FChemistryProfile Profile = Game->GetSavedChemistry(Mint);
        Add(FText::FromString(TEXT("Mint")), 23, Gold);
        if (Save->BurnedOutCharacters.Contains(Mint))
        {
            Add(FText::FromString(TEXT("Overwhelmed")), 13, FLinearColor(1, 0.40f, 0.40f));
        }
        for (const auto& Axis : {TPair<const TCHAR*, float>(TEXT("Sweetness"), Profile.Sweetness),
            TPair<const TCHAR*, float>(TEXT("Potency"), Profile.Potency),
            TPair<const TCHAR*, float>(TEXT("Spark"), Profile.Spark)})
        {
            Add(FText::FromString(FString::Printf(TEXT("%s  %.0f / 100"), Axis.Key, Axis.Value)));
            Meter(Axis.Value / 100.f);
        }
        break;
    }
    case 2:
        Game->Cutaways->ForeachRow<FCutawayData>(TEXT("Gallery"), [&](const FName& ID, const FCutawayData& Row)
        {
            Add(Row.DisplayTitle, 14, Gold);
            Add(Save->UnlockedCutawayIDs.Contains(ID) ? FText::FromString(TEXT("Unlocked")) : Row.LockedHint,
                11, Muted);
        });
        break;
    case 3:
        if (Save->OwnedInventoryItems.IsEmpty())
        {
            Add(FText::FromString(TEXT("Your inventory is empty.")));
        }
        for (const auto& Item : Save->OwnedInventoryItems)
        {
            const FIngredientData* Row = Game->Ingredients->FindRow<FIngredientData>(Item.Key, TEXT("Inventory"), false);
            const FString Name = Row ? Row->DisplayName.ToString() : Item.Key.ToString();
            Add(FText::FromString(FString::Printf(TEXT("%s  x%d"), *Name, Item.Value)));
        }
        break;
    case 4:
        Add(FText::FromString(TEXT("Concierge")), 20, Gold);
        Add(FText::FromString(Save->CompletedStoryFlags.Contains(CheckInFlag)
            ? TEXT("You're checked in. Visit the casino entrance or ask about house cocktails at the Velvet Bar.")
            : TEXT("Welcome to Lust House. Check in at the reception desk.")));
        break;
    }
}

void ALustHouseLobbyController::WalletChanged(int32, int32)
{
    if (ActiveTab == 0) ShowTab(0);
}

void ALustHouseLobbyController::ChemistryChanged(FName, FChemistryProfile)
{
    if (ActiveTab == 1) ShowTab(1);
}

void ALustHouseLobbyController::GalleryChanged(FName CutawayID, TSoftObjectPtr<UMediaSource>)
{
    const auto* Game = Cast<ULustHouseGameInstance>(GetGameInstance());
    if (const auto* Row = Game->Cutaways->FindRow<FCutawayData>(CutawayID, TEXT("Gallery notification"), false))
    {
        LobbyStatus = FText::Format(FText::FromString(TEXT("Gallery unlocked: {0}")), Row->DisplayTitle);
    }
    if (ActiveTab == 2) ShowTab(2);
}
