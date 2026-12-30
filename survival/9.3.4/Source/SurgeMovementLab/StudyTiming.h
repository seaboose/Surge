#pragma once
#include "CoreMinimal.h"
#include "HAL/PlatformTime.h"

// A 60 s trial at 120 FPS needs 7,200 views. Continuous steering can
// generate 1,800 actions before presses, attacks and ability requests.
namespace SurviveTraceBudget
{
    inline constexpr int32 Views = 8192;
    inline constexpr int32 Actions = 4096;
    inline constexpr int32 Boundaries = 2 * Views + 256;
    inline constexpr int32 ViewBytes = 16 * 1024 * 1024;
}

// All methods here run on the game thread. The separate marker sink never
// references a player, viewport or UObject. This study uses one round/process.
class FStudyTiming
{
    struct FFrame
    {
        uint64 Engine;
        int32 Pulse;
    };
    struct FEdge
    {
        int32 Kind, Seq;
        double Event, Entry;
        bool Simulated, Ambiguous;
    };
    TArray<FFrame> Frames;
    TArray<FEdge> Edges;
    int32 Slots[6]={-1,-1,-1,-1,-1,-1};
    int32 Pending=-1, Pulse=-1;
    double Epoch=0., Until=0.;
    bool bPlayer=false, bActive=false, bWindow=false, bPatch=false, bOverflow=false;
public:
    bool Active() const { return bActive; }
    bool Patch() const { return bPatch && bActive; }
    bool White() const { return Pulse>=0 && FPlatformTime::Seconds()<Until; }
    void Start(double Time, bool Offscreen);
    void Frame(bool Lit);
    void Edge(int32 Kind, uint64 Timestamp, uint64 Entry, bool Simulated);
    void Clear();
    void Select(int32 Kind, bool Focus);
    void Bind(int32 Seq);
    void Finish(const FString& Raw, bool Complete);
};
