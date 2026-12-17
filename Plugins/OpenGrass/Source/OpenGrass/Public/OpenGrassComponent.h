#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GrassScatter.h"
#include "OpenGrassComponent.generated.h"

class UMaterialInstanceDynamic;

UENUM(BlueprintType)
enum class EGrassDetail : uint8
{
    Adaptive,
    Blades,
    Impostors
};

USTRUCT(BlueprintType)
struct OPENGRASS_API FOpenGrassPlot
{
    GENERATED_BODY()

    /** World-space centre. Scatter is aligned with XY. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Meadow")
    FVector Center = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Meadow")
    FIntPoint Cells = FIntPoint(64, 64);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Meadow", meta=(Units="cm", ClampMin="5"))
    float SpacingCm = 72;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Meadow")
    int32 Seed = 9861;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Meadow", meta=(ClampMin="0", ClampMax="1"))
    float Density = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Meadow", meta=(ClampMin=".1", ClampMax="4"))
    float Scale = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Meadow", meta=(ClampMin="1"))
    float EnterPixels = 32;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Meadow", meta=(ClampMin="1"))
    float LeavePixels = 40;

    OpenGrass::Plot Grid() const { return {Cells.X, Cells.Y, SpacingCm, uint32(Seed)}; }
    bool IsValid() const;
};

USTRUCT(BlueprintType)
struct OPENGRASS_API FOpenGrassCounts
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Meadow")
    int32 Roots = 0;

    UPROPERTY(BlueprintReadOnly, Category="Meadow")
    int32 Tiles = 0;

    UPROPERTY(BlueprintReadOnly, Category="Meadow")
    int32 Tufts = 0;

    UPROPERTY(BlueprintReadOnly, Category="Meadow")
    int32 Cards = 0;

    /** Number of clumps moved between representations on the last update. */
    UPROPERTY(BlueprintReadOnly, Category="Meadow")
    int32 Moved = 0;
};

/** Explicit single-view grass renderer. No component tick, tracing or navigation rebuilds. */
UCLASS(ClassGroup=(Rendering), meta=(BlueprintSpawnableComponent))
class OPENGRASS_API UOpenGrassComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UOpenGrassComponent();

    /** Plant once. Call Update View with the active camera to make the field visible. */
    UFUNCTION(BlueprintCallable, Category="OpenGrass")
    bool PlantFlat(const FOpenGrassPlot& Plot);

    /** Heights are row-major world Z values at the candidate cells. Supply one per cell. */
    UFUNCTION(BlueprintCallable, Category="OpenGrass")
    bool PlantHeights(const FOpenGrassPlot& Plot, const TArray<float>& Heights);

    /** Return false to skip a candidate. A surface can set world Z and multiply clump scale. */
    using FSample = TFunctionRef<bool(FIntPoint Cell, FVector& Position, float& Scale)>;
    bool PlantOnSurface(const FOpenGrassPlot& Plot, FSample Sample);

    /** Update after camera changes. Use the horizontal field of view and viewport width. */
    UFUNCTION(BlueprintCallable, Category="OpenGrass")
    bool UpdateView(FVector Eye, float HorizontalFov, int32 Width, EGrassDetail Detail = EGrassDetail::Adaptive);

    bool UpdateWithPolicy(FVector Eye, float HorizontalFov, int32 Width, EGrassDetail Detail,
                          OpenGrass::LODPolicy Policy);

    UFUNCTION(BlueprintCallable, Category="OpenGrass")
    void ClearMeadow();

    UFUNCTION(BlueprintPure, Category="OpenGrass")
    FOpenGrassCounts GetGrassCounts() const { return Counts; }

    /** Bind both materials after planting. They stay alive across all detail switches. */
    UFUNCTION(BlueprintPure, Category="OpenGrass")
    UMaterialInstanceDynamic* GetGrassMaterial(bool bImpostor) const;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="OpenGrass")
    TSoftObjectPtr<UStaticMesh> TuftMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="OpenGrass")
    TSoftObjectPtr<UStaticMesh> CardMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="OpenGrass")
    TSoftObjectPtr<UMaterialInterface> TuftMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="OpenGrass")
    TSoftObjectPtr<UMaterialInterface> CardMaterial;

    virtual void OnUnregister() override;

private:
    struct FTile
    {
        FVector Center;
        double Radius, Diameter;
        int32 First, Count;
        int32 Batch = INDEX_NONE;
    };

    UPROPERTY(Transient)
    TArray<TObjectPtr<UInstancedStaticMeshComponent>> Batches;

    TArray<FTile> Tiles;
    TArray<FTransform> Roots;
    TArray<FPrimitiveInstanceId> Ids;
    FOpenGrassCounts Counts;
    float EnterPixels = 0, LeavePixels = 0;
};
