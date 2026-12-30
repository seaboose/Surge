#pragma once

#include "CoreMinimal.h"

class ALabCharacter;
class ASurviveArena;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UProceduralMeshComponent;
class USceneComponent;

// Meshes are visual only. Distances are in the arena's existing Unreal units.
namespace SpillwayArt
{
    struct FBand { double Z, XRadius, YRadius, XOffset = 0., YOffset = 0.; };
    FLinearColor Paint(uint32 RGB);

    struct FMesh
    {
        TArray<FVector> Vertices, Normals;
        TArray<FVector2D> SurfaceUV;
        float Surface = 0.f; // 0 painted metal/cloth, 1 turf, 2 stone, 3 water.
        TArray<int32> Indices;
        TArray<FLinearColor> Colors;
        void Face(FVector A, FVector B, FVector C, FLinearColor Color);
        void Quad(FVector A, FVector B, FVector C, FVector D, FLinearColor Color);
        void Lathe(FVector Base, std::initializer_list<FBand> Bands, int Sides, FLinearColor Color, double Twist = 0.);
        void Beam(FVector Start, FVector End, double Foot, double Tip, int Sides, FLinearColor Color);
        void Ring(FVector Center, double Radius, double Width, FLinearColor Color, int Segments = 48);
        UProceduralMeshComponent* Mount(USceneComponent* Parent, UMaterialInterface* Material, const TCHAR* Name,
            FVector Origin = FVector::ZeroVector, bool Shadows = true) const;
    };

    UMaterialInterface* PaintMaterial();
    UMaterialInstanceDynamic* BuildLandscape(ASurviveArena* Arena, UMaterialInstanceDynamic*& Mist);
    void UpdateSight(UMaterialInstanceDynamic* Material, const ALabCharacter* Unit);

    struct FRunner
    {
        UProceduralMeshComponent* Body = nullptr;
        UProceduralMeshComponent* Legs[2]{};
        UProceduralMeshComponent* Arms[2]{};
        UProceduralMeshComponent* TrainingDummy = nullptr;
        double Stride = 0.;
        FVector Previous = FVector::ZeroVector;
        void Build(ALabCharacter* Unit);
        void Animate(ALabCharacter* Unit, float DeltaSeconds);
    };
}
