// Bake a linear premultiplied BGRA atlas without an importer, source paths or texture sidecars.
#include "MeadowShape.h"
#include "OpenImpostorMath.h"
#include <cstdio>
#include <fstream>
#include <limits>
#include <vector>

namespace
{
using namespace OpenGrass;
constexpr int Samples = 4;
constexpr int Span = TilePixels * Samples;
constexpr auto Layout = OpenImpostor::Layout::UpperHemisphere;

struct Pixel
{
    double Depth = -std::numeric_limits<double>::infinity();
    Point Color{};
};

void Rasterize(const Face& F, std::vector<Pixel>& Buffer)
{
    const auto A = F[0].P, B = F[1].P, C = F[2].P;
    const auto D = B - A, E = C - A;
    const double Area = D.Cross(E).Z;
    if (std::abs(Area) < 1.e-8) return;
    auto Bound = [](double V){return std::clamp(int(V), 0, Span - 1);};
    const int Left = Bound(std::min({A.X, B.X, C.X})), Right = Bound(std::max({A.X, B.X, C.X}));
    const int Top = Bound(std::min({A.Y, B.Y, C.Y})), Bottom = Bound(std::max({A.Y, B.Y, C.Y}));
    for (int Y = Top; Y <= Bottom; ++Y)
    for (int X = Left; X <= Right; ++X)
    {
        const Point Local{X+.5-A.X, Y+.5-A.Y, 0};
        const double U = Local.Cross(E).Z/Area, V = D.Cross(Local).Z/Area;
        if (U < 0 || V < 0 || U+V > 1) continue;
        auto& Target = Buffer[Y*Span + X];
        const double Z = A.Z + U*D.Z + V*E.Z;
        if (Z <= Target.Depth) continue;
        Target = {Z, F[0].Color*(1-U-V) + F[1].Color*U + F[2].Color*V};
    }
}

bool Bake(int Index, std::vector<unsigned char>& Atlas, int& Coverage)
{
    OpenImpostor::Direction View;
    if (!OpenImpostor::CaptureDirection(Side, Index, Layout, View)) return false;
    OpenImpostor::Blend Choice;
    if (!OpenImpostor::SelectFrames(View, Side, Layout, Choice) || Choice.Nearest != Index) return false;
    const Point D{View.X, View.Y, View.Z};
    const double Scale = std::hypot(D.X, D.Y);
    const Point Right = Scale < 1.e-7 ? Point{0,1,0} : Point{-D.Y/Scale, D.X/Scale, 0};
    const auto Up = D.Cross(Right);
    std::vector<Pixel> Buffer(Span*Span);
    bool Inside = true;
    Tuft([&](Face F)
    {
        for (auto& V : F)
        {
            const auto P = V.P - Point{0, 0, CenterZ};
            const OpenImpostor::UV Local{.5 + P.Dot(Right)/(2*HalfSpan), .5 - P.Dot(Up)/(2*HalfSpan)};
            OpenImpostor::UV UV;
            if (!OpenImpostor::AtlasUV(Side, Index, TilePixels, Gutter, Local, UV))
            {
                Inside = false;
                return;
            }
            V.P = {(UV.U*Side - Index%Side)*Span, (UV.V*Side - Index/Side)*Span, P.Dot(D)};
        }
        Rasterize(F, Buffer);
    });
    if (!Inside) return false;
    Coverage = 0;
    for (int Y = 0; Y < TilePixels; ++Y)
    for (int X = 0; X < TilePixels; ++X)
    {
        int Count = 0;
        Point Sum{};
        for (int J = 0; J < Samples; ++J)
        for (int K = 0; K < Samples; ++K)
        {
            const auto& P = Buffer[(Y*Samples+J)*Span+X*Samples+K];
            if (!std::isfinite(P.Depth)) continue;
            ++Count;
            Sum = Sum + P.Color;
        }
        if (Count && (X < Gutter || X >= TilePixels-Gutter || Y < Gutter || Y >= TilePixels-Gutter))
            return false;
        Coverage += Count;
        const int Offset = ((Index/Side*TilePixels+Y)*AtlasSize+Index%Side*TilePixels+X)*4;
        auto Byte = [](double Value)
        {
            return static_cast<unsigned char>(std::lround(255*Value/(Samples*Samples)));
        };
        Atlas[Offset] = Byte(Sum.Z);
        Atlas[Offset+1] = Byte(Sum.Y);
        Atlas[Offset+2] = Byte(Sum.X);
        Atlas[Offset+3] = Byte(Count);
    }
    return Coverage > 0;
}
}

int main(int Argc, char** Argv)
{
    if (Argc != 2) return 1;
    std::vector<unsigned char> Atlas(AtlasSize*AtlasSize*4);
    int Lowest = Span*Span, Highest = 0;
    for (int I = 0; I < Side*Side; ++I)
    {
        int Covered = 0;
        if (!Bake(I, Atlas, Covered))
        {
            std::fprintf(stderr, "Invalid atlas frame %d\n", I);
            return 1;
        }
        Lowest = std::min(Lowest, Covered);
        Highest = std::max(Highest, Covered);
    }
    std::printf("Coverage range: %d to %d samples out of %d.\n", Lowest, Highest, Span*Span);
    if (Lowest <= Span*Span/20) return 1;
    std::ofstream Out(Argv[1], std::ios::binary);
    Out.write(reinterpret_cast<const char*>(Atlas.data()), static_cast<std::streamsize>(Atlas.size()));
    Out.close();
    if (!Out) return 1;
    std::printf("Verified %d upper hemisphere views and isolated gutters.\n", Side*Side);
    return 0;
}
