#pragma once

#include "Commandlets/Commandlet.h"
#include "OpenGrassBakeCommandlet.generated.h"

/** Regenerate the built-in clump assets in a disposable authoring checkout. */
UCLASS()
class UOpenGrassBakeCommandlet : public UCommandlet
{
    GENERATED_BODY()

public:
    UOpenGrassBakeCommandlet();
    virtual int32 Main(const FString& Params) override;
};
