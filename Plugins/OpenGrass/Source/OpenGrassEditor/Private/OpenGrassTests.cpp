#include "OpenGrassComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Editor.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

namespace
{
UOpenGrassComponent* CreateField()
{
    UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
    if (!World) return nullptr;
    FActorSpawnParameters Params;
    Params.ObjectFlags = RF_Transient;
    auto* Owner = World->SpawnActor<AActor>(Params);
    if (!Owner) return nullptr;
    auto* Grass = NewObject<UOpenGrassComponent>(Owner);
    Grass->RegisterComponent();
    return Grass;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOpenGrassPlantTest, "OpenGrass.Runtime.Placement",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOpenGrassPlantTest::RunTest(const FString& Parameters)
{
    auto* Field = CreateField();
    if (!TestNotNull(TEXT("Field"), Field)) return false;
    ON_SCOPE_EXIT { Field->GetOwner()->Destroy(); };
    FOpenGrassPlot Plot;
    Plot.Cells = {17, 19};
    TArray<float> Heights;
    Heights.Init(47.f, 17*19);
    if (!TestTrue(TEXT("Height samples"), Field->PlantHeights(Plot, Heights))) return false;
    TestEqual(TEXT("Partial tiles"), Field->GetGrassCounts().Tiles, 9);
    TestEqual(TEXT("All cells planted"), Field->GetGrassCounts().Roots, 323);
    TestTrue(TEXT("Initial projection"), Field->UpdateView({0,0,100}, 70, 1280));
    Heights.Pop();
    TestFalse(TEXT("Mismatched samples"), Field->PlantHeights(Plot, Heights));
    TestFalse(TEXT("Invalid scale"), Field->PlantOnSurface(Plot, [](FIntPoint, FVector&, float& Scale)
    {
        Scale = -1;
        return true;
    }));
    TestEqual(TEXT("No partial overwrite"), Field->GetGrassCounts().Tufts, 323);
    TestTrue(TEXT("Selective scatter"), Field->PlantOnSurface(Plot, [](FIntPoint Cell, FVector&, float&)
    {
        return Cell.X == 2;
    }));
    TestEqual(TEXT("One column"), Field->GetGrassCounts().Roots, 19);
    TestFalse(TEXT("Bad lens"), Field->UpdateView({}, 0, 1920));
    TestTrue(TEXT("All cards"), Field->UpdateView({0,0,100}, 70, 1920, EGrassDetail::Impostors));
    TestEqual(TEXT("Forced cards"), Field->GetGrassCounts().Cards, 19);
    Field->ClearMeadow();
    TestEqual(TEXT("Released"), Field->GetGrassCounts().Roots, 0);
    TestNull(TEXT("No retained blade material"), Field->GetGrassMaterial(false));
    TestFalse(TEXT("Unplanted"), Field->UpdateView({}, 70, 1920));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOpenGrassDetailTest, "OpenGrass.Runtime.Transitions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOpenGrassDetailTest::RunTest(const FString& Parameters)
{
    auto* Field = CreateField();
    if (!TestNotNull(TEXT("Field"), Field)) return false;
    ON_SCOPE_EXIT { Field->GetOwner()->Destroy(); };
    FOpenGrassPlot Plot;
    Plot.Cells = {128, 47};
    Plot.Density = .82f;
    if (!TestTrue(TEXT("Planted"), Field->PlantFlat(Plot))) return false;
    auto* Blades = Field->GetGrassMaterial(false);
    auto* Cards = Field->GetGrassMaterial(true);
    TestNotNull(TEXT("Tuft material"), Blades);
    TestNotNull(TEXT("Card material"), Cards);
    const auto Total = Field->GetGrassCounts().Roots;
    TestTrue(TEXT("Density"), Total > 4500 && Total < 5400);
    int32 Changed = 0;
    for (int I = 0; I < 38; ++I)
    {
        const FVector Camera(-6700 + I*360, 0, 176);
        TestTrue(TEXT("Update"), Field->UpdateView(Camera, 84, 1024));
        const auto Counts = Field->GetGrassCounts();
        TestEqual(TEXT("Complete coverage"), Counts.Tufts + Counts.Cards, Total);
        Changed += Counts.Moved;
        Field->UpdateView(Camera, 84, 1024);
        TestEqual(TEXT("Stationary camera"), Field->GetGrassCounts().Moved, 0);
    }
    TestTrue(TEXT("Switched in both directions"), Changed > Total);
    TestTrue(TEXT("Blade material persistent"), Field->GetGrassMaterial(false) == Blades);
    TestTrue(TEXT("Card material persistent"), Field->GetGrassMaterial(true) == Cards);
    TestTrue(TEXT("Force geometry"), Field->UpdateView({}, 84, 1024, EGrassDetail::Blades));
    TestEqual(TEXT("All blades restored"), Field->GetGrassCounts().Tufts, Total);

    TInlineComponentArray<UInstancedStaticMeshComponent*> Batches(Field->GetOwner());
    TestEqual(TEXT("Exactly two batches"), Batches.Num(), 2);
    TSet<FIntPoint> Seen;
    for (auto* Batch : Batches)
    {
        TestFalse(TEXT("No collision"), Batch->IsCollisionEnabled());
        for (int32 I = 0; I < Batch->GetInstanceCount(); ++I)
        {
            FTransform Xform;
            if (!Batch->GetInstanceTransform(I, Xform, true)) return false;
            const FVector P = Xform.GetLocation() - Plot.Center;
            Seen.Add({FMath::FloorToInt32(P.X / Plot.SpacingCm + Plot.Cells.X*.5),
                      FMath::FloorToInt32(P.Y / Plot.SpacingCm + Plot.Cells.Y*.5)});
        }
    }
    TestEqual(TEXT("Each root appears exactly once"), Seen.Num(), Total);
    return true;
}
#endif
