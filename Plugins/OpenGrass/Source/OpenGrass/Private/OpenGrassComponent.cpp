#include "OpenGrassComponent.h"

#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

bool FOpenGrassPlot::IsValid() const
{
    return Grid().Valid() && !Center.ContainsNaN() &&
           Density >= 0 && Density <= 1 && Scale >= .1f && Scale <= 4 &&
           EnterPixels >= 1 && LeavePixels > EnterPixels && FMath::IsFinite(LeavePixels);
}

UOpenGrassComponent::UOpenGrassComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    TuftMesh = FSoftObjectPath(TEXT("/OpenGrass/Meadow/SM_MeadowTuft.SM_MeadowTuft"));
    CardMesh = FSoftObjectPath(TEXT("/OpenGrass/Meadow/SM_MeadowCard.SM_MeadowCard"));
    TuftMaterial = FSoftObjectPath(TEXT("/OpenGrass/Meadow/M_MeadowTuft.M_MeadowTuft"));
    CardMaterial = FSoftObjectPath(TEXT("/OpenGrass/Meadow/M_MeadowCard.M_MeadowCard"));
}

bool UOpenGrassComponent::PlantFlat(const FOpenGrassPlot& Plot)
{
    return PlantOnSurface(Plot, [](FIntPoint, FVector&, float&) { return true; });
}

bool UOpenGrassComponent::PlantHeights(const FOpenGrassPlot& Plot, const TArray<float>& Heights)
{
    if (!Plot.IsValid() || Heights.Num() != Plot.Cells.X * Plot.Cells.Y ||
        Heights.ContainsByPredicate([](float H){return !FMath::IsFinite(H);})) return false;
    return PlantOnSurface(Plot, [&](FIntPoint Cell, FVector& Location, float&)
    {
        Location.Z = Heights[Cell.Y * Plot.Cells.X + Cell.X];
        return true;
    });
}

bool UOpenGrassComponent::PlantOnSurface(const FOpenGrassPlot& Plot, FSample Sample)
{
    if (!Plot.IsValid() || !IsRegistered() || !GetOwner()) return false;
    UStaticMesh* const Meshes[] = {TuftMesh.LoadSynchronous(), CardMesh.LoadSynchronous()};
    UMaterialInterface* const Materials[] = {TuftMaterial.LoadSynchronous(), CardMaterial.LoadSynchronous()};
    if (!Meshes[0] || !Meshes[1] || !Materials[0] || !Materials[1]) return false;

    // Build off to the side. Invalid surface samples leave the existing meadow intact.
    TArray<FTile> NewTiles;
    TArray<FTransform> NewRoots;
    const OpenGrass::Plot Grid = Plot.Grid();
    NewRoots.Reserve(FMath::CeilToInt(Grid.Columns * Grid.Rows * Plot.Density));
    bool bValid = true;
    const bool bComplete = OpenGrass::VisitTiles(Grid, [&](int X, int Y, int EndX, int EndY)
    {
        FBox Bounds(ForceInit);
        int32 First = NewRoots.Num();
        double Diameter = 0;
        for (int32 J = Y; J < EndY && bValid; ++J)
        for (int32 I = X; I < EndX; ++I)
        {
            const auto Root = OpenGrass::Candidate(Grid, I, J);
            if (Root.Chance >= Plot.Density) continue;
            FVector P = Plot.Center + FVector(Root.X, Root.Y, 0);
            float Scale = float(Root.Scale * Plot.Scale);
            if (!Sample({I,J}, P, Scale)) continue;
            if (P.ContainsNaN() || !(Scale > 0 && Scale <= 8))
            {
                bValid = false;
                break;
            }
            NewRoots.Emplace(FQuat(FVector::UpVector, Root.Yaw), P, FVector(Scale));
            Bounds += P;
            Diameter = FMath::Max(Diameter, 90. * Scale);
        }
        if (NewRoots.Num() > First)
            NewTiles.Add({Bounds.GetCenter(), Bounds.GetExtent().Size(), Diameter, First, NewRoots.Num()-First});
    });
    if (!bComplete || !bValid) return false;

    ClearMeadow();
    for (int32 Index = 0; Index < 2; ++Index)
    {
        auto* Batch = NewObject<UInstancedStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
        Batch->SetRemoveSwap();
        Batch->SetStaticMesh(Meshes[Index]);
        Batch->SetMobility(EComponentMobility::Movable);
        Batch->SetAbsolute(true, true, true);
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Batch->SetGenerateOverlapEvents(false);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetCastShadow(false);
        Batch->SetVisibleInRayTracing(false);
        Batch->SetForceDisableNanite(true);
        Batch->CreateDynamicMaterialInstance(0, Materials[Index]);
        Batches.Add(Batch);
        Batch->RegisterComponent();
    }
    Roots = MoveTemp(NewRoots);
    Tiles = MoveTemp(NewTiles);
    Ids.SetNum(Roots.Num());
    EnterPixels = Plot.EnterPixels;
    LeavePixels = Plot.LeavePixels;
    Counts.Roots = Roots.Num();
    Counts.Tiles = Tiles.Num();
    return true;
}

