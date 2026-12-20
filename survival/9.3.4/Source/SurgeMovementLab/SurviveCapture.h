#pragma once
class FStudyTiming;
class UWorld;

namespace FSurviveCapture
{
    void Mark(const FStudyTiming& Timing, UWorld* World);
    void Finish();
}
