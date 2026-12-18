#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "NightEffectsSubsystem.generated.h"

class UAnimSequence;
class UMaterialInstanceDynamic;
class USoundAttenuation;
class USoundWave;
class UStaticMeshComponent;

// The world owns the actors. Weak references allow map teardown and actor destruction.
struct FShotVisual
{
    TWeakObjectPtr<AActor> Flash;
    TWeakObjectPtr<UStaticMeshComponent> Beam;
    TWeakObjectPtr<UMaterialInstanceDynamic> Material;
};

/** Keeps reusable combat effects scoped to one game or PIE world. */
UCLASS()
class UNightEffectsSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    void ShowSpark(const FVector& Start, const FVector& End, const FLinearColor& Color);
    USoundWave* GetSound(const TCHAR* Name);
    USoundAttenuation* GetRange();
    UAnimSequence* GetClip(const TCHAR* Clip);

private:
    TArray<FShotVisual> Shots;

    UPROPERTY(Transient)
    TMap<FName, TObjectPtr<USoundWave>> Sounds;

    UPROPERTY(Transient)
    TMap<FName, TObjectPtr<UAnimSequence>> Clips;

    UPROPERTY(Transient)
    TObjectPtr<USoundAttenuation> Range;
};
