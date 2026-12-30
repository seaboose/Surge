#pragma once
#include "CoreMinimal.h"

class FSocket;
class FInternetAddr;

// One outstanding, prevalidated dash in this local, one-round study.
// No local time or cooldown crosses the wire. Poll runs on the game thread.
class FDashLink
{
    FSocket* Socket=nullptr;
    TSharedPtr<FInternetAddr> Target;
    FString Prefix, Wire;
    struct FPending
    {
        FString Ability;
        FVector Goal;
        int32 N, Seq;
        double Sent, Received;
        TCHAR Verdict;
    };
    TArray<FPending> Entries;
    bool Enabled=false, Failed=false, Waiting=false;
public:
    void Start(const FString& Session, bool Supported);
    bool Active() const { return Enabled; }
    bool Busy() const { return Waiting; }
    bool Submit(const FString& Ability,const FVector& Goal,int32 Seq,double At);
    bool Poll(double At,FString& Ability,FVector& Goal,bool& Grant);
    void Finish(const FString& Path);
};
