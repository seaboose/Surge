#include "SurviveAsyncWriter.h"
#include "Misc/Paths.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/ScopeLock.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Windows/WindowsHWrapper.h"

FSurviveAsyncWriter::~FSurviveAsyncWriter()
{
    Close();
}

bool FSurviveAsyncWriter::Start(const FString& Filename)
{
    if (bStarted || Filename.IsEmpty() || !FPlatformProcess::SupportsMultithreading()) return false;
    Path = Filename;
    Pending.Reserve(BankBytes);
    Sending.Reserve(BankBytes);
    Wake = FPlatformProcess::GetSynchEventFromPool(false);
    if (!Wake) return false;
    Worker = FRunnableThread::Create(this, TEXT("SurviveV3Writer"), 0, TPri_BelowNormal);
    if (!Worker)
    {
        FPlatformProcess::ReturnSynchEventToPool(Wake);
        Wake = nullptr;
        return false;
    }
    bStarted = true;
    return true;
}

FSurviveAsyncWriter::FStats FSurviveAsyncWriter::Snapshot()
{
    FScopeLock Lock(&Guard);
    return Stats;
}

bool FSurviveAsyncWriter::Enqueue(const uint8* Line, int32 Bytes)
{
    if (!Worker) return false;
    bool bSignal = false;
    {
        FScopeLock Lock(&Guard);
        if (bClosing) return false;
        if (!Line || Bytes <= 0 || Bytes > MaxLineBytes || Line[Bytes-1] != '\n' ||
            PendingRows >= BankRows || Bytes > BankBytes-Pending.Num())
        {
            // Seal the prefix. There can be no later successful terminal event.
            Stats.bOverflow = Bytes > MaxLineBytes || PendingRows >= BankRows || Bytes > BankBytes-Pending.Num();
            ++Stats.Rejected;
            bClosing = true;
            Wake->Trigger();
            return false;
        }
        Pending.Append(Line, Bytes);
        ++PendingRows;
        ++Stats.Accepted;
        Stats.AcceptedBytes += Bytes;
        Stats.PeakRows = FMath::Max(Stats.PeakRows,Stats.Accepted-Stats.Written);
        Stats.PeakBytes = FMath::Max(Stats.PeakBytes,int32(Stats.AcceptedBytes-Stats.WrittenBytes));
        bSignal = Stats.Accepted == 1 || PendingRows >= 16;
    }
    if (bSignal) Wake->Trigger();
    return true;
}

uint32 FSurviveAsyncWriter::Run()
{
    // The timed fixture already targets Win64. CREATE_NEW is atomic and
    // FILE_SHARE_READ lets the local recorder follow the growing file.
    HANDLE Output = INVALID_HANDLE_VALUE;
    const uint32 WaitMs = FParse::Param(FCommandLine::Get(),TEXT("SurviveBatch100")) ? 100u : 50u;
    int32 WakeCount = 0;
    for (;;)
    {
        // Auto-reset notifications can coalesce. The timeout also publishes
        // low-volume activity. It is not a guarantee when storage stalls.
        Wake->Wait(WaitMs);
        ++WakeCount;
        int32 Count = 0;
        {
            FScopeLock Lock(&Guard);
            if (PendingRows == 0)
            {
                if (bClosing) break;
                continue;
            }
            Swap(Sending,Pending);
            Count = PendingRows;
            PendingRows = 0;
        }
        bool bOK = false;
#if WITH_DEV_AUTOMATION_TESTS
        if (TestSink)
            bOK = TestSink(Sending);
        else
#endif
        {
            if (Output == INVALID_HANDLE_VALUE)
            {
                FString File = FPaths::ConvertRelativePathToFull(Path);
                FPaths::MakePlatformFilename(File);
                Output = ::CreateFileW(*File, GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                    CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
            }
            if (Output != INVALID_HANDLE_VALUE)
            {
                DWORD Sent = 0;
                const DWORD Bytes = DWORD(Sending.Num());
                bOK = ::WriteFile(Output, Sending.GetData(), Bytes, &Sent, nullptr) && Sent == Bytes;
            }
        }
        {
            FScopeLock Lock(&Guard);
            if (!bOK)
            {
                // Never retry a possibly partial batch or write past a gap.
                Stats.bWriteError = true;
                bClosing = true;
                break;
            }
            ++Stats.Batches;
            Stats.Written += Count;
            Stats.WrittenBytes += Sending.Num();
            Sending.Reset();
            if (bClosing && PendingRows == 0) break;
            if (bClosing || PendingRows >= 16) Wake->Trigger();
        }
    }
    if (Output != INVALID_HANDLE_VALUE)
    {
        LARGE_INTEGER Length{};
        const bool bMeasured = ::GetFileSizeEx(Output, &Length) != 0;
        const bool bClosed = ::CloseHandle(Output) != 0;
        FScopeLock Lock(&Guard);
        if (!bClosed || !bMeasured || Length.QuadPart != Stats.WrittenBytes) Stats.bWriteError = true;
    }
    // One reading per worker lifetime, excluding this log and thread teardown.
    FILETIME Creation{}, Exit{}, Kernel{}, User{};
    ULONG64 Cycles = 0;
    if (::GetThreadTimes(::GetCurrentThread(), &Creation, &Exit, &Kernel, &User) &&
        ::QueryThreadCycleTime(::GetCurrentThread(), &Cycles))
    {
        auto Ms = [](FILETIME V) { return (double(V.dwHighDateTime)*4294967296. + double(V.dwLowDateTime)) * 1.e-4; };
        UE_LOG(LogTemp, Display, TEXT("Order worker waitMs=%u wakes=%d cpuMs=%.6f cycles=%llu"),
            WaitMs, WakeCount, Ms(Kernel)+Ms(User), (unsigned long long)Cycles);
    }
    return 0;
}

bool FSurviveAsyncWriter::Close()
{
    if (Worker)
    {
        const double Begin = FPlatformTime::Seconds();
        {
            FScopeLock Lock(&Guard);
            bClosing = true;
        }
        Wake->Trigger();
        Worker->WaitForCompletion();
        delete Worker;
        Worker = nullptr;
        FPlatformProcess::ReturnSynchEventToPool(Wake);
        Wake = nullptr;
        Stats.DrainMs = (FPlatformTime::Seconds()-Begin)*1000.;
    }
    return bStarted && !Stats.bWriteError && !Stats.Rejected && Stats.Accepted == Stats.Written &&
        Stats.AcceptedBytes == Stats.WrittenBytes;
}
