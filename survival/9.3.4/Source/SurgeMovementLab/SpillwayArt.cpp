#include "SpillwayArt.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/Actor.h"

namespace SpillwayArt
{
FLinearColor Paint(uint32 RGB)
{
    return FLinearColor(FColor((RGB >> 16) & 255, (RGB >> 8) & 255, RGB & 255));
}

void FMesh::Face(FVector A, FVector B, FVector C, FLinearColor Color)
{
    const FVector Cross = FVector::CrossProduct(B-A, C-A);
    if (Cross.IsNearlyZero()) return;
    const FVector Normal = Cross.GetSafeNormal();
    const int32 Start = Vertices.Num();
    Vertices.Append({A,B,C});
    Indices.Append({Start,Start+2,Start+1});
    for (int I=0; I<3; ++I) { Normals.Add(Normal); Colors.Add(Color); SurfaceUV.Add({Surface,0}); }
}
void FMesh::Quad(FVector A, FVector B, FVector C, FVector D, FLinearColor Color)
{
    Face(A,B,C,Color);
    Face(A,C,D,Color);
}
void FMesh::Lathe(FVector Base, std::initializer_list<FBand> Bands, int Sides, FLinearColor Color, double Twist)
{
    if (Bands.size()<2 || Sides<3) return;
    const FBand* Rings = Bands.begin();
    const int Count = static_cast<int>(Bands.size());
    auto Point = [&](int R, int S) {
        const double A = 2.*PI*S/Sides + Twist;
        const auto& B = Rings[R];
        return Base+FVector(B.XOffset+B.XRadius*FMath::Cos(A),B.YOffset+B.YRadius*FMath::Sin(A),B.Z);
    };
    for (int S=0; S<Sides; ++S)
    {
        const int N=(S+1)%Sides;
        for (int R=0; R<Count-1; ++R)
            Quad(Point(R,S),Point(R,N),Point(R+1,N),Point(R+1,S),Color);
        const auto Cap = [&](int I) { return Base + FVector(Rings[I].XOffset,Rings[I].YOffset,Rings[I].Z); };
        Face(Cap(0),Point(0,N),Point(0,S),Color);
        Face(Cap(Count-1),Point(Count-1,S),Point(Count-1,N),Color);
    }
}
void FMesh::Beam(FVector Start, FVector End, double Foot, double Tip, int Sides, FLinearColor Color)
{
    const FVector Axis = (End-Start).GetSafeNormal();
    if (Axis.IsNearlyZero()) return;
    FVector X,Y;
    Axis.FindBestAxisVectors(X,Y);
    if (FVector::DotProduct(FVector::CrossProduct(X,Y),Axis)<0.) Y=-Y;
    auto Offset = [&](int I) { const double A=2.*PI*I/Sides; return X*FMath::Cos(A)+Y*FMath::Sin(A); };
    for (int I=0; I<Sides; ++I)
    {
        const FVector U=Offset(I), V=Offset(I+1);
        Quad(Start+U*Foot,Start+V*Foot,End+V*Tip,End+U*Tip,Color);
        Face(End,End+U*Tip,End+V*Tip,Color);
        Face(Start,Start+V*Foot,Start+U*Foot,Color);
    }
}
void FMesh::Ring(FVector Center,double Radius,double Width,FLinearColor Color,int Segments)
{
    for(int I=0; I<Segments; ++I)
    {
        const double A=2.*PI*I/Segments, B=2.*PI*(I+1)/Segments;
        const FVector U(FMath::Cos(A),FMath::Sin(A),0.), V(FMath::Cos(B),FMath::Sin(B),0.);
        Quad(Center+U*(Radius-Width),Center+U*Radius,Center+V*Radius,Center+V*(Radius-Width),Color);
    }
}
UProceduralMeshComponent* FMesh::Mount(USceneComponent* Parent, UMaterialInterface* Material, const TCHAR* Name,
    FVector Origin, bool Shadows) const
{
    AActor* Owner = Parent->GetOwner();
    auto* Part = NewObject<UProceduralMeshComponent>(Owner, FName(Name));
    Owner->AddInstanceComponent(Part);
    Part->SetupAttachment(Parent);
    Part->SetRelativeLocation(Origin);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCanEverAffectNavigation(false);
    Part->SetCastShadow(Shadows);
    Part->CreateMeshSection_LinearColor(0,Vertices,Indices,Normals,SurfaceUV,Colors,{},false,false);
    Part->SetMaterial(0,Material);
    Part->RegisterComponent();
    return Part;
}
UMaterialInterface* PaintMaterial()
{
    return LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Spillway/M_LanePaint.M_LanePaint"));
}
}
