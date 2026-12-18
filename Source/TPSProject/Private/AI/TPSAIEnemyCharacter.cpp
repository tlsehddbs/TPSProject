// Copyright Epic Games, Inc. All Rights Reserved.

#include "AI/TPSAIEnemyCharacter.h"

#include "AI/TPSAIEnemyController.h"
#include "AIController.h"
#include "Components/TPSHealthComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SkeletalMeshComponent.h"
#include "NightEffects.h"

ATPSAIEnemyCharacter::ATPSAIEnemyCharacter()
{
	AIControllerClass = ATPSAIEnemyController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
	GetCharacterMovement()->MaxWalkSpeed = ChaseSpeed;

	GetCapsuleComponent()->SetCapsuleSize(42.0f, 96.0f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	HealthComponent = CreateDefaultSubobject<UTPSHealthComponent>(TEXT("HealthComponent"));
	HealthComponent->MaxHealth = 50;
}

void ATPSAIEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	const int32 SensorSlot = GetMesh()->GetMaterialIndex(TEXT("Alert"));
	if (SensorSlot != INDEX_NONE)
		Sensor = GetMesh()->CreateDynamicMaterialInstance(SensorSlot);
	Night::Sound(this,TEXT("Servo"),.8f,true);
	HealthComponent->OnHealthChanged.AddDynamic(this,&ThisClass::HandleHit);
	HealthComponent->OnDeath.AddDynamic(this, &ThisClass::HandleDeath);
}

void ATPSAIEnemyCharacter::HandleHit(float Current, float Maximum)
{
	if (Current>0 && !IsAttacking())
		Night::Animate(this,TEXT("Warden/AS_Warden_Stagger"),.32f);
}

void ATPSAIEnemyCharacter::ConfigureWave(bool Ranged, int32 Wave)
{
	bRanged = Ranged;
	ChaseRadius = 6000;
	AttackRange = Ranged ? 1760.f : 155.f;
	if (bRanged)
	{
		GetCharacterMovement()->bOrientRotationToMovement = false;
		GetCharacterMovement()->bUseControllerDesiredRotation = true;
	}
	NextAttack = GetWorld()->GetTimeSeconds()+1.6f;
	GetCharacterMovement()->MaxWalkSpeed = Ranged ? 245.f : 295.f+Wave*22.f;
	if (Ranged && Sensor)
		Sensor->SetVectorParameterValue(TEXT("Light"),FLinearColor(5,.9f,.01f));
}

bool ATPSAIEnemyCharacter::IsAttacking() const
{
	return GetWorldTimerManager().IsTimerActive(StrikeTimer);
}

void ATPSAIEnemyCharacter::StartAttack(APawn* Target)
{
	if (IsAttacking() || GetWorld()->GetTimeSeconds()<NextAttack || HealthComponent->IsDead()) return;
	NextAttack = GetWorld()->GetTimeSeconds()+(bRanged ? 2.8f : 1.85f);
	LockedPosition = Target->GetActorLocation();
	SetActorRotation(FRotator(0,(Target->GetActorLocation()-GetActorLocation()).Rotation().Yaw,0));
	if (Sensor) Sensor->SetVectorParameterValue(TEXT("Light"),Night::Orange*22.f);
	Night::Sound(this,TEXT("Alarm"),.95f,true);
	Night::Animate(this,bRanged ? TEXT("Warden/AS_Warden_Volley") : TEXT("Warden/AS_Warden_Smash"),1.15f);
	const TWeakObjectPtr<APawn> Victim(Target);
	GetWorldTimerManager().SetTimer(StrikeTimer,FTimerDelegate::CreateWeakLambda(this,[this,Victim]()
	{
		if (Sensor) Sensor->SetVectorParameterValue(TEXT("Light"),FLinearColor(5,bRanged ? .9f : .1f,.01f));
		if (!Victim.IsValid() || !GetController()) return;
		if (bRanged)
		{
			const FVector Start = GetActorLocation()+FVector(0,0,36);
			FHitResult Hit;
			const bool Blocked = GetWorld()->LineTraceSingleByChannel(Hit,Start,LockedPosition,
				ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(Sentry),false,this));
			Night::Spark(GetWorld(),Start,Blocked ? Hit.ImpactPoint : LockedPosition,Night::Orange);
			Night::Sound(this,TEXT("Pulse"),.65f,true);
			if (auto* AI = Cast<ATPSAIEnemyController>(GetController()))
				AI->MoveAfterVolley();
			if ((!Blocked || Hit.GetActor()==Victim.Get()) &&
				FVector::Dist(Victim->GetActorLocation(),LockedPosition)<75)
				UGameplayStatics::ApplyDamage(Victim.Get(),12.f,GetController(),this,nullptr);
			return;
		}
		if (!GetController()->LineOfSightTo(Victim.Get())) return;
		const FVector Offset = Victim->GetActorLocation()-GetActorLocation();
		if (Offset.Size()<=AttackRange+12 && FVector::DotProduct(Offset.GetSafeNormal(),GetActorForwardVector())>.3)
			UGameplayStatics::ApplyDamage(Victim.Get(),20.f,GetController(),this,nullptr);
	}),bRanged ? .9f : .7f,false);
}

void ATPSAIEnemyCharacter::HandleDeath()
{
	GetWorldTimerManager().ClearTimer(StrikeTimer);
	Night::Sound(this,TEXT("Shutdown"),1,true);
	Night::Spark(GetWorld(),GetActorLocation(),GetActorLocation(),Night::Orange);
	SetActorHiddenInGame(true);
	SetLifeSpan(.3f);
	if (AAIController* EnemyController = Cast<AAIController>(GetController()))
	{
		EnemyController->UnPossess();
	}

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
