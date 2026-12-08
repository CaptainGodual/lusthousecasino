#include "LustHouseCasinoFloor.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/PointLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"

namespace
{
    enum class EFinish : uint8
    {
        Marble, Vein, Brass, Highlight, Wall, Velvet, Felt, Cyan, Fuchsia, Ivory, Glass, Leaf
    };

    const FLinearColor Finishes[] = {
        {0.022f, 0.012f, 0.025f}, {0.17f, 0.10f, 0.15f}, {0.68f, 0.33f, 0.075f},
        {1.0f, 0.62f, 0.23f}, {0.052f, 0.018f, 0.058f}, {0.36f, 0.014f, 0.076f},
        {0.015f, 0.18f, 0.17f}, {0.018f, 0.72f, 1.0f}, {0.98f, 0.025f, 0.57f},
        {1.0f, 0.88f, 0.62f}, {0.06f, 0.13f, 0.34f}, {0.075f, 0.21f, 0.039f}
    };

    constexpr double Ceiling = 690.0;

    class FCasinoScenery
    {
    public:
        explicit FCasinoScenery(UWorld& InWorld)
            : World(InWorld)
        {
            Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
            Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
            Cone = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
            Material = LoadObject<UMaterialInterface>(
                nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
            if (!Cube || !Cylinder || !Cone || !Material)
            {
                UE_LOG(LogTemp, Error, TEXT("Casino scenery requires Unreal Engine basic shapes."));
                return;
            }
            Owner = World.SpawnActor<AActor>();
            USceneComponent* Root = NewObject<USceneComponent>(Owner);
            Root->SetMobility(EComponentMobility::Static);
            Owner->SetRootComponent(Root);
            Owner->AddInstanceComponent(Root);
            Root->RegisterComponent();
        }

        void Build()
        {
            if (!Owner)
            {
                return;
            }
            Architecture();
            Centerpiece();
            Skyline();
            GamingFloor();
            Hospitality();
            Lighting();
        }

    private:
        UWorld& World;
        AActor* Owner = nullptr;
        UStaticMesh* Cube = nullptr;
        UStaticMesh* Cylinder = nullptr;
        UStaticMesh* Cone = nullptr;
        UMaterialInterface* Material = nullptr;
        TMap<UStaticMesh*, TMap<uint8, UInstancedStaticMeshComponent*>> Batches;

        void Shape(UStaticMesh* Mesh, const FVector& At, const FVector& Size, EFinish Finish,
            const FRotator& Rotation = FRotator::ZeroRotator)
        {
            UInstancedStaticMeshComponent*& Batch = Batches.FindOrAdd(Mesh).FindOrAdd(static_cast<uint8>(Finish));
            if (!Batch)
            {
                Batch = NewObject<UInstancedStaticMeshComponent>(Owner);
                Batch->SetupAttachment(Owner->GetRootComponent());
                Batch->SetMobility(EComponentMobility::Static);
                Batch->SetStaticMesh(Mesh);
                Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                UMaterialInstanceDynamic* Surface = UMaterialInstanceDynamic::Create(Material, Batch);
                Surface->SetVectorParameterValue(TEXT("Color"), Finishes[static_cast<uint8>(Finish)]);
                Batch->SetMaterial(0, Surface);
                Owner->AddInstanceComponent(Batch);
                Batch->RegisterComponent();
            }
            Batch->AddInstance(FTransform(Rotation, At, Size / 100.0));
        }

        void Box(const FVector& At, const FVector& Size, EFinish Finish, double Yaw = 0)
        {
            Shape(Cube, At, Size, Finish, FRotator(0, Yaw, 0));
        }

        void Disc(const FVector& At, double Diameter, double Height, EFinish Finish)
        {
            Shape(Cylinder, At, FVector(Diameter, Diameter, Height), Finish);
        }

        void Bar(const FVector& A, const FVector& B, double Width, double Height, EFinish Finish)
        {
            const FVector Delta = B - A;
            Shape(Cube, (A + B) / 2.0, FVector(Delta.Size(), Width, Height), Finish, Delta.Rotation());
        }

        void Ring(const FVector& At, double Radius, double Width, double Height, EFinish Finish, int32 Sides = 64)
        {
            for (int32 Side = 0; Side < Sides; ++Side)
            {
                const double Start = 2 * PI * Side / Sides;
                const double End = 2 * PI * (Side + 1) / Sides;
                Bar(At + FVector(FMath::Cos(Start), FMath::Sin(Start), 0) * Radius,
                    At + FVector(FMath::Cos(End), FMath::Sin(End), 0) * Radius, Width, Height, Finish);
            }
        }

        void Light(const FVector& At, const FLinearColor& Color, float Intensity, float Radius,
            bool bCastShadows = false)
        {
            APointLight* Actor = World.SpawnActor<APointLight>(At, FRotator::ZeroRotator);
            if (Actor)
            {
                UPointLightComponent* Lamp = CastChecked<UPointLightComponent>(Actor->GetLightComponent());
                Lamp->SetMobility(EComponentMobility::Movable);
                Lamp->SetCastShadows(bCastShadows);
                Lamp->SetLightColor(Color);
                Lamp->SetIntensity(Intensity);
                Lamp->SetAttenuationRadius(Radius);
            }
        }

        void Sign(const FVector& At, const TCHAR* Text, double Yaw = 180)
        {
            UTextRenderComponent* SignText = NewObject<UTextRenderComponent>(Owner);
            SignText->SetupAttachment(Owner->GetRootComponent());
            SignText->SetMobility(EComponentMobility::Static);
            SignText->SetRelativeLocation(At);
            SignText->SetRelativeRotation(FRotator(0, Yaw, 0));
            SignText->SetHorizontalAlignment(EHTA_Center);
            SignText->SetWorldSize(19);
            SignText->SetTextRenderColor(FColor(255, 207, 140));
            SignText->SetText(FText::FromString(Text));
            Owner->AddInstanceComponent(SignText);
            SignText->RegisterComponent();
        }

        void Wall(double X1, double Y1, double X2, double Y2, double Height = Ceiling)
        {
            Bar({X1, Y1, Height / 2}, {X2, Y2, Height / 2}, 24, Height, EFinish::Wall);
            Bar({X1, Y1, 18}, {X2, Y2, 18}, 30, 8, EFinish::Brass);
        }

        void Architecture()
        {
            // X increases north from the entrance. Y increases east toward the hotel corridor.
            Box({350, 0, -18}, {3100, 5160, 36}, EFinish::Marble);
            Box({-1600, -1240, -18}, {900, 1680, 36}, EFinish::Marble);
            Box({-1600, 1425, -18}, {900, 1580, 36}, EFinish::Marble);
            Box({-1600, 75, -18}, {900, 990, 36}, EFinish::Marble);
            Box({-2225, 0, -18}, {390, 690, 36}, EFinish::Marble);
            Box({350, 0, Ceiling + 16}, {3100, 5160, 32}, EFinish::Wall);
            Box({-1730, 0, Ceiling + 16}, {1120, 4440, 32}, EFinish::Wall);

            Wall(1900, -2580, 1900, 2580);
            Wall(-1200, -2580, 1900, -2580);
            Wall(-1200, 2580, 1900, 2580);
            Wall(-1200, -2580, -1200, -2080);
            Wall(-1200, 2215, -1200, 2580);
            Wall(-2050, -2080, -1200, -2080);
            Wall(-2050, -2080, -2050, -345);
            Wall(-2050, 345, -2050, 2215);
            Wall(-2050, 2215, -1200, 2215);
            Wall(-2420, -345, -2050, -345, 420);
            Wall(-2420, 345, -2050, 345, 420);
            Wall(-1200, -400, -1490, -400, 260);
            Wall(-2050, -400, -1810, -400, 260);
            Wall(-2050, 635, -1810, 635, 260);
            Wall(-1510, 635, -1200, 635, 260);

            // Table rooms open onto the east-west casino promenade.
            Wall(-265, -690, 1900, -690, 265);
            Wall(-265, 635, 1900, 635, 265);
            for (const double Edge : {-690.0, 635.0})
            {
                Wall(-265, Edge, -265, Edge + 380, 265);
                Wall(-265, Edge + 850, -265, Edge + 1325, 265);
            }

            // Side corridor and four pairs of hotel rooms with alternating door openings.
            Wall(-830, 1900, 1900, 1900);
            for (int32 Room = 0; Room < 4; ++Room)
            {
                const double X = -400 + Room * 540;
                Wall(X, 1900, X, 2120, 400);
                Wall(X, 2360, X, 2580, 400);
                Wall(X + 165, 2120, X + 540, 2120, 400);
                Wall(X + 165, 2360, X + 540, 2360, 400);
                for (const double Side : {-1.0, 1.0})
                {
                    const double DoorY = 2240 + Side * 120;
                    Box({X + 80, DoorY, 235}, {166, 14, 13}, EFinish::Highlight);
                    Box({X + 8, DoorY, 115}, {12, 14, 225}, EFinish::Brass);
                    Light({X + 90, 2240, 335}, Finishes[9], 4200, 490);
                }
            }

            for (const double Y : {-250.0, 250.0})
            {
                Bar({-2380, Y, 2}, {-835, Y, 2}, 7, 2, EFinish::Brass);
            }
            for (const double X : {-1090.0, -550.0})
            {
                Bar({X, -2470, 2}, {X, 1830, 2}, 7, 2, EFinish::Brass);
            }

            // Decorative marble veins leave the promenade inlays legible.
            FRandomStream Random(711);
            for (int32 Vein = 0; Vein < 110; ++Vein)
            {
                const FVector Start(Random.FRandRange(-1160, 1710), Random.FRandRange(-2460, 1780), 1.0);
                const FVector Bend = Start + FVector(76, Random.FRandRange(-42, 42), 0);
                const FVector Tip = Bend + FVector(51, Random.FRandRange(-30, 30), 0);
                Bar(Start, Bend, 0.85, 0.5, EFinish::Vein);
                Bar(Bend, Tip, 0.55, 0.5, EFinish::Vein);
            }
        }

        void Centerpiece()
        {
            const FVector Center(-805, 0, 0);
            Disc(Center + FVector(0, 0, 11), 430, 22, EFinish::Brass);
            Disc(Center + FVector(0, 0, 45), 398, 56, EFinish::Marble);
            Disc(Center + FVector(0, 0, 74), 412, 9, EFinish::Highlight);
            for (const double Radius : {229.0, 250.0, 275.0})
            {
                Ring(Center + FVector(0, 0, 2), Radius, 4, 2, EFinish::Brass);
            }

            // The floor sculpture flares upward into the chandelier.
            for (int32 Petal = 0; Petal < 12; ++Petal)
            {
                const double Angle = Petal * 2 * PI / 12;
                const FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle), 0);
                const FVector Tangent(-Direction.Y, Direction.X, 0);
                const double Height = Petal % 2 == 0 ? 330 : 267;
                for (int32 Rib = -2; Rib <= 2; ++Rib)
                {
                    const FVector Foot = Center + Direction * 45 + Tangent * (Rib * 4.0) + FVector(0, 0, 80);
                    const FVector Shoulder = Center + Direction * 99 + Tangent * (Rib * 11.0) + FVector(0, 0, Height * 0.70);
                    const FVector Peak = Center + Direction * (157 - FMath::Abs(Rib) * 9.0)
                        + Tangent * (Rib * 9.0) + FVector(0, 0, Height - FMath::Abs(Rib) * 14);
                    Bar(Foot, Shoulder, 9, 9, EFinish::Brass);
                    Bar(Shoulder, Peak, 9, 9, Rib == 0 ? EFinish::Highlight : EFinish::Brass);
                }
            }
            Ring(Center + FVector(0, 0, 644), 325, 40, 42, EFinish::Brass);
            Ring(Center + FVector(0, 0, 626), 302, 8, 7, EFinish::Highlight);
            Ring(Center + FVector(0, 0, 654), 363, 12, 18, EFinish::Fuchsia);
            Ring(Center + FVector(0, 0, 628), 236, 20, 26, EFinish::Brass);
            for (int32 Index = 0; Index < 80; ++Index)
            {
                const double Angle = Index * 2.399963229728653;
                const double Radius = 235 * FMath::Sqrt((Index + 1) / 80.0);
                const double Drop = 66 + (1 - Radius / 260) * 195 + (Index % 4) * 9;
                const FVector Hanging = Center + FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 625);
                Disc(Hanging - FVector(0, 0, Drop / 2), 4 + Index % 4, Drop,
                    Index % 5 == 0 ? EFinish::Ivory : EFinish::Fuchsia);
            }
            Light(Center + FVector(0, 0, 455), Finishes[8], 21000, 840, true);
            Light(Center + FVector(0, 0, 225), Finishes[3], 9200, 630);
        }

        void Skyline()
        {
            // Layer the night skyline inside a mullioned, gold-framed backdrop.
            for (const double Bay : {-355.0, 355.0, 1135.0})
            {
                Box({1881, Bay, 366}, {12, 580, 460}, EFinish::Glass);
                Box({1870, Bay, 142}, {22, 589, 20}, EFinish::Brass);
                for (int32 Building = 0; Building < 13; ++Building)
                {
                    const double Y = Bay - 252 + Building * 42.0;
                    const double Height = 58 + (Building * 53) % 165;
                    Box({1868, Y, 155 + Height / 2}, {9, 35, Height}, EFinish::Wall);
                    for (int32 Window = 0; Window < static_cast<int32>(Height / 20); ++Window)
                    {
                        Box({1861, Y - 6, 164 + Window * 20.0}, {3, 4, 5},
                            Window % 3 == 0 ? EFinish::Ivory : EFinish::Cyan);
                    }
                }
                for (const double Side : {-1.0, 1.0})
                {
                    const double Edge = Bay + Side * 286;
                    Box({1854, Edge, 361}, {26, 16, 462}, EFinish::Brass);
                    for (int32 Pleat = 0; Pleat < 11; ++Pleat)
                    {
                        const double Y = Edge - Side * Pleat * 8;
                        Bar({1839, Edge - Side * Pleat * 3, 143}, {1832, Y, 600},
                            11, 9, EFinish::Velvet);
                    }
                }
                Box({1851, Bay, 600}, {22, 590, 14}, EFinish::Highlight);
                Box({1856, Bay, 381}, {12, 9, 425}, EFinish::Brass);
                Box({1856, Bay, 416}, {12, 555, 9}, EFinish::Brass);
                Light({1785, Bay, 347}, Finishes[7], 4800, 470);
            }
        }

        void Seat(const FVector& At, double Yaw)
        {
            const FRotator Facing(0, Yaw, 0);
            Disc(At + FVector(0, 0, 5), 35, 8, EFinish::Brass);
            Disc(At + FVector(0, 0, 23), 12, 34, EFinish::Brass);
            Disc(At + FVector(0, 0, 43), 41, 13, EFinish::Velvet);
            Box(At + Facing.RotateVector(FVector(-15, 0, 65)), {10, 39, 38}, EFinish::Velvet, Yaw);
        }

        void SlotMachine(const FVector& At, EFinish Neon)
        {
            Box(At + FVector(0, 0, 82), {54, 51, 163}, EFinish::Marble);
            Box(At + FVector(-28, 0, 112), {5, 47, 69}, EFinish::Brass);
            Box(At + FVector(-31, 0, 112), {4, 42, 63}, Neon);
            Box(At + FVector(-34, 0, 112), {4, 36, 56}, EFinish::Glass);
            Box(At + FVector(-37, 0, 67), {24, 49, 12}, EFinish::Brass);
            Box(At + FVector(-45, 0, 74), {10, 41, 4}, Neon);
            Box(At + FVector(-5, 0, 4), {60, 54, 8}, EFinish::Brass);
            Shape(Cylinder, At + FVector(-28, 0, 166), {34, 34, 5}, EFinish::Brass, FRotator(90, 0, 0));
            for (int32 Ray = -2; Ray <= 2; ++Ray)
            {
                Bar(At + FVector(-31, 0, 158), At + FVector(-31, Ray * 6, 176 - FMath::Abs(Ray) * 3),
                    3, 3, EFinish::Highlight);
            }
            for (int32 Reel = -1; Reel <= 1; ++Reel)
            {
                Box(At + FVector(-37, Reel * 11, 93), {3, 8, 10}, EFinish::Ivory);
            }
            const FVector Burst = At + FVector(-37, 0, 117);
            for (int32 Spoke = 0; Spoke < 8; ++Spoke)
            {
                const double Angle = Spoke * PI / 4;
                Bar(Burst, Burst + FVector(0, FMath::Cos(Angle) * 13, FMath::Sin(Angle) * 13), 2, 2, Neon);
            }
            Seat(At + FVector(-82, 0, 0), 0);
        }

        void Blackjack(const FVector& At)
        {
            Disc(At + FVector(0, 0, 44), 61, 84, EFinish::Marble);
            Box(At + FVector(0, 0, 88), {135, 278, 14}, EFinish::Brass);
            Box(At + FVector(0, 0, 96), {118, 257, 5}, EFinish::Felt);
            Box(At + FVector(37, 0, 101), {27, 72, 5}, EFinish::Marble);
            for (const double Y : {-95.0, 0.0, 95.0})
            {
                Box(At + FVector(-23, Y, 101), {23, 16, 3}, EFinish::Ivory, 10);
                Seat(At + FVector(-110, Y, 0), 0);
                Seat(At + FVector(110, Y, 0), 180);
            }
            Seat(At + FVector(0, -177, 0), 90);
            Seat(At + FVector(0, 177, 0), -90);
        }

        void Roulette(const FVector& At)
        {
            Disc(At + FVector(0, 0, 44), 64, 84, EFinish::Marble);
            Disc(At + FVector(0, 0, 88), 212, 14, EFinish::Brass);
            Disc(At + FVector(0, 0, 97), 193, 6, EFinish::Felt);
            Disc(At + FVector(0, 0, 104), 105, 8, EFinish::Brass);
            Disc(At + FVector(0, 0, 109), 93, 4, EFinish::Marble);
            Disc(At + FVector(0, 0, 113), 28, 6, EFinish::Highlight);
            for (int32 Pocket = 0; Pocket < 36; ++Pocket)
            {
                const double Yaw = Pocket * 10.0;
                const FVector Direction = FRotator(0, Yaw, 0).Vector();
                Box(At + Direction * 39 + FVector(0, 0, 112), {13, 5, 2},
                    Pocket % 2 == 0 ? EFinish::Velvet : EFinish::Ivory, Yaw);
            }
            for (int32 Index = 0; Index < 8; ++Index)
            {
                const double Yaw = Index * 45.0;
                Seat(At + FRotator(0, Yaw, 0).Vector() * 147, Yaw + 180);
            }
        }

        void GamingFloor()
        {
            Sign({-266, -1800, 284}, TEXT("SLOTS"));
            Sign({-280, -479, 274}, TEXT("BLACKJACK"));
            Sign({-280, 814, 274}, TEXT("ROULETTE"));
            // Reference plan: five rows in two banks of seven cabinets.
            for (int32 Row = 0; Row < 5; ++Row)
            {
                const double X = 24 + Row * 349;
                for (const double Bank : {-2390.0, -1460.0})
                {
                    for (int32 Cabinet = 0; Cabinet < 7; ++Cabinet)
                    {
                        SlotMachine({X, Bank + Cabinet * 75, 0},
                            (Row + Cabinet) % 2 == 0 ? EFinish::Fuchsia : EFinish::Cyan);
                    }
                    Light({X - 118, Bank + 225, 200}, Finishes[Row % 2 == 0 ? 8 : 7], 5400, 525);
                }
            }
            for (const double X : {215.0, 1170.0})
            {
                for (const double Y : {-340.0, 297.0})
                {
                    Blackjack({X, Y, 0});
                    Light({X, Y, 360}, Finishes[9], 7800, 620);
                }
                for (const double Y : {925.0, 1535.0})
                {
                    Roulette({X, Y, 0});
                    Light({X, Y, 360}, Finishes[9], 7800, 620);
                }
            }
        }

        void Sofa(const FVector& At)
        {
            Box(At + FVector(0, 0, 23), {76, 191, 33}, EFinish::Brass);
            Box(At + FVector(0, 0, 44), {79, 193, 21}, EFinish::Velvet);
            Box(At + FVector(-34, 0, 72), {19, 192, 50}, EFinish::Velvet);
            for (const double Side : {-1.0, 1.0})
            {
                Box(At + FVector(0, Side * 91, 62), {78, 16, 35}, EFinish::Velvet);
            }
        }

        void Plant(const FVector& At)
        {
            Disc(At + FVector(0, 0, 24), 45, 48, EFinish::Brass);
            Disc(At + FVector(0, 0, 63), 9, 60, EFinish::Leaf);
            for (int32 Frond = 0; Frond < 7; ++Frond)
            {
                const FVector Direction = FRotator(0, Frond * 360.0 / 7, 0).Vector();
                const FVector Crown = At + FVector(0, 0, 114);
                const FVector Bend = Crown + Direction * 34 + FVector(0, 0, 22);
                const FVector Tip = Crown + Direction * 68 - FVector(0, 0, 11);
                Bar(Crown, Bend, 11, 3, EFinish::Leaf);
                Bar(Bend, Tip, 9, 2, EFinish::Leaf);
            }
        }

        void Hospitality()
        {
            Sign({-1251, -1270, 291}, TEXT("THE VELVET BAR"));
            Sign({-1390, 415, 257}, TEXT("PULL TICKETS"));
            Sign({-1518, 1430, 261}, TEXT("HOTEL RECEPTION"));
            Sign({-861, 2240, 340}, TEXT("GUEST ROOMS"));

            // West bar and seating.
            Box({-1355, -1270, 54}, {118, 875, 106}, EFinish::Velvet);
            Box({-1355, -1270, 111}, {133, 899, 13}, EFinish::Brass);
            Box({-1225, -1270, 184}, {24, 825, 134}, EFinish::Glass);
            for (const double Height : {152.0, 204.0})
            {
                Box({-1217, -1270, Height}, {42, 850, 7}, EFinish::Highlight);
                for (int32 Bottle = 0; Bottle < 20; ++Bottle)
                {
                    const double Y = -1640 + Bottle * 39;
                    const EFinish Color = Bottle % 2 == 0 ? EFinish::Cyan : EFinish::Fuchsia;
                    Disc({-1220, Y, Height + 13}, 11, 24, Color);
                    Disc({-1220, Y, Height + 26}, 5, 7, EFinish::Brass);
                }
            }
            for (int32 Stool = 0; Stool < 9; ++Stool)
            {
                Seat({-1475, -1630 + Stool * 90.0, 0}, 0);
            }
            Sofa({-1940, -1270, 0});
            for (const double X : {-1620.0, -1885.0})
            {
                for (const double Y : {-1870.0, -625.0})
                {
                    Disc({X, Y, 32}, 18, 62, EFinish::Brass);
                    Disc({X, Y, 64}, 71, 7, EFinish::Marble);
                    Seat({X, Y - 63, 0}, 90);
                    Seat({X, Y + 63, 0}, -90);
                }
            }

            // Pull ticket booth on the east side of the entry axis.
            Box({-1280, 415, 52}, {195, 209, 104}, EFinish::Marble);
            Box({-1280, 415, 106}, {213, 227, 9}, EFinish::Highlight);
            Box({-1280, 415, 245}, {213, 227, 23}, EFinish::Brass);
            for (const double Y : {313.0, 517.0})
            {
                Box({-1210, Y, 176}, {10, 10, 130}, EFinish::Brass);
            }
            Light({-1380, 410, 240}, Finishes[9], 5100, 520);

            // Reception, lounge islands and the hotel's east entrance.
            Box({-1500, 1430, 55}, {86, 1040, 110}, EFinish::Marble);
            Box({-1500, 1430, 114}, {102, 1060, 11}, EFinish::Highlight);
            for (const double Y : {1060.0, 1430.0, 1800.0})
            {
                Box({-1495, Y, 142}, {9, 44, 30}, EFinish::Glass);
                Light({-1635, Y, 300}, Finishes[9], 5600, 575);
            }
            for (const double Y : {1060.0, 1720.0})
            {
                Sofa({-1940, Y, 0});
                Box({-1765, Y, 40}, {69, 124, 12}, EFinish::Brass);
                Seat({-1740, Y - 111, 0}, 90);
                Seat({-1740, Y + 111, 0}, -90);
            }
            for (const double Y : {2080.0, 2400.0})
            {
                Box({-835, Y, 158}, {35, 35, 315}, EFinish::Brass);
            }
            Box({-835, 2240, 312}, {35, 350, 22}, EFinish::Highlight);
            for (const double X : {-1950.0, -1210.0, -430.0})
            {
                Plant({X, X < -1900 ? 2100.0 : -2020.0, 0});
                Plant({X, X < -1900 ? -1990.0 : 1835.0, 0});
            }
        }

        void Lighting()
        {
            // Warm-white ceiling fill makes the cross aisle and cabinet faces readable.
            // The colored lights remain close to their fixtures.
            const FLinearColor WarmWhite(1.0f, 0.87f, 0.75f);
            for (const double Y : {-1925.0, -960.0, 660.0, 1510.0})
            {
                Light({-815, Y, 550}, WarmWhite, 14500, 1050);
            }
            for (const double X : {260.0, 1000.0, 1570.0})
            {
                Light({X, -1760, 495}, WarmWhite, 10800, 900);
            }
            Light({-1820, 0, 490}, WarmWhite, 13500, 960);
            Light({-1570, -1240, 530}, WarmWhite, 11000, 850);

            for (const double Y : {-2540.0, 1850.0})
            {
                Bar({-1180, Y, 644}, {1890, Y, 644}, 19, 19, EFinish::Cyan);
                for (const double X : {-920.0, -240.0, 445.0, 1130.0, 1780.0})
                {
                    Disc({X, Y, 332}, 93, 655, EFinish::Marble);
                    Disc({X, Y, 21}, 116, 34, EFinish::Brass);
                    Disc({X, Y, 635}, 126, 33, EFinish::Brass);
                    const double Direction = Y < 0 ? 1 : -1;
                    const FVector Sconce(X, Y + Direction * 53, 350);
                    Box(Sconce, {18, 16, 98}, EFinish::Ivory);
                    for (int32 Rib = -2; Rib <= 2; ++Rib)
                    {
                        Bar(Sconce + FVector(0, 0, 50),
                            Sconce + FVector(Rib * 24, -Direction * 8, 196 - FMath::Abs(Rib) * 18),
                            4, 4, EFinish::Brass);
                    }
                    Light(Sconce + FVector(0, Direction * 68, 5), Finishes[3], 7200, 690);
                }
            }
            // A balcony fascia and fan-pattern rail above the western machines.
            Box({480, -2310, 430}, {1840, 435, 27}, EFinish::Wall);
            Bar({-440, -2090, 419}, {1400, -2090, 419}, 15, 14, EFinish::Fuchsia);
            Bar({-440, -2090, 527}, {1400, -2090, 527}, 8, 9, EFinish::Brass);
            for (int32 PanelIndex = 0; PanelIndex < 23; ++PanelIndex)
            {
                const double X = -440 + PanelIndex * 80;
                Box({X, -2090, 480}, {6, 7, 94}, EFinish::Brass);
                for (const double Offset : {-27.0, 0.0, 27.0})
                {
                    Bar({X + 40, -2090, 440}, {X + 40 + Offset, -2090, 512}, 3, 3, EFinish::Brass);
                }
            }

            for (const FVector& At : {FVector(-1870, 0, 0), FVector(-1640, -1270, 0),
                    FVector(680, -1840, 0), FVector(650, 0, 0), FVector(650, 1270, 0)})
            {
                Ring(At + FVector(0, 0, 650), 150, 14, 13, EFinish::Fuchsia);
                Ring(At + FVector(0, 0, 635), 122, 14, 14, EFinish::Brass);
                Light(At + FVector(0, 0, 515), FLinearColor(1.f, 0.56f, 0.39f), 17500, 960);
            }
            APostProcessVolume* Post = World.SpawnActor<APostProcessVolume>();
            if (Post)
            {
                Post->bUnbound = true;
                Post->Settings.bOverride_AutoExposureMinBrightness = true;
                Post->Settings.bOverride_AutoExposureMaxBrightness = true;
                Post->Settings.AutoExposureMinBrightness = 0.65f;
                Post->Settings.AutoExposureMaxBrightness = 0.65f;
                // Lift the fixed baseline exposure across all destination views.
                Post->Settings.bOverride_AutoExposureBias = true;
                Post->Settings.AutoExposureBias = 0.6f;
                Post->Settings.bOverride_BloomIntensity = true;
                Post->Settings.BloomIntensity = 0.85f;
            }
        }
    };
}

void BuildLustHouseCasinoFloor(UWorld& World)
{
    FCasinoScenery(World).Build();
}
