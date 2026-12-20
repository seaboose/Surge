#pragma once
#include "CoreMinimal.h"

// Gameplay advances at integer 60 Hz. Render frames may consume zero or
// several steps. Accumulated time is never silently thrown away.
struct FSurvivalClock
{
    static constexpr int32 Hz = 60;
    static constexpr int32 Batch = 16;
    static constexpr double Seconds(uint64 Step) { return double(Step) / Hz; }
    static constexpr float Delta = 1.f / Hz;
    double Credit = 0.;
    int32 Consume(double SecondsElapsed)
    {
        if (!FMath::IsFinite(SecondsElapsed) || SecondsElapsed < 0.) return -1;
        Credit += SecondsElapsed * Hz;
        if (Credit > Hz) return -1;
        const int32 Count = FMath::Min(Batch, FMath::FloorToInt(Credit + 1.e-9));
        Credit -= Count;
        return Count;
    }
};
