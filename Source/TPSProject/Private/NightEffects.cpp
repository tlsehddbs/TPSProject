#include "NightEffects.h"
#include "NightEffectsSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Engine/StaticMesh.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundAttenuation.h"

void Night::Paint(UMeshComponent* Mesh, FLinearColor Color, float Glow)
{
    auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/TPS/Art/M_Service.M_Service"));
    if (!Base) return;
    auto* Material = UMaterialInstanceDynamic::Create(Base, Mesh);
    Material->SetVectorParameterValue(TEXT("Tint"), Color);
    Material->SetVectorParameterValue(TEXT("Light"), Color * Glow);
    for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
        Mesh->SetMaterial(Slot, Material);
}

UStaticMeshComponent* Night::Block(USceneComponent* Parent, FVector Position, FVector Size,
    FLinearColor Color, float Glow, FName Socket)
{
    auto* Part = NewObject<UStaticMeshComponent>(Parent->GetOwner());
    Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCanEverAffectNavigation(false);
    Part->SetupAttachment(Parent, Socket);
    Part->SetRelativeLocation(Position);
    Part->SetAbsolute(false, false, true);
    Part->SetWorldScale3D(Size / 100.);
    Paint(Part, Color, Glow);
    Part->RegisterComponent();
    return Part;
}

void Night::Spark(UWorld* World, FVector Start, FVector End, FLinearColor Color)
{
    if (auto* Effects = World->GetSubsystem<UNightEffectsSubsystem>())
        Effects->ShowSpark(Start, End, Color);
}

void Night::Sound(AActor* Actor, const TCHAR* Name, float Gain, bool Spatial)
{
    auto* Effects = Actor->GetWorld()->GetSubsystem<UNightEffectsSubsystem>();
    if (!Effects) return;
    auto* Asset = Effects->GetSound(Name);
    if (!Asset) return;
    if (!Spatial)
    {
        UGameplayStatics::PlaySound2D(Actor, Asset, Gain);
        return;
    }
    UGameplayStatics::PlaySoundAtLocation(Actor, Asset, Actor->GetActorLocation(),
        FRotator::ZeroRotator, Gain, 1.f, 0.f, Effects->GetRange());
}

void Night::Animate(ACharacter* Character, const TCHAR* Clip, float Duration)
{
    auto* Instance = Character->GetMesh()->GetAnimInstance();
    auto* Effects = Character->GetWorld()->GetSubsystem<UNightEffectsSubsystem>();
    if (!Instance || !Effects) return;
    if (auto* Sequence = Effects->GetClip(Clip))
    {
        float Rate = Duration > 0 ? Sequence->GetPlayLength() / Duration : 1.f;
        Instance->PlaySlotAnimationAsDynamicMontage(Sequence, TEXT("DefaultSlot"), .055f, .12f, Rate);
    }
}