bool UOpenGrassComponent::UpdateView(FVector Eye, float HorizontalFov, int32 Width, EGrassDetail Detail)
{
    return UpdateWithPolicy(Eye, HorizontalFov, Width, Detail, OpenGrass::Distant);
}

bool UOpenGrassComponent::UpdateWithPolicy(FVector Eye, float HorizontalFov, int32 Width, EGrassDetail Detail,
                                           OpenGrass::LODPolicy Policy)
{
    OpenGrass::Projection Lens;
    if (Batches.Num() != 2 || Eye.ContainsNaN() || !Lens.Set(Width, HorizontalFov) || !Policy ||
        (Detail != EGrassDetail::Adaptive && Detail != EGrassDetail::Blades && Detail != EGrassDetail::Impostors))
        return false;

    // Group changes into at most one removal and one insertion per representation.
    // Instance IDs stay valid when Unreal swaps unrelated indices on removal.
    TArray<FPrimitiveInstanceId> Removed[2];
    TArray<FTransform> Added[2];
    TArray<int32> Changed[2];
    Counts.Moved = 0;
    for (FTile& Tile : Tiles)
    {
        const double Dist = FVector::Distance(Tile.Center, Eye) - Tile.Radius;
        const bool bCard = Detail == EGrassDetail::Impostors || (Detail == EGrassDetail::Adaptive &&
            Policy(Lens.Diameter(Tile.Diameter, Dist), EnterPixels, LeavePixels, Tile.Batch == 1));
        const int32 Next = bCard ? 1 : 0;
        if (Tile.Batch == Next) continue;
        if (Tile.Batch != INDEX_NONE)
        {
            Removed[Tile.Batch].Append(Ids.GetData() + Tile.First, Tile.Count);
            Counts.Moved += Tile.Count;
        }
        Tile.Batch = Next;
        Changed[Next].Add(int32(&Tile - Tiles.GetData()));
        Added[Next].Append(Roots.GetData() + Tile.First, Tile.Count);
    }
    for (int32 Index = 0; Index < 2; ++Index)
    {
        auto* Batch = Batches[Index].Get();
        if (!Removed[Index].IsEmpty()) Batch->RemoveInstancesById(Removed[Index], false);
        if (Added[Index].IsEmpty()) continue;
        const auto Result = Batch->AddInstancesById(Added[Index], false, false);
        check(Result.Num() == Added[Index].Num());
        int32 Offset = 0;
        for (int32 K : Changed[Index])
        {
            const auto& Tile = Tiles[K];
            for (int32 I = Tile.First; I < Tile.First + Tile.Count; ++I) Ids[I] = Result[Offset++];
        }
    }
    Counts.Tufts = Batches[0]->GetInstanceCount();
    Counts.Cards = Batches[1]->GetInstanceCount();
    return Counts.Tufts + Counts.Cards == Counts.Roots;
}

UMaterialInstanceDynamic* UOpenGrassComponent::GetGrassMaterial(bool bImpostor) const
{
    return Batches.Num() == 2 ? Cast<UMaterialInstanceDynamic>(Batches[bImpostor ? 1 : 0]->GetMaterial(0)) : nullptr;
}

void UOpenGrassComponent::ClearMeadow()
{
    for (auto& Batch : Batches)
        if (IsValid(Batch)) Batch->DestroyComponent();
    Batches.Reset();
    Roots.Empty();
    Tiles.Empty();
    Ids.Empty();
    Counts = {};
}

void UOpenGrassComponent::OnUnregister()
{
    ClearMeadow();
    Super::OnUnregister();
}
