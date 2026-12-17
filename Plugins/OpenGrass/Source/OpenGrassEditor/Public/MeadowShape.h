// Original meadow tuft. The same vertices feed the static mesh and orthographic atlas.
#pragma once

#include "GrassScatter.h"
#include <array>

namespace OpenGrass
{
constexpr int Blades = 64;
constexpr int Triangles = Blades * 3;
constexpr int Side = 8;
constexpr int TilePixels = 64;
constexpr int AtlasSize = Side * TilePixels;
constexpr int Gutter = 4;
constexpr double CenterZ = 26;
constexpr double HalfSpan = 64;

struct Point
{
    double X, Y, Z;

    Point operator+(Point B) const { return {X+B.X, Y+B.Y, Z+B.Z}; }
    Point operator-(Point B) const { return {X-B.X, Y-B.Y, Z-B.Z}; }
    Point operator*(double S) const { return {X*S, Y*S, Z*S}; }
    double Dot(Point B) const { return X*B.X + Y*B.Y + Z*B.Z; }
    Point Cross(Point B) const { return {Y*B.Z - Z*B.Y, Z*B.X - X*B.Z, X*B.Y - Y*B.X}; }
};

struct Vertex
{
    Point P, Color;
    double U, V;
};
using Face = std::array<Vertex, 3>;

template <class Visitor>
void Tuft(Visitor Emit)
{
    for (std::uint32_t I = 0; I < Blades; ++I)
    {
        const auto Key = Mix(I + 701);
        const double Angle = Unit(Key) * 2 * Pi;
        const double R = 36 * std::sqrt(Unit(Key + 1));
        const double Facing = Angle + (Unit(Key + 2) * 2 - 1) * 2.4;
        const Point Base{R * std::cos(Angle), R * std::sin(Angle), -2};
        const Point Lean{std::cos(Facing), std::sin(Facing), 0};
        const Point Edge{-Lean.Y, Lean.X, 0};
        const double Reach = 7 + 12 * Unit(Key + 3);
        const double H = 27 + 30 * Unit(Key + 4);
        const double W = 1.55 + Unit(Key + 5);
        const double Warm = Unit(Key + 6);
        const Point Tint{.116 + .16 * Warm, .209 + .09 * Warm, .033 + .043 * Warm};
        const auto V = [&](double T, double Sideways) -> Vertex
        {
            const Point Pos = Base + Point{0, 0, H*T} + Lean*(T*T*Reach) + Edge*(Sideways*W);
            return {Pos, Tint * (.26 + .90*T), H*T, T};
        };
        const Vertex A = V(0,-1), B = V(0,1), C = V(.57,-.63), D = V(.57,.63), E = V(1,0);
        Emit(Face{A,B,C});
        Emit(Face{C,B,D});
        Emit(Face{C,D,E});
    }
}

template <class Visitor>
void Card(Visitor Emit)
{
    auto V = [](double U, double VCoord) -> Vertex
    {
        return {{0, (U*2-1)*HalfSpan, CenterZ + (1-VCoord*2)*HalfSpan}, {1,1,1}, U, VCoord};
    };
    const Vertex A = V(0,1), B = V(1,1), C = V(0,0), D = V(1,0);
    Emit(Face{A,B,C});
    Emit(Face{C,B,D});
}
} // namespace OpenGrass
