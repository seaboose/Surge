#pragma once
// Original bounded math shared by the Unreal game and portable C++ checks.
// No engine types, global state, allocations, frame clocks or client authority.
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace SurviveSim
{
    struct Vec2 { double X = 0; double Y = 0; };
    struct Rect { double MinX; double MinY; double MaxX; double MaxY; };
    struct Path { std::array<Vec2, 34> Points{}; std::size_t Count = 0; };
    inline constexpr double ArenaHalfExtent = 1300.;
    inline constexpr double PawnCenterAboveFloor = 90.;
    inline constexpr double SpillwayFloorHeight(double Y)
    {
        const double Distance = (Y < 0. ? -Y : Y) - 320.;
        const double Run = Y < 0. ? 480. : 300.;
        return Distance <= 0. ? 0. : Distance >= Run ? 48. : 48. * Distance / Run;
    }
    inline constexpr std::array<Rect, 2> ArenaObstacles{{
        {-520., -430., -280., -70.}, {300., 240., 580., 480.}
    }};

    // The keep has a projecting arm, the east bank a stepped ridge, plus an isolated pier.
    inline constexpr std::array<Rect, 7> SurvivalObstacles{{
        {-680., -440., -340., 160.}, {300., 180., 460., 640.},
        {-900., 40., -675., 160.}, {455., 465., 730., 580.},
        {700., 550., 850., 720.}, {825., 695., 970., 820.},
        {-140., 420., -32., 528.}
    }};
    struct Layout
    {
        const Rect* Boxes;
        std::size_t Count;
        template<std::size_t N> constexpr Layout(const std::array<Rect,N>& Set) : Boxes(Set.data()), Count(N)
        { static_assert(N <= 8, "Visibility graph capacity exceeded"); }
        const Rect* begin() const { return Boxes; }
        const Rect* end() const { return Boxes + Count; }
        std::size_t size() const { return Count; }
        const Rect& operator[](std::size_t I) const { return Boxes[I]; }
    };
    // Earliest XY wall contact. Width against walls is independent of width against units.
    inline double WallContact(Vec2 From, Vec2 To, double Padding, Layout Walls)
    {
        double First = 1.;
        for (const Rect& Wall : Walls)
        {
            double Enter=0., Leave=1.;
            for (int Axis=0; Axis<2; ++Axis)
            {
                const double Start=Axis ? From.Y : From.X;
                const double Delta=(Axis ? To.Y : To.X)-Start;
                const double Low=(Axis ? Wall.MinY : Wall.MinX)-Padding;
                const double High=(Axis ? Wall.MaxY : Wall.MaxX)+Padding;
                if (std::abs(Delta)<1.e-10)
                {
                    if (Start<Low || Start>High) { Leave=-1.; break; }
                    continue;
                }
                const double A=(Low-Start)/Delta, B=(High-Start)/Delta;
                Enter=std::fmax(Enter,std::fmin(A,B));
                Leave=std::fmin(Leave,std::fmax(A,B));
            }
            if (Enter<=Leave) First=std::fmin(First,Enter);
        }
        return First;
    }

    inline bool Finite(Vec2 Point) { return std::isfinite(Point.X) && std::isfinite(Point.Y); }
    inline bool ValidRadius(double Radius)
    {
        return std::isfinite(Radius) && Radius >= 0. && Radius < ArenaHalfExtent;
    }
    inline Rect Expanded(Rect Box, double Radius)
    {
        return {Box.MinX - Radius, Box.MinY - Radius, Box.MaxX + Radius, Box.MaxY + Radius};
    }
    inline bool Contains(Rect Box, Vec2 Point)
    {
        return Point.X >= Box.MinX && Point.X <= Box.MaxX && Point.Y >= Box.MinY && Point.Y <= Box.MaxY;
    }
    inline bool IsWalkable(Vec2 Point, double Radius, const Layout& LayoutBoxes = ArenaObstacles)
    {
        if (!Finite(Point) || !ValidRadius(Radius) || std::abs(Point.X) >= ArenaHalfExtent - Radius ||
            std::abs(Point.Y) >= ArenaHalfExtent - Radius) return false;
        for (const auto& Box : LayoutBoxes) if (Contains(Expanded(Box, Radius), Point)) return false;
        return true;
    }
    inline bool SegmentClear(Vec2 From, Vec2 To, double Radius, const Layout& LayoutBoxes = ArenaObstacles)
    {
        if (!IsWalkable(From, Radius, LayoutBoxes) || !IsWalkable(To, Radius, LayoutBoxes)) return false;
        for (const auto& Obstacle : LayoutBoxes)
        {
            const auto Box = Expanded(Obstacle, Radius);
            double MinT = 0., MaxT = 1.;
            bool Intersects = true;
            for (unsigned Axis = 0; Axis < 2; ++Axis)
            {
                const double Start = Axis == 0 ? From.X : From.Y;
                const double Step = Axis == 0 ? To.X - From.X : To.Y - From.Y;
                const double Low = Axis == 0 ? Box.MinX : Box.MinY;
                const double High = Axis == 0 ? Box.MaxX : Box.MaxY;
                if (std::abs(Step) < 1e-12)
                {
                    if (Start < Low || Start > High) { Intersects = false; break; }
                    continue;
                }
                double A = (Low - Start) / Step, B = (High - Start) / Step;
                if (A > B) { const double Swap = A; A = B; B = Swap; }
                if (A > MinT) MinT = A;
                if (B < MaxT) MaxT = B;
                if (MinT > MaxT) { Intersects = false; break; }
            }
            if (Intersects) return false;
        }
        return true;
    }
    inline bool FindPath(Vec2 From, Vec2 To, double Radius, Path& Output, const Layout& LayoutBoxes = ArenaObstacles)
    {
        Output.Count = 0;
        if (!IsWalkable(From, Radius, LayoutBoxes) || !IsWalkable(To, Radius, LayoutBoxes)) return false;
        if (SegmentClear(From, To, Radius, LayoutBoxes))
        {
            Output.Points[Output.Count++] = To;
            return true;
        }
        constexpr std::size_t NodeCount = 34;
        static_assert(NodeCount <= 34, "Bounded arena graph capacity exceeded");
        std::array<Vec2, NodeCount> Nodes{};
        Nodes[0] = From;
        Nodes[1] = To;
        std::size_t NextNode = 2;
        for (const auto& Obstacle : LayoutBoxes)
        {
            const auto Box = Expanded(Obstacle, Radius + 2.);
            Nodes[NextNode++] = {Box.MinX, Box.MinY};
            Nodes[NextNode++] = {Box.MinX, Box.MaxY};
            Nodes[NextNode++] = {Box.MaxX, Box.MaxY};
            Nodes[NextNode++] = {Box.MaxX, Box.MinY};
        }
        const double Infinity = std::numeric_limits<double>::infinity();
        std::array<double, NodeCount> Cost{};
        std::array<std::size_t, NodeCount> Parent{};
        std::array<bool, NodeCount> Visited{};
        Cost.fill(Infinity);
        Parent.fill(NodeCount);
        Cost[0] = 0.;
        for (std::size_t Iteration = 0; Iteration < NextNode; ++Iteration)
        {
            std::size_t Best = NodeCount;
            for (std::size_t I = 0; I < NextNode; ++I)
                if (!Visited[I] && (Best == NodeCount || Cost[I] < Cost[Best])) Best = I;
            if (Best == NodeCount || !std::isfinite(Cost[Best])) return false;
            if (Best == 1) break;
            Visited[Best] = true;
            for (std::size_t Next = 0; Next < NextNode; ++Next)
            {
                if (Visited[Next] || Next == Best || !SegmentClear(Nodes[Best], Nodes[Next], Radius, LayoutBoxes)) continue;
                const double Candidate = Cost[Best] + std::hypot(Nodes[Next].X - Nodes[Best].X, Nodes[Next].Y - Nodes[Best].Y);
                if (Candidate < Cost[Next]) { Cost[Next] = Candidate; Parent[Next] = Best; }
            }
        }
        if (Parent[1] == NodeCount) return false;
        std::array<Vec2, NodeCount> Reverse{};
        std::size_t Count = 0;
        for (std::size_t Index = 1; Index != 0; Index = Parent[Index])
        {
            if (Index >= NodeCount || Count >= NodeCount) return false;
            Reverse[Count++] = Nodes[Index];
        }
        while (Count) Output.Points[Output.Count++] = Reverse[--Count];
        return true;
    }
    inline double ClampDashDistance(double Requested, double Minimum, double Maximum)
    {
        if (!std::isfinite(Requested) || !std::isfinite(Minimum) || !std::isfinite(Maximum) ||
            Requested <= 0. || Minimum < 0. || Maximum < Minimum) return 0.;
        return Requested < Minimum ? Minimum : Requested > Maximum ? Maximum : Requested;
    }
    inline double DashDistanceAt(double Elapsed, double Distance, double Speed)
    {
        if (!std::isfinite(Elapsed) || !std::isfinite(Distance) || !std::isfinite(Speed) ||
            Elapsed < 0. || Distance <= 0. || Speed <= 0.) return 0.;
        if (Elapsed == 0.) return 0.;
        // Compare time before multiplication to keep even large finite inputs bounded.
        return Elapsed >= Distance / Speed ? Distance : Elapsed * Speed;
    }
    inline double RelativeClearance(Vec2 ProjectileBefore, Vec2 ProjectileAfter,
        Vec2 PlayerBefore, Vec2 PlayerAfter, double CombinedRadius)
    {
        if (!Finite(ProjectileBefore) || !Finite(ProjectileAfter) || !Finite(PlayerBefore) || !Finite(PlayerAfter) ||
            !std::isfinite(CombinedRadius) || CombinedRadius < 0.) return std::numeric_limits<double>::infinity();
        const Vec2 Start{ProjectileBefore.X - PlayerBefore.X, ProjectileBefore.Y - PlayerBefore.Y};
        const Vec2 End{ProjectileAfter.X - PlayerAfter.X, ProjectileAfter.Y - PlayerAfter.Y};
        const Vec2 Delta{End.X - Start.X, End.Y - Start.Y};
        const double Denominator = Delta.X * Delta.X + Delta.Y * Delta.Y;
        double Alpha = Denominator > 0. ? -(Start.X * Delta.X + Start.Y * Delta.Y) / Denominator : 0.;
        Alpha = Alpha < 0. ? 0. : Alpha > 1. ? 1. : Alpha;
        const double Distance = std::hypot(Start.X + Delta.X * Alpha, Start.Y + Delta.Y * Alpha);
        return std::isfinite(Distance) ? Distance - CombinedRadius : std::numeric_limits<double>::infinity();
    }
    struct CaptureBudget
    {
        // Allow for request, adjustment and resolution rows in addition to
        // 60 s of movement samples and overlapping hazards. The queue stays fixed.
        static constexpr std::uint64_t MaxRows = 24576;
        static constexpr std::uint64_t MaxBytes = 24 * 1024 * 1024;
        static constexpr std::uint64_t TerminalReserve = 2048;
        static bool CanWrite(bool Terminal, std::uint64_t Rows, std::uint64_t Bytes, std::uint64_t NextBytes)
        {
            const std::uint64_t RowLimit = Terminal ? MaxRows : MaxRows - 1;
            const std::uint64_t ByteLimit = Terminal ? MaxBytes : MaxBytes - TerminalReserve;
            return Rows < RowLimit && Bytes <= ByteLimit && NextBytes <= ByteLimit - Bytes;
        }
    };
}
