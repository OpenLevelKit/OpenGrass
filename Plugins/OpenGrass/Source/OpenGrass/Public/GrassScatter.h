// Portable scatter and projection. Units are centimetres and horizontal pixels.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace OpenGrass
{
inline constexpr int TileSide = 8;
inline constexpr int MaxCandidates = 262144;
inline constexpr int MaxSide = 2048;
inline constexpr double Pi = 3.14159265358979323846;

struct Plot
{
    int Columns, Rows;
    double Spacing;
    std::uint32_t Seed;

    [[nodiscard]] bool Valid() const
    {
        return Columns > 0 && Rows > 0 && Columns <= MaxSide && Rows <= MaxSide &&
            Columns * Rows <= MaxCandidates && Spacing >= 5 && Spacing <= 10000;
    }
};

struct Root
{
    double X, Y, Yaw, Scale, Chance;
};

[[nodiscard]] inline std::uint32_t Mix(std::uint32_t Value)
{
    Value ^= Value >> 16;
    Value *= 0x7feb352du;
    Value ^= Value >> 15;
    Value *= 0x846ca68bu;
    return Value ^ (Value >> 16);
}

[[nodiscard]] inline double Unit(std::uint32_t Seed)
{
    return double(Mix(Seed) >> 8) * (1.0 / 16777216.0);
}

// Each integer cell owns one candidate. Skipping a wet cell cannot move its neighbours.
[[nodiscard]] inline Root Candidate(const Plot& P, int Column, int Row)
{
    const auto Key = Mix(P.Seed ^ Mix(std::uint32_t(Column) + std::uint32_t(Row) * MaxSide));
    return {
        (Column + .06 + .88 * Unit(Key) - P.Columns * .5) * P.Spacing,
        (Row + .06 + .88 * Unit(Key + 1) - P.Rows * .5) * P.Spacing,
        2 * Pi * Unit(Key + 2), .77 + .46 * Unit(Key + 3), Unit(Key + 4)
    };
}

template <class Visitor>
[[nodiscard]] bool VisitTiles(const Plot& P, Visitor Visit)
{
    if (!P.Valid()) return false;
    for (int Y = 0; Y < P.Rows; Y += TileSide)
    for (int X = 0; X < P.Columns; X += TileSide)
        Visit(X, Y, std::min(X + TileSide, P.Columns), std::min(Y + TileSide, P.Rows));
    return true;
}

struct Projection
{
    double PixelScale = 0;

    [[nodiscard]] bool Set(int Width, double FovDegrees)
    {
        PixelScale = 0;
        if (Width < 1 || Width > 65536 || !(FovDegrees >= 1 && FovDegrees < 179))
            return false;
        PixelScale = Width * .5 / std::tan(FovDegrees * Pi / 360.);
        return true;
    }

    [[nodiscard]] double Diameter(double Span, double Distance) const
    {
        if (!(PixelScale > 0 && Span > 0 && Distance > 0) || !std::isfinite(Distance))
            return std::numeric_limits<double>::infinity();
        return PixelScale * Span / Distance;
    }
};

using LODPolicy = bool (*)(double Size, double Enter, double Leave, bool WasCard);

[[nodiscard]] inline bool Distant(double Size, double Enter, double Leave, bool WasCard)
{
    return std::isfinite(Size) && Size >= 0 && Enter > 0 && Leave > Enter &&
        (WasCard ? Size < Leave : Size <= Enter);
}
} // namespace OpenGrass
