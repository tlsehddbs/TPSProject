#pragma once

#include "CoreMinimal.h"

class UMeshComponent;
class UStaticMeshComponent;
class ACharacter;

namespace Night
{
    inline const FLinearColor Cyan(.02f, .9f, .79f);
    inline const FLinearColor Orange(1.f, .19f, .035f);
    inline const FLinearColor Steel(.055f, .09f, .14f);
    void Paint(UMeshComponent* Mesh, FLinearColor Color, float Glow = 0.f);
    UStaticMeshComponent* Block(USceneComponent* Parent, FVector Position, FVector Size,
        FLinearColor Color, float Glow = 0.f, FName Socket = NAME_None);
    void Spark(UWorld* World, FVector Start, FVector End, FLinearColor Color);
    void Sound(AActor* Actor, const TCHAR* Name, float Gain = 1.f, bool Spatial = false);
    void Animate(ACharacter* Character, const TCHAR* Clip, float Duration = 0.f);
}
