#include "SurviveCapture.h"
#include "StudyTiming.h"
#include "SurvivePaths.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Slate/SlateViewportProvider.h"
#include "RenderingThread.h"
#include "RHIGPUReadback.h"
#include "RHICommandList.h"
#include "IImageWrapperModule.h"
#include "IImageWrapper.h"
#include "Async/Async.h"
#include "Misc/QueuedThreadPool.h"
#include "Misc/FileHelper.h"
#include "Modules/ModuleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"

namespace
{
    // A trial owns a process. Only the matching game backbuffer is eligible.
    // The render command queued during DrawHUD precedes Slate's present command.
    FDelegateHandle ClipDelegate;
    uint64 Requested = 0;
    SWindow* GameWindow = nullptr;
    FString Directory;
    double NextSampleTime = 0.;
    int32 Attempts = 0;
    IImageWrapperModule* Codec = nullptr;
    // Bound the encoding queue independently from the GPU buffers.
    TUniquePtr<FQueuedThreadPool> Encoding;
    struct FClipWrite
    {
        int64 Bytes;
        TFuture<void> Done;
    };
    TArray<FClipWrite> Writes;
    struct FSlot
    {
        TUniquePtr<FRHIGPUTextureReadback> Buffer;
        FIntPoint Extent;
        EPixelFormat Format = PF_Unknown;
        uint64 Frame = 0;
    };
    FSlot Slots[3];

    // Both common viewport sizes reduce by two. Use fixed channel shifts
    // and four exact samples so the compiler can vectorize a complete row.
    template<EPixelFormat Format>
    void FilterPairs(const uint32* Input,FColor* Output,int32 W,int32 H,int32 Stride)
    {
        constexpr int32 R=Format==PF_A2B10G10R10 ? 2 : Format==PF_R8G8B8A8 ? 0 : 16;
        constexpr int32 G=Format==PF_A2B10G10R10 ? 12 : 8;
        constexpr int32 B=Format==PF_A2B10G10R10 ? 22 : Format==PF_R8G8B8A8 ? 16 : 0;
        for (int32 Y=0; Y<H; ++Y)
        {
            const uint32* Top=Input+2*Y*Stride;
            const uint32* Bottom=Top+Stride;
            for (int32 X=0; X<W; ++X)
            {
                auto Mean=[&](int32 Shift) {
                    return (((Top[2*X]>>Shift)&255)+((Top[2*X+1]>>Shift)&255)
                          + ((Bottom[2*X]>>Shift)&255)+((Bottom[2*X+1]>>Shift)&255))>>2;
                };
                Output[Y*W+X]=FColor(Mean(R),Mean(G),Mean(B),255);
            }
        }
    }

    void Drain(FSlot& Slot)
    {
        if (!Slot.Frame || !Slot.Buffer->IsReady()) return;
        const uint64 Id = Slot.Frame;
        Slot.Frame = 0;
        int32 Pitch = 0, Height = 0;
        const uint32* Data = static_cast<const uint32*>(Slot.Buffer->Lock(Pitch, &Height));
        if (!Data) return;
        const auto Size = Slot.Extent;
        const int32 Scale = FMath::Max(2, FMath::DivideAndRoundUp(FMath::Max(Size.X,Size.Y), 960));
        const int32 W = Size.X / Scale, H = Size.Y / Scale;
        if (Pitch < Size.X || Height < Size.Y || W < 1 || H < 1) { Slot.Buffer->Unlock(); return; }
        // Keep the mapped GPU memory on the render thread only. Copy rows
        // without pitch padding, then resize and compress on the same worker.
        TArray<uint32> DataCopy;
        DataCopy.SetNumUninitialized(Size.X*Size.Y);
        if (Pitch==Size.X)
            FMemory::Memcpy(DataCopy.GetData(),Data,DataCopy.Num()*sizeof(uint32));
        else for (int32 Y=0; Y<Size.Y; ++Y)
            FMemory::Memcpy(DataCopy.GetData()+Y*Size.X,Data+Y*Pitch,Size.X*sizeof(uint32));
        Slot.Buffer->Unlock();
        Writes.Add(FClipWrite{int64(Size.X)*Size.Y*4, AsyncPool(*Encoding,[Id,W,H,Size,Scale,Format=Slot.Format,Source=MoveTemp(DataCopy)]()
        {
            TArray<FColor> Pixels;
            Pixels.SetNumUninitialized(W*H);
            // Box filtering preserves narrow strokes that fall between sampled pixels.
            const bool Packed = Format == PF_A2B10G10R10;
            const bool RedFirst = Format == PF_R8G8B8A8;
            const int32 Count = Scale*Scale;
            if (Scale==2)
            {
                if (Packed) FilterPairs<PF_A2B10G10R10>(Source.GetData(),Pixels.GetData(),W,H,Size.X);
                else if (RedFirst) FilterPairs<PF_R8G8B8A8>(Source.GetData(),Pixels.GetData(),W,H,Size.X);
                else FilterPairs<PF_B8G8R8A8>(Source.GetData(),Pixels.GetData(),W,H,Size.X);
            }
            else for (int32 Y=0; Y<H; ++Y)
            for (int32 X=0; X<W; ++X)
            {
                uint32 R=0,G=0,B=0;
                for (int32 K=0; K<Scale; ++K)
                {
                    const uint32* Row=Source.GetData()+(Y*Scale+K)*Size.X+X*Scale;
                    for (int32 I=0; I<Scale; ++I)
                    {
                        const uint32 C=Row[I];
                        if (Packed) { R+=(C>>2)&255; G+=(C>>12)&255; B+=(C>>22)&255; }
                        else { B+=C&255; G+=(C>>8)&255; R+=(C>>16)&255; }
                    }
                }
                if (RedFirst) Swap(R,B);
                Pixels[Y*W+X]=FColor(R/Count,G/Count,B/Count,255);
            }
            auto Image=Codec->CreateImageWrapper(EImageFormat::JPEG);
            if (!Image || !Image->SetRaw(Pixels.GetData(),Pixels.Num()*4,W,H,ERGBFormat::BGRA,8)) return;
            const auto& Bytes=Image->GetCompressed(88);
            if (!Bytes.IsEmpty()) FFileHelper::SaveArrayToFile(Bytes,*(Directory/FString::Printf(TEXT("%llu.jpg"),(unsigned long long)Id)),
                &IFileManager::Get(),FILEWRITE_NoReplaceExisting);
        })});
    }

