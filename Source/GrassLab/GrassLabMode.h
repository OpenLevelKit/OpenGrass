#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "OpenGrassComponent.h"
#include "GrassLabMode.generated.h"

class ACameraActor;

UCLASS()
class AGrassLabMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AGrassLabMode();
    virtual void Tick(float DeltaSeconds) override;
    void Draw(UCanvas& Canvas) const;

private:
    UPROPERTY(Transient)
    TObjectPtr<UOpenGrassComponent> Grass;

    UPROPERTY(Transient)
    TObjectPtr<ACameraActor> Camera;

    EGrassDetail Detail = EGrassDetail::Adaptive;
    bool bTint = false, bWind = true, bGlide = false, bOverlay = true;
    double Clock = 0;
    int32 LastWidth = 0;
    FVector LastEye = FVector::ZeroVector;
    EGrassDetail LastDetail = EGrassDetail::Adaptive;
    int32 Frame = 0;
    FString Output;

    void Setup(APlayerController* Player);
    void Controls(APlayerController* Player, float Seconds);
    void Capture();
};

UCLASS()
class AGrassLabHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;
};
