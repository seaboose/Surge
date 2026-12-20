#include "SpillwayArt.h"
#include "LabCharacter.h"
#include "SurviveArena.h"
#include "SurviveSim.h"
#include "ProceduralMeshComponent.h"

namespace SpillwayArt
{
void FRunner::Build(ALabCharacter* Unit)
{
    auto* Material=PaintMaterial();
    auto* Root=Unit->GetRootComponent();
    const auto Cloth=Paint(0x207b96), Blue=Paint(0x194267), Hem=Paint(0x74c4c9);
    const auto Leather=Paint(0x40353b), Boots=Paint(0x303644), Metal=Paint(0x98afb0);
    const auto Gold=Paint(0xe2b665), Skin=Paint(0xe8af82), Hair=Paint(0x733d32), Crystal=Paint(0x7ffbe7);
    FMesh Torso;
    Torso.Lathe({},{{77,16,18},{91,18,23},{108,15,21},{132,22,32},{143,15,22}},10,Cloth);
    Torso.Lathe({},{{94,18,23},{101,18,23}},10,Leather);
    Torso.Lathe({15,0,98},{{-5,5,7},{5,5,7}},6,Gold);
    Torso.Lathe({0,0,0},{{132,21,31},{139,22,35},{149,15,21}},10,Blue);
    Torso.Lathe({},{{143,11,13},{154,10,11}},9,Skin);
    Torso.Lathe({2,0,0},{{147,8,10},{152,15,14},{164,18,17},{176,15,15},{181,10,10}},10,Skin);
    Torso.Lathe({-4,0,0},{{169,16,17},{175,19,18},{183,15,16},{186,7,10,-3}},10,Hair);
    Torso.Lathe({17,0,0},{{155,2,3},{160,5,3},{165,2,2}},6,Skin);
    for (int S : {-1,1}) {
        Torso.Beam({17,S*5.,166},{16,S*12.,167},1.6,1.3,5,Hair);
        Torso.Beam({17,S*6.,163},{16,S*10.,164},1.3,1.,5,Paint(0x283538));
        Torso.Beam({-4,S*15.,170},{-10,S*17.,155},5.5,2.,6,Hair);
    }
    Torso.Beam({-12,0,176},{-26,-3,188},10,8,7,Hair);
    Torso.Beam({-26,-3,188},{-41,-5,169},9,2,7,Hair);
    // Cross-body harness, collar, split coat and embroidered compass on the back.
    Torso.Beam({20,-18,133},{16,15,99},4,4,5,Leather);
    Torso.Beam({-20,-18,134},{-14,14,99},4,4,5,Gold);
    for(int Side : {-1,1})
    {
        const double S=Side;
        const FVector A(-12,S*29,143), B(-25,S*3,143), C(-36,S*4,86), D(-34,S*26,76), E(-27,S*32,102);
        Torso.Quad(A,B,C,E,Blue); Torso.Face(C,D,E,Cloth);
        Torso.Beam(D,E,1.8,1.4,5,Gold);
        Torso.Quad(FVector(9,S*22,99),FVector(-16,S*22,99),FVector(-22,S*27,73),FVector(15,S*25,69),Cloth);
        Torso.Lathe({-1,S*28,132},{{-6,15,11},{1,19,15},{9,15,13},{12,8,9}},8,Side<0?Metal:Gold);
        Torso.Lathe({-1,S*29,131},{{-5,17,14},{-2,18,14}},8,Gold);
        Torso.Beam({14,S*7,170},{17,S*13,170},1.6,1.1,5,Leather);
    }
    Torso.Quad({-28,0,135},{-31,8,124},{-34,0,112},{-31,-8,124},Gold);
    Torso.Face({-31,0,131},{-32,4,124},{-34,0,118},Hem);
    Body=Torso.Mount(Root,Material,TEXT("WardenBody"),{0,0,-88});
    for(int I=0;I<2;++I)
    {
        const double S=I?1.:-1.;
        FMesh Leg;
        Leg.Beam({0,0,0},{5,0,-36},12,9,8,Blue);
        Leg.Lathe({4,0,-36},{{-5,10,10},{0,13,12},{9,10,10}},7,Metal);
        Leg.Beam({4,0,-39},{-2,0,-73},10,7.5,8,Boots);
        Leg.Beam({3,0,-47},{1,0,-53},10.2,9.8,8,Gold);
        Leg.Lathe({4,0,-77},{{-4,16,9},{1,18,10},{10,11,9,0,0}},8,Leather);
        Legs[I]=Leg.Mount(Body,Material,I?TEXT("RightBoot"):TEXT("LeftBoot"),{0,S*12,81});
        FMesh Arm;
        Arm.Beam({0,0,-1},{0,S*4,-22},9,8,8,Cloth);
        Arm.Beam({0,S*4,-22},{14,S*3,-39},8,6.5,8,Metal);
        Arm.Beam({8,S*3,-32},{13,S*3,-38},8.6,7.6,8,Gold);
        Arm.Lathe({15,S*3,-42},{{-4,6,6},{2,7,7},{8,5,6}},7,Leather);
        if(I)
        {
            // Survey glaive, with a turquoise lens set in an open brass fork.
            const FVector Grip(16,3,-41),Dir=FVector(.42,.13,.90).GetSafeNormal();
            const FVector Head=Grip+Dir*79., Foot=Grip-Dir*67.;
            Arm.Beam(Foot,Head,3.3,3.8,8,Leather);
            Arm.Beam(Foot,Foot+Dir*12.,4.7,3.8,8,Gold);
            Arm.Beam(Head-Dir*12,Head,5,7,8,Gold);
            for(int K : {-1,1}) {
                const FVector Wing=Head+Dir*17+FVector(0,K*11,0);
                Arm.Beam(Head,Wing,4.3,3.6,6,Gold);
                Arm.Beam(Wing,Head+Dir*35,3.6,.7,6,Metal);
            }
            Arm.Lathe(Head+Dir*14.,{{-8,1,1},{1,7,7},{14,2,2}},6,Crystal);
        }
        Arms[I]=Arm.Mount(Body,Material,I?TEXT("SurveyGlaive"):TEXT("LeftGauntlet"),{2,S*31,132});
    }
    FMesh Selection;
    Selection.Ring({},52.5,2.8,Crystal);
    for(int I=0;I<4;++I) {
        const FVector V(FMath::Cos(I*PI/2.),FMath::Sin(I*PI/2.),0), T(-V.Y,V.X,0);
        Selection.Face(V*59,V*52+T*4,V*52-T*4,Gold);
    }
    Selection.Mount(Root,Material,TEXT("PlayerFootmark"),{0,0,-84},false);
    // A planted straw sparring dummy with a face, outstretched arms and a bullseye bib.
    FMesh Dummy;
    const auto Straw=Paint(0xf2cb78), Wrap=Paint(0x8f4535), Wood=Paint(0x593f32);
    Dummy.Lathe({},{{0,39,35},{7,40,36},{13,30,28}},10,Wood);
    Dummy.Beam({0,0,10},{0,0,105},11,10,8,Wood);
    Dummy.Beam({0,-54,88},{0,54,88},8,8,8,Wood);
    for (int Side : {-1,1}) {
        Dummy.Beam({0,Side*20.,88},{0,Side*51.,89},14,11,8,Straw);
        Dummy.Beam({0,Side*43.,89},{0,Side*48.,89},12,12,8,Wrap);
    }
    Dummy.Lathe({},{{45,15,18},{59,20,25},{90,23,31},{103,16,22}},10,Straw);
    Dummy.Lathe({},{{49,17,20},{55,19,22}},10,Wrap);
    Dummy.Lathe({},{{103,9,9},{110,15,16},{128,18,19},{138,12,13}},10,Straw);
    Dummy.Lathe({},{{125,19,20},{130,18,20}},10,Wrap);
    // The target faces the fixed camera and tilts upward for the overhead view.
    const FVector Face=FVector(-.70,-.44,.56).GetSafeNormal();
    const FVector Chest=FVector(0,0,78)+Face*23.;
    Dummy.Beam(Chest,Chest+Face*3.,27,27,24,Wrap);
    Dummy.Beam(Chest+Face*3.,Chest+Face*5.,18,18,24,Paint(0xffedca));
    Dummy.Beam(Chest+Face*5.,Chest+Face*7.,9,9,20,Wrap);
    TrainingDummy=Dummy.Mount(Root,Material,TEXT("TrainingDummy"));
    Body->SetRelativeRotation(FRotator(0,210.,0));
    Previous=Unit->GetActorLocation();
}
void FRunner::Animate(ALabCharacter* Unit,float DeltaSeconds)
{
    if (!Body) return;
    const FVector Here=Unit->GetActorLocation();
    const double Travel=FVector::Dist2D(Previous,Here);
    Previous=Here;
    const bool Moving=Travel>.05 && Travel<80. && DeltaSeconds>0;
    Stride+=Moving?Travel*.043:DeltaSeconds*2.;
    const double T=Unit->GetRoundElapsed(), Step=Moving?FMath::Sin(Stride):0.;
    if (Moving || Unit->TagWindup()) Body->SetRelativeRotation(FRotator::ZeroRotator);
    Body->SetRelativeLocation({0,0,-88.+(Moving?FMath::Abs(Step)*3.:1.2*FMath::Sin(T*2.5))});
    for(int I=0; I<2; ++I)
    {
        const double Swing=I?Step:-Step;
        Legs[I]->SetRelativeRotation(FRotator(24*Swing+(I?4.:-4.),0,0));
        Arms[I]->SetRelativeRotation(FRotator((Unit->TagWindup()&&I)?-48.:((I?-16.:8.)-16.*Swing),0,I?-8.:7.));
    }
    const FVector Target=Unit->DronePosition();
    TrainingDummy->SetWorldLocation({Target.X,Target.Y,ASurviveArena::OnFloor(Target).Z - SurviveSim::PawnCenterAboveFloor});
    const double Flash=Unit->TagFeedback();
    TrainingDummy->SetWorldRotation(FRotator(0,0,Flash*FMath::Sin(Flash*PI*2.)*8.));
    TrainingDummy->SetVisibility(Unit->HasSight(Target));

}
}
