#include "GrassLabMode.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace
{
constexpr float Lens = 69;
constexpr double PanelHeight = 94;
constexpr double ButtonLeft = 939, ButtonStep = 210, ButtonWidth = 192;
const TCHAR* Modes[] = {TEXT("1    Adaptive"),TEXT("2    Blades"),TEXT("3    Cards")};

double Hill(double X, double Y)
{
    return 126 * FMath::Sin(.00085*X + .00031*Y) + 109 * FMath::Cos(.0009*Y - .0003*X)
        + 47 * FMath::Sin(.0014*Y + .00065*X) + .028*X;
}

FVector Pasture(double X, double Y, double Above = 0)
{
    return {X, Y, Hill(X,Y)+Above};
}

void BuildSoil(AActor* Owner)
{
    constexpr int32 Side = 200;
    TArray<FVector> Verts, Normals;
    TArray<FColor> Colors;
    TArray<int32> Indices;
    for (int32 J = 0; J < Side; ++J)
    for (int32 I = 0; I < Side; ++I)
    {
        const double X = (I-Side*.5)*104, Y = (J-Side*.5)*104;
        const int32 K = Verts.Add(Pasture(X,Y));
        Normals.Add(FVector(Hill(X-10,Y)-Hill(X+10,Y),Hill(X,Y-10)-Hill(X,Y+10),20).GetSafeNormal());
        const float Dry = .5f + FMath::PerlinNoise2D(FVector2D(X,Y)*.0027)*.48f;
        Colors.Add(FMath::Lerp(FLinearColor(.037f,.089f,.017f),FLinearColor(.115f,.105f,.028f),Dry).ToFColor(false));
        if (I && J) Indices.Append({K-Side-1,K-1,K, K,K-Side,K-Side-1});
    }
    auto* Ground = NewObject<UProceduralMeshComponent>(Owner);
    Ground->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Ground->SetCanEverAffectNavigation(false);
    Ground->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/GrassLab/M_Sward.M_Sward")));
    Ground->CreateMeshSection(0, Verts, Indices, Normals, {}, Colors, {}, false);
    Ground->RegisterComponent();
}
}

AGrassLabMode::AGrassLabMode()
{
    DefaultPawnClass = nullptr;
    HUDClass = AGrassLabHUD::StaticClass();
    PrimaryActorTick.bCanEverTick = true;
}

void AGrassLabMode::Setup(APlayerController* Player)
{
    auto* World = GetWorld();
    auto* Sun = CastChecked<UDirectionalLightComponent>(World->SpawnActor<ADirectionalLight>()->GetLightComponent());
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetAtmosphereSunLight(true);
    Sun->SetWorldRotation(FRotator(-29, 57, 0));
    Sun->SetLightColor(FLinearColor(1.f, .84f, .67f));
    Sun->SetIntensity(6.1f);
    World->SpawnActor<ASkyAtmosphere>()->GetComponent()->SetSkyLuminanceFactor(FLinearColor(1.6f,1.95f,2.4f));
    auto* Sky = World->SpawnActor<ASkyLight>()->GetLightComponent();
    Sky->SetMobility(EComponentMobility::Movable);
    Sky->SetIntensity(1.4f);
    Sky->RecaptureSky();
    auto* Mist = World->SpawnActor<AExponentialHeightFog>()->GetComponent();
    Mist->SetFogDensity(.020f);
    Mist->SetFogInscatteringColor(FLinearColor(.48f,.59f,.69f));

    Camera = World->SpawnActor<ACameraActor>();
    Camera->GetCameraComponent()->SetFieldOfView(Lens);
    Camera->GetCameraComponent()->bConstrainAspectRatio = false;
    Player->bAutoManageActiveCameraTarget = false;
    Player->SetViewTarget(Camera);
    Player->bShowMouseCursor = true;
    Player->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
        .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));

    auto* Ground = World->SpawnActor<AActor>();
    BuildSoil(Ground);
    Grass = NewObject<UOpenGrassComponent>(Ground);
    Grass->RegisterComponent();
    FOpenGrassPlot Plot;
    Plot.Cells = {208,192};
    Plot.SpacingCm = 59;
    Plot.Scale = 1.07f;
    if (!Grass->PlantOnSurface(Plot, [](FIntPoint, FVector& P, float& Scale)
    {
        P.Z = Hill(P.X,P.Y) - 1;
        const float Patch = FMath::PerlinNoise2D(FVector2D(P)*.003);
        Scale *= .98f + .46f*Patch;
        return true;
    }))
        UE_LOG(LogTemp, Fatal, TEXT("GrassLab meadow setup failed"));
#if WITH_EDITOR
    FString Run;
    FGuid Guid;
    if (!GIsEditor && FParse::Value(FCommandLine::Get(), TEXT("GrassCapture="), Run) &&
        FGuid::ParseExact(Run, EGuidFormats::Digits, Guid))
    {
        Output = FPaths::ProjectSavedDir() / TEXT("Screenshots/GrassLab") / Run;
        IFileManager::Get().MakeDirectory(*Output, true);
        bWind = false;
        Player->bShowMouseCursor = false;
    }
#endif
}

