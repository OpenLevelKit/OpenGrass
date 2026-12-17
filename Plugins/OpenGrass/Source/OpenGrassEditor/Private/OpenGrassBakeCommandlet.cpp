#include "OpenGrassBakeCommandlet.h"

#include "AssetCompilingManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "MeadowShape.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "StaticMeshAttributes.h"
#include "UObject/SavePackage.h"

namespace
{
template <class Asset>
Asset* CreateMeadowAsset(const TCHAR* Label)
{
    const FString Name = FString(TEXT("/OpenGrass/Meadow/")) + Label;
    UPackage* Package = CreatePackage(*Name);
    Package->FullyLoad();
    return NewObject<Asset>(Package, Label, RF_Public | RF_Standalone);
}

bool SaveMeadowAsset(UObject* Asset)
{
    FAssetCompilingManager::Get().FinishAllCompilation();
    UPackage* Package = Asset->GetOutermost();
    const auto Path = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    return UPackage::SavePackage(Package, Asset, *Path, Args);
}

bool WriteClump(bool bCard)
{
    auto* Mesh = CreateMeadowAsset<UStaticMesh>(bCard ? TEXT("SM_MeadowCard") : TEXT("SM_MeadowTuft"));
    Mesh->InitResources();
    Mesh->SetLightingGuid();
    Mesh->GetNaniteSettings().bEnabled = false;
    const FName Slot(TEXT("Grass"));
    Mesh->GetStaticMaterials().Add(FStaticMaterial(nullptr, Slot, Slot));
    auto& Settings = Mesh->AddSourceModel().BuildSettings;
    Settings.bGenerateLightmapUVs = false;
    Settings.bRecomputeNormals = false;
    Settings.bRecomputeTangents = false;
    Settings.bUseFullPrecisionUVs = true;
    Mesh->SetLightMapCoordinateIndex(0);
    FMeshDescription Geo;
    FStaticMeshAttributes Attr(Geo);
    Attr.Register();
    const auto Group = Geo.CreatePolygonGroup();
    Attr.GetPolygonGroupMaterialSlotNames()[Group] = Slot;
    auto Coords = Attr.GetVertexInstanceUVs();
    Coords.SetNumChannels(1);
    auto Emit = [&](const OpenGrass::Face& Face)
    {
        TArray<FVertexInstanceID, TInlineAllocator<3>> Corners;
        for (const auto& V : Face)
        {
            const auto Vertex = Geo.CreateVertex();
            Attr.GetVertexPositions()[Vertex] = FVector3f(float(V.P.X), float(V.P.Y), float(V.P.Z));
            const auto Instance = Geo.CreateVertexInstance(Vertex);
            Attr.GetVertexInstanceNormals()[Instance] = FVector3f(0,0,1);
            Attr.GetVertexInstanceTangents()[Instance] = FVector3f(1,0,0);
            Attr.GetVertexInstanceBinormalSigns()[Instance] = 1.f;
            Attr.GetVertexInstanceColors()[Instance] = FVector4f(float(V.Color.X),float(V.Color.Y),float(V.Color.Z),1.f);
            Coords.Set(Instance, 0, FVector2f(float(V.U), float(V.V)));
            Corners.Add(Instance);
        }
        Geo.CreateTriangle(Group, Corners);
    };
    if (bCard) OpenGrass::Card(Emit);
    else OpenGrass::Tuft(Emit);
    Mesh->CreateMeshDescription(0, MoveTemp(Geo));
    Mesh->CommitMeshDescription(0);
    // Include camera-facing rotation and a small wind displacement in culling bounds.
    const FVector Extra(bCard ? OpenGrass::HalfSpan + 6 : 6, 6, 6);
    Mesh->SetNegativeBoundsExtension(Extra);
    Mesh->SetPositiveBoundsExtension(Extra);
    Mesh->Build(false);
    return SaveMeadowAsset(Mesh);
}
}

UOpenGrassBakeCommandlet::UOpenGrassBakeCommandlet()
{
    IsClient = false;
    IsServer = false;
    IsEditor = true;
    LogToConsole = true;
}

int32 UOpenGrassBakeCommandlet::Main(const FString& Params)
{
    constexpr int32 Size = OpenGrass::AtlasSize;
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes, *(FPaths::ProjectDir() / TEXT("build/Meadow.bgra"))) ||
        Bytes.Num() != Size * Size * 4)
    {
        UE_LOG(LogTemp, Error, TEXT("Generate the reviewed meadow atlas first."));
        return 1;
    }
    auto* Atlas = CreateMeadowAsset<UTexture2D>(TEXT("T_Meadow"));
    Atlas->Source.Init(Size, Size, 1, 1, TSF_BGRA8, Bytes.GetData());
    Atlas->CompressionSettings = TC_EditorIcon;
    Atlas->SRGB = false;
    Atlas->NeverStream = true;
    Atlas->MipGenSettings = TMGS_SimpleAverage;
    Atlas->PostEditChange();
    if (!SaveMeadowAsset(Atlas) || !WriteClump(false) || !WriteClump(true))
        return 1;
    UE_LOG(LogTemp, Display, TEXT("Saved two meadow meshes and %d upper hemisphere views."), OpenGrass::Side * OpenGrass::Side);
    return 0;
}
