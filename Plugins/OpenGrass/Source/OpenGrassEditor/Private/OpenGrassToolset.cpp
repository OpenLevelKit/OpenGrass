#include "OpenGrassToolset.h"

#include "Editor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "MeadowShape.h"
#include "ToolsetRegistry/UToolsetRegistry.h"

namespace
{
FMeadowReport Problem(const TCHAR* Message)
{
    FMeadowReport Report;
    Report.Error = Message;
    return Report;
}

FMeadowReport DescribeGrass(const UOpenGrassComponent* Field, bool bScratch)
{
    FMeadowReport Report;
    Report.Id = Field->GetOwner()->GetName() + TEXT(".") + Field->GetName();
    Report.bPlaying = GEditor && GEditor->PlayWorld;
    Report.bPreview = bScratch;
    Report.Counts = Field->GetGrassCounts();
    Report.Triangles = Report.Counts.Tufts * OpenGrass::Triangles + Report.Counts.Cards * 2;
    return Report;
}
}

void UOpenGrassToolset::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    UToolsetRegistry::RegisterToolsetClass(StaticClass());
}

void UOpenGrassToolset::Deinitialize()
{
    ReleasePreview();
    UToolsetRegistry::UnregisterToolsetClass(StaticClass());
    Super::Deinitialize();
}

void UOpenGrassToolset::ReleasePreview()
{
    if (Scratch.IsValid() && IsValid(Scratch->GetOwner())) Scratch->GetOwner()->Destroy();
    Scratch.Reset();
}

TArray<FMeadowReport> UOpenGrassToolset::ListMeadows()
{
    TArray<FMeadowReport> Reports;
    if (!GEditor) return Reports;
    auto* Tool = GEditor->GetEditorSubsystem<UOpenGrassToolset>();
    auto* World = GEditor->PlayWorld ? GEditor->PlayWorld.Get() : GEditor->GetEditorWorldContext().World();
    if (World)
    {
        for (TActorIterator<AActor> It(World); It; ++It)
        {
            TInlineComponentArray<UOpenGrassComponent*> Fields(*It);
            for (const auto* Field : Fields)
                if (Field->IsRegistered()) Reports.Add(DescribeGrass(Field, Tool && Tool->Scratch.Get() == Field));
        }
    }
    return Reports;
}

FMeadowReport UOpenGrassToolset::PlanMeadow(const FOpenGrassPlot& Plot)
{
    FMeadowReport Report;
    const auto Grid = Plot.Grid();
    if (!Plot.IsValid()) return Problem(TEXT("Check grid size, density, spacing, scale and switching thresholds."));
    const bool bValid = OpenGrass::VisitTiles(Grid, [&](int X, int Y, int EndX, int EndY)
    {
        const auto Before = Report.Counts.Roots;
        for (int J = Y; J < EndY; ++J)
        for (int I = X; I < EndX; ++I)
            if (OpenGrass::Candidate(Grid,I,J).Chance < Plot.Density) ++Report.Counts.Roots;
        if (Report.Counts.Roots > Before) ++Report.Counts.Tiles;
    });
    if (!bValid) return Problem(TEXT("Invalid scatter grid."));
    Report.Counts.Tufts = Report.Counts.Roots;
    Report.Triangles = Report.Counts.Roots * OpenGrass::Triangles;
    return Report;
}

FMeadowReport UOpenGrassToolset::PreviewMeadow(const FOpenGrassPlot& Plot, FVector Eye, float HorizontalFov,
                                               int32 Width, EGrassDetail Detail)
{
    if (!GEditor || GEditor->PlayWorld) return Problem(TEXT("Preview in the editor outside Play."));
    auto* Tool = GEditor->GetEditorSubsystem<UOpenGrassToolset>();
    auto* World = GEditor->GetEditorWorldContext().World();
    OpenGrass::Projection Lens;
    if (!Tool || !World || !Plot.IsValid() || Eye.ContainsNaN() || !Lens.Set(Width, HorizontalFov))
        return Problem(TEXT("Check the editor world, plot and camera."));
    FActorSpawnParameters Params;
    Params.ObjectFlags = RF_Transient | RF_DuplicateTransient;
    Params.bTemporaryEditorActor = true;
    auto* Owner = World->SpawnActor<AActor>(Params);
    if (!Owner) return Problem(TEXT("No preview actor."));
    auto* Field = NewObject<UOpenGrassComponent>(Owner, NAME_None, RF_Transient);
    Field->RegisterComponent();
    if (!Field->PlantFlat(Plot) || !Field->UpdateView(Eye, HorizontalFov, Width, Detail))
    {
        Owner->Destroy();
        return Problem(TEXT("Review plot, camera and meadow assets."));
    }
    Tool->ReleasePreview();
    Tool->Scratch = Field;
    return DescribeGrass(Field, true);
}

bool UOpenGrassToolset::DiscardMeadow(const FString& Id)
{
    if (!GEditor || GEditor->PlayWorld) return false;
    auto* Tool = GEditor->GetEditorSubsystem<UOpenGrassToolset>();
    if (!Tool || !Tool->Scratch.IsValid() || DescribeGrass(Tool->Scratch.Get(),true).Id != Id) return false;
    Tool->ReleasePreview();
    return true;
}
