#include "SurviveArena.h"
#include "SpillwayArt.h"
#include "LabPlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/DirectionalLightComponent.h"

#include "SurviveProfile.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

const FString& ASurviveArena::LaunchDrill()
{
    static const FString Profile = [] {
        FString Id;
        if (FParse::Value(FCommandLine::Get(), TEXT("SurviveDrill="), Id)) return Id;
        return FString(TEXT("spillway-medium-v9"));
    }();
    return Profile;
}

namespace
{
    auto PlaceWalls()
    {
        auto Boxes = SurviveSim::SurvivalObstacles;
        int32 Seed = SurviveProfile::DefaultSeed;
        FParse::Value(FCommandLine::Get(), TEXT("SurviveSeed="), Seed);
        FRandomStream Rng(Seed ^ 0x3b7917);
        // Keep adjoining pieces together and leave the spawn and target lane clear.
        for (int Group=0; Group<3; ++Group)
        {
            const double X = Rng.RandRange(-120,95), Y = Rng.RandRange(-170,170);
            for (size_t I=0; I<Boxes.size(); ++I)
            {
                const int Cluster = (I==0 || I==2) ? 0 : I==6 ? 2 : 1;
                if (Cluster!=Group) continue;
                auto& B=Boxes[I];
                B.MinX+=X; B.MaxX+=X; B.MinY+=Y; B.MaxY+=Y;
            }
        }
        // Reflect whole banks to preserve the connected walls. Move the
        // isolated pier between the far lane and an outer flank, never spawn.
        if ((Seed & 4) || (Seed & 64))
        {
            auto& Pier=Boxes[6];
            Pier.MinX+=950.; Pier.MaxX+=950.;
            Pier.MinY-=555.; Pier.MaxY-=555.;
        }
        for (auto& B : Boxes)
        {
            if (Seed & 2) { const double X=B.MinX; B.MinX=-B.MaxX; B.MaxX=-X; }
            if (Seed & 4) { const double Y=B.MinY; B.MinY=-B.MaxY; B.MaxY=-Y; }
        }
        return Boxes;
    }
}

SurviveSim::Layout ASurviveArena::RoundLayout()
{
    // The process owns a single seed. Keep the backing array alive for all layout views.
    static const auto Boxes = PlaceWalls();
    return Boxes;
}

ASurviveArena::ASurviveArena()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("ArenaRoot")));
    RootComponent->SetMobility(EComponentMobility::Static);
    bReplicates = true;
    PrimaryActorTick.bCanEverTick = true;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto AddBox = [&](FName Name, FVector Position, FVector Scale)
    {
        auto* Box = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Box->SetupAttachment(RootComponent);
        if (Cube.Succeeded()) Box->SetStaticMesh(Cube.Object);
        Box->SetRelativeLocation(Position);
        Box->SetRelativeScale3D(Scale);
        Box->SetMobility(EComponentMobility::Static);
        Box->SetCollisionProfileName(TEXT("BlockAll"));
        Box->SetHiddenInGame(true);
        Box->SetCastShadow(false);
        return Box;
    };
    const double WidthScale = SurviveSim::ArenaHalfExtent * 2. / 100.;
    const double WallCenter = SurviveSim::ArenaHalfExtent + 50.;
    AddBox(TEXT("Floor"), FVector(0, 0, -50), FVector(WidthScale, WidthScale, 1));
    for (int Side : {-1, 1})
    {
        const double Run = Side > 0 ? 300. : 480.;
        const double End = 320. + Run;
        const double Angle = FMath::Atan2(48., Run) * Side;
        auto* Deck = AddBox(Side > 0 ? TEXT("NorthServiceDeck") : TEXT("SouthServiceDeck"),
            FVector(0., Side * (1300. + End) / 2., 24.), FVector(26., (1300. - End) / 100., .48));
        auto* Ramp = AddBox(Side > 0 ? TEXT("NorthRamp") : TEXT("SouthRamp"),
            FVector(0., Side * (320. + Run/2.), 22.), FVector(26., FMath::Sqrt(Run*Run+48.*48.)/100., .04));
        Ramp->SetRelativeRotation(FQuat(FVector::ForwardVector, Angle));
        // The custom movement mode follows this analytic floor and sweeps against walls.
        Deck->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
        Ramp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
    }
    AddBox(TEXT("WestWall"), FVector(-WallCenter, 0, 100), FVector(1, WidthScale + 2., 2));
    AddBox(TEXT("EastWall"), FVector(WallCenter, 0, 100), FVector(1, WidthScale + 2., 2));
    AddBox(TEXT("SouthWall"), FVector(0, -WallCenter, 100), FVector(WidthScale, 1, 2));
    AddBox(TEXT("NorthWall"), FVector(0, WallCenter, 100), FVector(WidthScale, 1, 2));
    // Rendered collision and navigation share these exact rectangles.
    const auto Walls=RoundLayout();
    for (std::size_t I = 0; I < Walls.size(); ++I)
    {
        const auto& Box = Walls[I];
        AddBox(FName(*FString::Printf(TEXT("Obstacle%u"), unsigned(I))),
            FVector((Box.MinX + Box.MaxX) * .5, (Box.MinY + Box.MaxY) * .5, 100),
            FVector((Box.MaxX - Box.MinX) / 100., (Box.MaxY - Box.MinY) / 100., 2));
    }
    auto* Light = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("ArenaLight"));
    Light->SetupAttachment(RootComponent);
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetRelativeRotation(FRotator(-52.f, -62.f, 0.f));
    Light->SetLightColor(FLinearColor(1.f,.88f,.69f));
    Light->SetIntensity(3.6f);
    Light->SetDynamicShadowDistanceMovableLight(6500.f);
}

void ASurviveArena::BeginPlay()
{
    Super::BeginPlay();
    if (!FApp::CanEverRender() || FParse::Param(FCommandLine::Get(),TEXT("NullRHI")))
    { SetActorTickEnabled(false); return; }
    UMaterialInstanceDynamic* Mist=nullptr;
    LandscapePaint=SpillwayArt::BuildLandscape(this,Mist);
    MistPaint=Mist;
}
void ASurviveArena::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* PC=Cast<ALabPlayerController>(GetWorld()->GetFirstPlayerController());
    if (!PC || !PC->GetUnit()) return;
    SpillwayArt::UpdateSight(LandscapePaint,PC->GetUnit());
    SpillwayArt::UpdateSight(MistPaint,PC->GetUnit());
}

FVector ASurviveArena::OnFloor(FVector To)
{
    To.Z = SurviveSim::PawnCenterAboveFloor + SurviveSim::SpillwayFloorHeight(To.Y);
    return To;
}

bool ASurviveArena::IsWalkable(const FVector& Point, float PathRadius)
{
    return !Point.ContainsNaN() && SurviveSim::IsWalkable({Point.X, Point.Y}, PathRadius, RoundLayout());
}

bool ASurviveArena::FindPath(const FVector& From, const FVector& To, float PathRadius, TArray<FVector>& OutPath)
{
    if (From.ContainsNaN() || To.ContainsNaN()) return false;
    SurviveSim::Path Result;
    if (!SurviveSim::FindPath({From.X, From.Y}, {To.X, To.Y}, PathRadius, Result, RoundLayout())) return false;
    OutPath.Reset(static_cast<int32>(Result.Count));
    for (std::size_t I = 0; I < Result.Count; ++I)
        OutPath.Add(FVector(Result.Points[I].X, Result.Points[I].Y, From.Z));
    return true;
}
