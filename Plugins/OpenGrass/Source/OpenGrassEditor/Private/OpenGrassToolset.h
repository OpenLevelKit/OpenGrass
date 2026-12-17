#pragma once

#include "EditorSubsystem.h"
#include "OpenGrassComponent.h"
#include "ToolsetCore/ToolsetProvider.h"
#include "OpenGrassToolset.generated.h"

USTRUCT(BlueprintType)
struct FMeadowReport
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="OpenGrass") FString Error;
    UPROPERTY(BlueprintReadOnly, Category="OpenGrass") FString Id;
    UPROPERTY(BlueprintReadOnly, Category="OpenGrass") bool bPlaying = false;
    UPROPERTY(BlueprintReadOnly, Category="OpenGrass") bool bPreview = false;
    UPROPERTY(BlueprintReadOnly, Category="OpenGrass") FOpenGrassCounts Counts;
    UPROPERTY(BlueprintReadOnly, Category="OpenGrass") int32 Triangles = 0;
};

/** Inspect planted grass and rehearse a transient flat patch in the active editor. */
UCLASS()
class UOpenGrassToolset : public UEditorSubsystem, public IToolsetProvider
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /** List grass counts in the active play or editor world. Triangle counts assume the built-in meshes. */
    UFUNCTION(BlueprintCallable, meta=(AICallable, AIAccessMode="Read"), Category="OpenGrass")
    static TArray<FMeadowReport> ListMeadows();

    /** Count accepted flat roots and the full blade triangle budget without spawning actors. */
    UFUNCTION(BlueprintCallable, meta=(AICallable, AIAccessMode="Read"), Category="OpenGrass")
    static FMeadowReport PlanMeadow(const FOpenGrassPlot& Plot);

    /** Replace the tool's transient preview outside Play. Use world cm, horizontal degrees and pixels. */
    UFUNCTION(BlueprintCallable, meta=(AICallable, AIAccessMode="Write"), Category="OpenGrass")
    static FMeadowReport PreviewMeadow(const FOpenGrassPlot& Plot, FVector Eye, float HorizontalFov = 80,
                                      int32 Width = 1920, EGrassDetail Detail = EGrassDetail::Adaptive);

    /** Discard only the current tool preview matching the returned ID, outside Play. */
    UFUNCTION(BlueprintCallable, meta=(AICallable, AIAccessMode="Write"), Category="OpenGrass")
    static bool DiscardMeadow(const FString& Id);

private:
    TWeakObjectPtr<UOpenGrassComponent> Scratch;
    void ReleasePreview();
};
