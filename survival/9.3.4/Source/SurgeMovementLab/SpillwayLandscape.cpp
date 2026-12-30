#include "SpillwayArt.h"
#include "SurviveArena.h"
#include "LabCharacter.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace SpillwayArt
{
namespace
{
FVector Ground(double X, double Y, double Lift = 0.)
{
    return {X, Y, SurviveSim::SpillwayFloorHeight(Y) + Lift};
}
}

UMaterialInstanceDynamic* BuildLandscape(ASurviveArena* Arena,UMaterialInstanceDynamic*& Mist)
{
    auto* GroundPaint=UMaterialInstanceDynamic::Create(PaintMaterial(),Arena);
    Mist = nullptr;
    if (auto* Mat = GroundPaint)
    {
        Mat->SetScalarParameterValue(TEXT("LaneFog"),1.f);
        const auto Layout=ASurviveArena::RoundLayout();
        const auto& A=Layout[0]; const auto& B=Layout[1];
        Mat->SetVectorParameterValue(TEXT("WestMin"),FLinearColor(A.MinX,A.MinY,0));
        Mat->SetVectorParameterValue(TEXT("WestMax"),FLinearColor(A.MaxX,A.MaxY,0));
        Mat->SetVectorParameterValue(TEXT("EastMin"),FLinearColor(B.MinX,B.MinY,0));
        Mat->SetVectorParameterValue(TEXT("EastMax"),FLinearColor(B.MaxX,B.MaxY,0));
        for (size_t I=2; I<Layout.size(); ++I) {
            const auto& Box=Layout[I];
            Mat->SetVectorParameterValue(*FString::Printf(TEXT("ExtraMin%u"),unsigned(I-2)),FLinearColor(Box.MinX,Box.MinY,0));
            Mat->SetVectorParameterValue(*FString::Printf(TEXT("ExtraMax%u"),unsigned(I-2)),FLinearColor(Box.MaxX,Box.MaxY,0));
        }
    }
    // Use the same ramp breakpoints and obstacle footprints as the movement simulation.
    FMesh Map;
    Map.Surface = -1.f;
    const double Levels[] = {-2300., -1300., -800., -320., 320., 620., 1300., 2300.};
    const double Edges[] = {-2300., -1300., -395., 395., 1300., 2300.};
    for (int Y = 0; Y + 1 < UE_ARRAY_COUNT(Levels); ++Y)
    {
        for (int X = 0; X + 1 < UE_ARRAY_COUNT(Edges); ++X)
        {
            const bool Outside = Y == 0 || Y == UE_ARRAY_COUNT(Levels)-2 || X == 0 || X == UE_ARRAY_COUNT(Edges)-2;
            const auto Color = Paint(Outside ? 0x29353c : X == 2 ? 0x778889 : 0x637678);
            Map.Quad(Ground(Edges[X],Levels[Y]), Ground(Edges[X+1],Levels[Y]),
                     Ground(Edges[X+1],Levels[Y+1]), Ground(Edges[X],Levels[Y+1]), Color);
        }
    }
    for (const auto& Box : ASurviveArena::RoundLayout())
    {
        const FVector A = Ground(Box.MinX,Box.MinY), B = Ground(Box.MaxX,Box.MinY);
        const FVector C = Ground(Box.MaxX,Box.MaxY), D = Ground(Box.MinX,Box.MaxY);
        const FVector H(0,0,95.);
        const auto Side = Paint(0x39474e);
        Map.Quad(A,B,B+H,A+H,Side);
        Map.Quad(B,C,C+H,B+H,Side);
        Map.Quad(C,D,D+H,C+H,Side);
        Map.Quad(D,A,A+H,D+H,Side);
        Map.Quad(A+H,B+H,C+H,D+H,Paint(0x58666f));
    }
    Map.Mount(Arena->GetRootComponent(),GroundPaint,TEXT("SpillwayFloorAndWalls"));
    return GroundPaint;
}
void UpdateSight(UMaterialInstanceDynamic* Mat,const ALabCharacter* Unit)
{
    if (!Mat || !Unit) return;
    const FVector Eye=Unit->GetActorLocation();
    Mat->SetVectorParameterValue(TEXT("Player"),FLinearColor(Eye.X,Eye.Y,Unit->PlayerSightRadius));
    Mat->SetVectorParameterValue(TEXT("Beacon"),FLinearColor(0.f,0.f,-1.f));
}
}