    void OnPresent(SWindow& Window, ISlateViewportProvider& Provider)
    {
        if (&Window != GameWindow) return;
        for (auto& Slot: Slots) Drain(Slot);
        const uint64 Frame = Requested;
        Requested = 0;
        if (!Frame || Frame!=GFrameCounterRenderThread) return;
        Writes.RemoveAllSwap([](const FClipWrite& Job){ return Job.Done.IsReady(); },EAllowShrinking::No);
        FRHITexture* Texture=Provider.GetBackBufferResource();
        if (!Texture) return;
        const auto Format=Texture->GetFormat();
        const auto Extent=Texture->GetDesc().Extent;
        if ((Format!=PF_B8G8R8A8 && Format!=PF_R8G8B8A8 && Format!=PF_A2B10G10R10) ||
            Extent.X<=0 || Extent.Y<=0 || Extent.X>4096 || Extent.Y>4096) return;
        // Bound queued raw samples, including pending GPU copies. Skip a
        // sample under pressure instead of delaying an input or simulation step.
        int64 Bytes=int64(Extent.X)*Extent.Y*4;
        for (const auto& Slot: Slots)
            if (Slot.Frame) Bytes+=int64(Slot.Extent.X)*Slot.Extent.Y*4;
        for (const auto& Job: Writes) Bytes+=Job.Bytes;
        if (Bytes>96*1024*1024) return;
        for (auto& Slot: Slots)
        {
            if (Slot.Frame) continue;
            if (!Slot.Buffer || Extent!=Slot.Extent || Format!=Slot.Format)
                Slot.Buffer=MakeUnique<FRHIGPUTextureReadback>(TEXT("SurviveClip"));
            Slot.Frame=Frame;
            Slot.Format=Format;
            Slot.Extent=Extent;
            auto& Cmd=FRHICommandListExecutor::GetImmediateCommandList();
            Cmd.Transition(FRHITransitionInfo(Texture,ERHIAccess::Unknown,ERHIAccess::CopySrc));
            Slot.Buffer->EnqueueCopy(Cmd,Texture);
            Cmd.Transition(FRHITransitionInfo(Texture,ERHIAccess::CopySrc,ERHIAccess::Present));
            break;
        }
    }
}

void FSurviveCapture::Mark(const FStudyTiming& Timing, UWorld* World)
{
    static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("SurviveClips"));
    if (!Enabled || !Timing.Active() || !World || Attempts>=910 || !FSlateApplication::IsInitialized()) return;
    const double Now=FPlatformTime::Seconds();
    if (Now<NextSampleTime) return;
    UGameViewportClient* Client=World->GetGameViewport();
    if (!Client || !Client->GetWindow()) return;
    if (!ClipDelegate.IsValid())
    {
        Directory=SurvivePaths::SavedDirectory()/TEXT("Clips");
        if (!IFileManager::Get().MakeDirectory(*Directory,true)) return;
        Encoding.Reset(FQueuedThreadPool::Allocate());
        if (!Encoding || !Encoding->Create(1,1024*1024,TPri_BelowNormal,TEXT("SurviveJPEG"))) return;
        Codec=&FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
        ClipDelegate=FSlateApplication::Get().GetRenderer()->OnBackBufferReadyToPresent().AddStatic(&OnPresent);
    }
    NextSampleTime=FMath::Max(NextSampleTime+1./15.,Now+.025);
    ++Attempts;
    ENQUEUE_RENDER_COMMAND(MarkSurviveFrame)([Window=Client->GetWindow().Get(),Id=GFrameCounter](FRHICommandListImmediate&)
    {
        GameWindow=Window;
        Requested=Id;
    });
}

void FSurviveCapture::Finish()
{
    if (!ClipDelegate.IsValid()) return;
    FSlateApplication::Get().GetRenderer()->OnBackBufferReadyToPresent().Remove(ClipDelegate);
    ENQUEUE_RENDER_COMMAND(FinishSurviveFrames)([](FRHICommandListImmediate& Cmd)
    {
        Cmd.SubmitAndBlockUntilGPUIdle();
        for (auto& Slot: Slots) { Drain(Slot); Slot.Buffer.Reset(); }
    });
    FlushRenderingCommands();
    for (auto& Job: Writes) Job.Done.Wait();
    Writes.Empty();
    Encoding->Destroy();
    Encoding.Reset();
    UE_LOG(LogTemp,Display,TEXT("Survive clip requests=%d"),Attempts);
}
