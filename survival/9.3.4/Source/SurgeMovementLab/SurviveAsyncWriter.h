#pragma once

#include "CoreMinimal.h"
#include "HAL/Runnable.h"
#include "HAL/CriticalSection.h"
#include "HAL/Event.h"
#include "HAL/RunnableThread.h"

// One authority, one append-only stream, one consumer. Only the owner starts,
// enqueues, closes and destroys. No UObjects cross the thread boundary.
class FSurviveAsyncWriter final : private FRunnable
{
public:
    static constexpr int32 BankBytes = 128 * 1024;
    static constexpr int32 BankRows = 64;
    static constexpr int32 MaxLineBytes = 4096;

    struct FStats
    {
        int64 AcceptedBytes = 0, WrittenBytes = 0;
        int32 Accepted = 0, Written = 0, Batches = 0, PeakRows = 0, PeakBytes = 0;
        int32 Rejected = 0;
        bool bOverflow = false, bWriteError = false;
        double DrainMs = 0.;
    };

    FSurviveAsyncWriter() = default;
    FSurviveAsyncWriter(const FSurviveAsyncWriter&) = delete;
    FSurviveAsyncWriter& operator=(const FSurviveAsyncWriter&) = delete;
    virtual ~FSurviveAsyncWriter() override;
    bool Start(const FString& Filename);
    bool Enqueue(const uint8* Line, int32 Bytes);
    bool Close();
    FStats Snapshot();
#if WITH_DEV_AUTOMATION_TESTS
    // Injectable sink for a paused consumer and simulated disk failure.
    TFunction<bool(const TArray<uint8>&)> TestSink;
    void FlushForTest() { Wake->Trigger(); }
#endif
private:
    virtual uint32 Run() override;
    FString Path;
    FCriticalSection Guard;
    FEvent* Wake = nullptr;
    FRunnableThread* Worker = nullptr;
    TArray<uint8> Pending, Sending;
    int32 PendingRows = 0;
    bool bStarted = false, bClosing = false;
    FStats Stats;
};