void AGrassLabMode::Controls(APlayerController* Player, float Seconds)
{
    const auto Press = [&](FKey Key){return Player->WasInputKeyJustPressed(Key);};
    if (bOverlay && Press(EKeys::LeftMouseButton))
    {
        int32 Width, Height;
        float X, Y;
        Player->GetViewportSize(Width, Height);
        const double S = Width / 1600.;
        if (Player->GetMousePosition(X,Y) && Y >= Height - 75*S && Y <= Height - 19*S)
        {
            for (int32 I = 0; I < UE_ARRAY_COUNT(Modes); ++I)
            {
                const double Offset = X/S - (ButtonLeft + ButtonStep*I);
                if (Offset >= 0 && Offset < ButtonWidth) Detail = EGrassDetail(I);
            }
        }
    }
    if (Press(EKeys::One)) Detail = EGrassDetail::Adaptive;
    if (Press(EKeys::Two)) Detail = EGrassDetail::Blades;
    if (Press(EKeys::Three)) Detail = EGrassDetail::Impostors;
    if (Press(EKeys::I)) bTint = !bTint;
    if (Press(EKeys::W)) bWind = !bWind;
    if (Press(EKeys::H)) bOverlay = !bOverlay;
    if (Press(EKeys::SpaceBar)) bGlide = !bGlide;
    if (bGlide) Clock += Seconds * .36;
}

void AGrassLabMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* Player = GetWorld()->GetFirstPlayerController();
    if (!Player || !Player->IsLocalPlayerController()) return;
    int32 Width, Height;
    Player->GetViewportSize(Width,Height);
    if (Width < 1 || Height < 1) return;
    if (!Grass) Setup(Player);
    ++Frame;
    const bool Wind = bWind, Tint = bTint;
    if (Output.IsEmpty()) Controls(Player, DeltaSeconds);
    else Capture();
    if (Wind != bWind || Frame == 1)
        for (bool Far : {false,true}) Grass->GetGrassMaterial(Far)->SetScalarParameterValue(TEXT("Wind"), bWind ? 1 : 0);
    if (Tint != bTint) Grass->GetGrassMaterial(true)->SetScalarParameterValue(TEXT("Highlight"), bTint ? 1 : 0);

    const double T = .5 - .5*FMath::Cos(Clock);
    const auto Eye = Pasture(-5050 + 5400*T, -1170 + 1550*FMath::Sin(Clock), 232 + 280*T);
    if (Width == LastWidth && LastDetail == Detail && Eye.Equals(LastEye, .01)) return;
    Camera->SetActorLocationAndRotation(Eye, (Pasture(2780,330,65) - Eye).Rotation() + FRotator(-7.5,0,0));
    if (!Grass->UpdateView(Eye, Lens, Width, Detail))
        UE_LOG(LogTemp, Fatal, TEXT("GrassLab camera update failed"));
    LastEye = Eye;
    LastWidth = Width;
    LastDetail = Detail;
}

void AGrassLabMode::Capture()
{
#if WITH_EDITOR
    const auto Shot = [&](const TCHAR* Name)
    {
        const auto Stats = Grass->GetGrassCounts();
        UE_LOG(LogTemp, Display, TEXT("GrassLab %s %d tufts %d cards"), Name, Stats.Tufts, Stats.Cards);
        FScreenshotRequest::RequestScreenshot(Output / Name + TEXT(".png"), false, false);
    };
    switch (Frame)
    {
        case 75: Shot(TEXT("Controls")); break;
        case 76: bOverlay = false; break;
        case 86: Shot(TEXT("Adaptive")); break;
        case 87: bTint = true; break;
        case 101: Shot(TEXT("Tint")); break;
        case 102: bTint = false; Detail = EGrassDetail::Blades; break;
        case 127: Shot(TEXT("Blades")); break;
        case 128: Detail = EGrassDetail::Impostors; break;
        case 152: Shot(TEXT("Cards")); break;
        case 153: Detail = EGrassDetail::Adaptive; Clock = UE_PI; break;
        case 178: Shot(TEXT("Hills")); break;
        case 186: FPlatformMisc::RequestExit(false); break;
        default: break;
    }
#endif
}

void AGrassLabHUD::DrawHUD()
{
    Super::DrawHUD();
    if (Canvas)
        if (auto* Mode = GetWorld()->GetAuthGameMode<AGrassLabMode>()) Mode->Draw(*Canvas);
}

void AGrassLabMode::Draw(UCanvas& Canvas) const
{
    if (!Grass || !bOverlay || Canvas.SizeX < 1) return;
    const double S = Canvas.SizeX / 1600.;
    const double Top = Canvas.SizeY - PanelHeight*S;
    const FLinearColor Mint(FColor(146,237,179));
    FCanvasTileItem Back(FVector2D(0,Top),FVector2D(Canvas.SizeX,PanelHeight*S), FLinearColor(FColor(15,29,32)));
    Canvas.DrawItem(Back);
    const auto Label = [&](FString Text, int32 X, int32 Y, int32 Size, FLinearColor Color)
    {
        const FSlateFontInfo Font(UEngine::GetMediumFont(), S * Size * .75, TEXT("Bold"));
        FCanvasTextItem Item(FVector2D(X*S, Top+Y*S), FText::FromString(Text), Font, Color);
        Item.bCentreY = true;
        Canvas.DrawItem(Item);
    };
    const auto Stats = Grass->GetGrassCounts();
    Label(TEXT("GrassLab"), 32, 45, 31, Mint);
    Label(FString::Printf(TEXT("%d clumps of blades     /     %d impostors"), Stats.Tufts, Stats.Cards),
          225, 32, 21, FLinearColor::White);
    Label(TEXT("Space   Glide      I   Tint cards      W   Wind      H   Hide"), 225, 63, 17, Mint);
    for (int32 I=0; I<UE_ARRAY_COUNT(Modes); ++I)
    {
        const bool Active = I == int32(Detail);
        FCanvasTileItem Tile(FVector2D((ButtonLeft+I*ButtonStep)*S, Top+19*S),FVector2D(ButtonWidth*S,56*S),
                             Active ? Mint : FLinearColor(FColor(33,54,55)));
        Canvas.DrawItem(Tile);
        Label(Modes[I], int32(ButtonLeft+26+I*ButtonStep), 47, 21, Active ? FLinearColor::Black : FLinearColor::White);
    }
}
