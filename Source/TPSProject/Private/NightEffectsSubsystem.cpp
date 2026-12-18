#include "NightEffectsSubsystem.h"

#include "Animation/AnimSequence.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "TimerManager.h"

void UNightEffectsSubsystem::ShowSpark(const FVector& Start, const FVector& End, const FLinearColor& Color)
{
    // Each in-flight shot keeps its own material until the hide timer fires.
    FShotVisual* Shot = Shots.FindByPredicate([](const FShotVisual& Item)
    {
        return !Item.Flash.IsValid() || Item.Flash->IsHidden();
    });
    if (!Shot)
        Shot = &Shots.AddDefaulted_GetRef();

    if (!Shot->Flash.IsValid())
    {
        auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
        auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/TPS/Art/M_Service.M_Service"));
        if (!Cube || !Base) return;
        FActorSpawnParameters Params;
        Params.ObjectFlags |= RF_Transient;
        auto* Flash = GetWorld()->SpawnActor<AActor>(Params);
        if (!Flash) return;
        auto* Root = NewObject<USceneComponent>(Flash);
        Flash->SetRootComponent(Root);
        Root->RegisterComponent();
        auto* Material = UMaterialInstanceDynamic::Create(Base, Flash);
        auto MakePart = [&](const FTransform& Local)
        {
            auto* Part = NewObject<UStaticMeshComponent>(Flash);
            Part->SetStaticMesh(Cube);
            Part->SetCanEverAffectNavigation(false);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCastShadow(false);
            Part->SetMaterial(0, Material);
            Part->SetupAttachment(Root);
            Part->SetRelativeTransform(Local);
            Part->RegisterComponent();
            return Part;
        };

        Shot->Flash = Flash;
        Shot->Material = Material;
        Shot->Beam = MakePart(FTransform::Identity);
        // Rotate a fixed burst on reuse without consuming the weapon's random stream.
        FRandomStream Stream(731);
        for (int32 Index = 0; Index < 7; ++Index)
        {
            const FVector Dir = Stream.VRand();
            MakePart(FTransform(Dir.Rotation(), Dir*13., FVector(.15,.015,.015)));
        }
    }

    auto* Flash = Shot->Flash.Get();
    auto* Beam = Shot->Beam.Get();
    Shot->Material->SetVectorParameterValue(TEXT("Tint"), Color);
    Shot->Material->SetVectorParameterValue(TEXT("Light"), Color * 7.f);
    const float Angle = GetWorld()->GetTimeSeconds() * 233.f;
    Flash->SetActorLocationAndRotation(End, FRotator(Angle, Angle*.7f, Angle*.3f));
    const FVector Delta = Start-End;
    const double Length = Delta.Size();
    Beam->SetVisibility(Length > 1.);
    if (Length > 1.)
        Beam->SetWorldTransform(FTransform(Delta.Rotation(), End + Delta*.5, FVector(Length*.01,.01,.01)));
    Flash->SetActorHiddenInGame(false);

    FTimerHandle Timer;
    GetWorld()->GetTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(Flash, [Flash]()
    {
        Flash->SetActorHiddenInGame(true);
    }), .09f, false);
}

USoundWave* UNightEffectsSubsystem::GetSound(const TCHAR* Name)
{
    auto& Sound = Sounds.FindOrAdd(FName(Name));
    if (!Sound)
    {
        const FString Path = FString::Printf(TEXT("/Game/TPS/Audio/S_%s.S_%s"), Name, Name);
        Sound = LoadObject<USoundWave>(nullptr, *Path);
    }
    return Sound;
}

USoundAttenuation* UNightEffectsSubsystem::GetRange()
{
    if (!Range)
    {
        Range = NewObject<USoundAttenuation>(this);
        Range->Attenuation.FalloffDistance = 1800.f;
    }
    return Range;
}

UAnimSequence* UNightEffectsSubsystem::GetClip(const TCHAR* Clip)
{
    auto& Sequence = Clips.FindOrAdd(FName(Clip));
    if (!Sequence)
    {
        const FString Path = FString(TEXT("/Game/TPS/Crew/")) + Clip;
        Sequence = LoadObject<UAnimSequence>(nullptr, *Path);
    }
    return Sequence;
}
