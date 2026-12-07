#include "LustHouseLobby.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "LustHouseCasinoFloor.h"
#include "LustHouseGameInstance.h"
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

    enum class EStop { Entrance, Slots, Blackjack, Roulette, Bar, Tickets, Reception, Hotel };

    struct FCasinoView
    {
        EStop Stop;
        const TCHAR* Label;
        const TCHAR* Description;
        FVector Position;
        FVector Focus;
    };

    const FCasinoView CasinoViews[] = {
        {EStop::Entrance, TEXT("Entrance"), TEXT("The chandelier marks the crossing to the gaming floor."),
            {-1880, 0, 179}, {-720, 0, 290}},
        {EStop::Slots, TEXT("Slots"), TEXT("Two banks of slot machines fill the west wing."),
            {-280, -2280, 182}, {960, -1590, 135}},
        {EStop::Blackjack, TEXT("Blackjack"), TEXT("Four blackjack tables line the north room."),
            {-240, -65, 185}, {980, -45, 105}},
        {EStop::Roulette, TEXT("Roulette"), TEXT("Four roulette tables sit east of blackjack."),
            {-240, 1100, 185}, {990, 1200, 105}},
        {EStop::Bar, TEXT("Velvet Bar"), TEXT("The Velvet Bar serves house cocktails. Top-shelf stock opens at High Roller."),
            {-1860, -1050, 180}, {-1300, -1330, 137}},
        {EStop::Tickets, TEXT("Tickets"), TEXT("The pull ticket booth is east of the entrance aisle."),
            {-1710, 125, 178}, {-1260, 410, 135}},
        {EStop::Reception, TEXT("Check in"), TEXT("Reception is available throughout your stay."),
            {-1825, 1150, 176}, {-1450, 1430, 124}},
        {EStop::Hotel, TEXT("Hotel"), TEXT("The hotel corridor leads to the guest rooms."),
            {-920, 2240, 172}, {530, 2240, 151}},
    };
}

ALustHouseLobbyMode::ALustHouseLobbyMode()
{
    DefaultPawnClass = nullptr;
    PlayerControllerClass = ALustHouseLobbyController::StaticClass();
}

void ALustHouseLobbyMode::StartPlay()
{
    BuildLustHouseCasinoFloor(*GetWorld());
    Super::StartPlay();
}

void ALustHouseLobbyController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController() || !GetLocalPlayer() || !GetLocalPlayer()->ViewportClient)
    {
        return;
    }
    const FCasinoView& Arrival = CasinoViews[0];
    LobbyCamera = GetWorld()->SpawnActor<ACameraActor>(Arrival.Position,
        (Arrival.Focus - Arrival.Position).Rotation());
    if (!LobbyCamera)
    {
        return;
    }
    LobbyCamera->GetCameraComponent()->SetFieldOfView(82);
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

    TSharedRef<SVerticalBox> Destinations = SNew(SVerticalBox);
    constexpr int32 StopsPerRow = 4;
    for (int32 FirstStop = 0; FirstStop < UE_ARRAY_COUNT(CasinoViews); FirstStop += StopsPerRow)
    {
        TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
        const int32 LastStop = FMath::Min(FirstStop + StopsPerRow, static_cast<int32>(UE_ARRAY_COUNT(CasinoViews)));
        for (int32 Index = FirstStop; Index < LastStop; ++Index)
        {
            Row->AddSlot().AutoWidth().Padding(0, 0, 5, 5)
            [Action(CasinoViews[Index].Label, FOnClicked::CreateWeakLambda(this, [this, Index]
            {
                Visit(Index);
                return FReply::Handled();
            }))];
        }
        Destinations->AddSlot().AutoHeight()[Row];
    }
    Destinations->AddSlot().AutoHeight().HAlign(HAlign_Left)
    [
        SNew(SButton).ContentPadding(FMargin(10, 7))
        .OnClicked(FOnClicked::CreateWeakLambda(this, [this]
        {
            bShowPhone = !bShowPhone;
            return FReply::Handled();
        }))
        [
            SNew(STextBlock).Text_Lambda([this]
            {
                return FText::FromString(bShowPhone ? TEXT("Hide phone") : TEXT("Show phone"));
            })
            .ColorAndOpacity(FSlateColor(Gold))
        ]
    ];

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
                .Visibility_Lambda([this] { return bShowPhone ? EVisibility::Visible : EVisibility::Collapsed; })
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
    if (Index < 0 || Index >= UE_ARRAY_COUNT(CasinoViews))
    {
        return;
    }
    const FCasinoView& View = CasinoViews[Index];
    auto* Game = Cast<ULustHouseGameInstance>(GetGameInstance());
    const TCHAR* Status = View.Description;
    if (View.Stop == EStop::Reception && Game->CheckIn())
    {
        Status = TEXT("You're checked in. The hotel corridor is east of the roulette room.");
    }
    else if (View.Stop == EStop::Hotel)
    {
        Status = Game->HasAccess(FName(TEXT("Access.PenthouseSuite")))
            ? TEXT("Your Inner Circle credentials grant penthouse access.")
            : TEXT("Guest rooms line this corridor. Penthouse access requires 150 VIP tokens.");
    }
    if (IsValid(LobbyCamera))
    {
        LobbyCamera->SetActorLocationAndRotation(View.Position, (View.Focus - View.Position).Rotation());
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
