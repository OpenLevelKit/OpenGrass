#include "MeadowShape.h"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace OpenGrass;

int main()
{
    const Plot P{103, 77, 83, 730};
    std::vector<bool> Seen(P.Columns * P.Rows);
    int Tiles = 0;
    assert(VisitTiles(P, [&](int X, int Y, int EndX, int EndY)
    {
        ++Tiles;
        assert(EndX-X <= TileSide && EndY-Y <= TileSide);
        for (int J=Y; J<EndY; ++J)
        for (int I=X; I<EndX; ++I)
        {
            const auto A = Candidate(P,I,J);
            const int Index = J*P.Columns+I;
            assert(!Seen[Index]);
            Seen[Index] = true;
            assert(std::abs(A.X/P.Spacing - (I+.5-P.Columns*.5)) < .45);
            assert(std::abs(A.Y/P.Spacing - (J+.5-P.Rows*.5)) < .45);
            assert(A.Yaw >= 0 && A.Yaw < 2*Pi && A.Scale >= .77 && A.Scale <= 1.23);
            assert(A.Chance >= 0 && A.Chance < 1);
            assert(A.X == Candidate(P,I,J).X);
        }
    }));
    assert(Tiles == 130 && std::all_of(Seen.begin(), Seen.end(), [](bool V){return V;}));
    assert(Candidate(P,0,0).X != Candidate({103,77,83,731},0,0).X);
    const double Bad = std::numeric_limits<double>::quiet_NaN();
    for (Plot Invalid : {Plot{2048,2048,80,0}, {0,3,80,0}, {-1,1,80,0}, {1,1,Bad,0}, {1,1,0,0},
                         {std::numeric_limits<int>::max(),2048,80,0}})
        assert(!VisitTiles(Invalid, [](int,int,int,int){assert(false);}));
    Projection Lens;
    assert(Lens.Set(1920,90));
    assert(std::abs(Lens.Diameter(100,4000)-24) < .00001);
    assert(!Distant(26,24,28,false) && Distant(26,24,28,true));
    assert(Distant(24,24,28,false) && !Distant(28,24,28,true));
    assert(!Distant(Bad,24,28,true) && !Distant(0,24,24,true));
    assert(!Distant(Lens.Diameter(100,0),24,28,true));
    assert(!Lens.Set(0,80) && !Lens.Set(1024,Bad) && !Lens.Set(1024,179));
    int Count = 0;
    Tuft([&](Face F)
    {
        ++Count;
        for (const auto& V : F)
        {
            const auto P1 = V.P - Point{0,0,CenterZ};
            assert(P1.Dot(P1) < HalfSpan*HalfSpan);
            assert(V.V >= 0 && V.V <= 1 && V.U >= 0);
        }
        const auto N = (F[1].P-F[0].P).Cross(F[2].P-F[0].P);
        assert(N.Dot(N) > 0);
    });
    assert(Count == Triangles);
    Card([&](Face){++Count;});
    assert(Count == Triangles+2);
    std::printf("Stable scatter, partial tiles, projection, hysteresis and clump geometry passed.\n");
}
