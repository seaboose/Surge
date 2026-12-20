#pragma once

#include <string_view>
#include <charconv>

// Each line names one existing local study action. The ordinary game handlers
// and the existing study clock decide whether and when the request takes effect.
namespace SurviveStudyActions
{
constexpr int MaxBytes = 65536;
constexpr int MaxActions = 2048;

struct Step { int Action=0, AtMs=-1, X=0, Y=0; bool Aimed=false; };

inline bool Number(std::string_view Text,int Low,int High,int& Value)
{
    if (Text.empty()) return false;
    const auto Parsed=std::from_chars(Text.data(),Text.data()+Text.size(),Value);
    return Parsed.ec==std::errc{} && Parsed.ptr==Text.data()+Text.size() && Value>=Low && Value<=High;
}
inline std::string_view Word(std::string_view& Line)
{
    const auto N=Line.find(' ');
    const auto First=Line.substr(0,N);
    Line=N==Line.npos ? std::string_view{} : Line.substr(N+1);
    return First;
}
inline bool Parse(std::string_view text, Step (&actions)[MaxActions], int& count)
{
    count = 0;
    if (text.empty() || text.size() > MaxBytes) return false;
    int parsed = 0, lastTime=-1;
    while (!text.empty())
    {
        if (parsed == MaxActions) return false;
        const auto newline = text.find('\n');
        auto token = text.substr(0, newline);
        if (newline != text.npos && !token.empty() && token.back() == '\r') token.remove_suffix(1);
        Step step;
        auto name=Word(token);
        if (!name.empty() && name.front()=='@') {
            if (!Number(name.substr(1),0,59999,step.AtMs) || step.AtMs<=lastTime) return false;
            lastTime=step.AtMs;
            name=Word(token);
        }
        // Journal IDs remain stable even after retiring a command.
        if (name=="walk" || (step.AtMs<0 && name=="walk_a")) step.Action=0;
        else if (name=="dash") step.Action=2;
        else if (name=="stop") step.Action=4;
        else if (name=="attack_move") step.Action=6;
        else if (name=="shield") step.Action=8;
        else if (name=="root") step.Action=9;
        else if (name=="bolt") step.Action=10;
        else return false;
        if (!token.empty()) {
            const auto x=Word(token), y=Word(token);
            if (step.Action==4 || !Number(x,-1300,1300,step.X) || !Number(y,-1300,1300,step.Y) || !token.empty()) return false;
            step.Aimed=true;
        } else if (name=="walk") return false;
        actions[parsed++]=step;
        if (newline == text.npos) break;
        text.remove_prefix(newline + 1);
    }
    count = parsed;
    return true;
}
inline bool Parse(std::string_view text,int (&actions)[MaxActions],int& count)
{
    Step steps[MaxActions];
    if (!Parse(text,steps,count)) return false;
    for (int i=0;i<count;++i) actions[i]=steps[i].Action;
    return true;
}
}
