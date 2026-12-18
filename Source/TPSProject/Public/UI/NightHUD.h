#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "NightHUD.generated.h"

UCLASS()
class TPSPROJECT_API ANightHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
