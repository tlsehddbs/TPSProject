// Copyright Epic Games, Inc. All Rights Reserved.

#include "Components/TPSCombatComponent.h"

#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "TimerManager.h"
#include "NightEffects.h"
#include "AI/TPSAIEnemyCharacter.h"
#include "Components/TPSHealthComponent.h"
#include "Player/TPSPlayerCharacter.h"

UTPSCombatComponent::UTPSCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	DamageTypeClass = UDamageType::StaticClass();
}

void UTPSCombatComponent::BeginPlay()
{
	Super::BeginPlay();
	auto* Character = Cast<ACharacter>(GetOwner());
	if (!Character) return;
	Emitter = Night::Block(Character->GetMesh(), FVector(9,0,-11), FVector(62,8,10), FLinearColor(.018,.019,.018), 0, TEXT("hand_r"));
	Emitter->SetRelativeRotation(FRotator(-90,0,0));
	Night::Block(Emitter,FVector(15,0,0),FVector(18,9,12),FLinearColor(.11,.105,.08));
	Night::Block(Emitter,FVector(0,0,70),FVector(11,6,6),FLinearColor(.022,.022,.022));
	for (int I=0; I<3; ++I)
		Cells.Add(Night::Block(Emitter,FVector(-25+I*5,0,57),FVector(2,4,1),Night::Orange,.65f));
}

void UTPSCombatComponent::UpdateCells()
{
	for (int I=0; I<Cells.Num(); ++I) Cells[I]->SetVisibility(I*Capacity < Energy*Cells.Num());
}

bool UTPSCombatComponent::IsCharging() const
{
	return GetWorld()->GetTimerManager().IsTimerActive(ChargeTimer);
}

float UTPSCombatComponent::RechargeProgress() const
{
	return IsCharging() ? GetWorld()->GetTimerManager().GetTimerElapsed(ChargeTimer)/1.2f : 0.f;
}

void UTPSCombatComponent::Recharge()
{
	if (Energy==Capacity || IsCharging()) return;
	StopFire();
	Night::Sound(GetOwner(),TEXT("Recharge"));
	if (auto* Character=Cast<ACharacter>(GetOwner()))
		Night::Animate(Character,TEXT("Courier/AS_Courier_Service"),1.2f);
	GetWorld()->GetTimerManager().SetTimer(ChargeTimer,this,&ThisClass::CompleteCharge,1.2f,false);
}

void UTPSCombatComponent::CompleteCharge()
{
	Energy = Capacity;
	UpdateCells();
	Night::Sound(GetOwner(),TEXT("Cell"));
}

void UTPSCombatComponent::StartFire()
{
	if (IsCharging()) return;
	Fire();
	if (Energy>0)
		GetWorld()->GetTimerManager().SetTimer(BurstTimer,this,&ThisClass::Fire,.135f,true);
}

void UTPSCombatComponent::StopFire()
{
	GetWorld()->GetTimerManager().ClearTimer(BurstTimer);
}

float UTPSCombatComponent::GetSpread() const
{
	return FMath::Max(0.f,Bloom-(GetWorld()->GetTimeSeconds()-LastShotTime)*2.6f);
}

void UTPSCombatComponent::Fire()
{
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	AController* Controller = OwnerPawn ? OwnerPawn->GetController() : nullptr;
	UWorld* World = GetWorld();
	if (!OwnerPawn || !Controller || !World || IsCharging() || World->GetTimeSeconds()-LastShotTime<.09f)
	{
		return;
	}

	if (Energy<=0)
	{
		Night::Sound(OwnerPawn,TEXT("Empty"));
		return;
	}
	--Energy;
	++Shots;
	if (Energy==0) StopFire();
	const auto* Player = Cast<ATPSPlayerCharacter>(OwnerPawn);
	const bool Aiming = Player && Player->bAiming;
	const float Spread = GetSpread();
	Bloom = Aiming ? FMath::Min(.68f,Spread+.4f) : FMath::Min(2.7f,Spread+.81f);
	LastShotTime = World->GetTimeSeconds();
	UpdateCells();
	Night::Sound(OwnerPawn,TEXT("Pulse"));
	if (auto* Character=Cast<ACharacter>(OwnerPawn))
		Night::Animate(Character,TEXT("Courier/AS_Courier_Pulse"));
	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);

	const FVector Direction = FMath::VRandCone(ViewRotation.Vector(),FMath::DegreesToRadians(Spread));
	const FVector TraceEnd = ViewLocation + Direction * FireRange;
	const FVector Start = Emitter ? Emitter->GetComponentLocation()+Emitter->GetForwardVector()*31.f : ViewLocation;
	FHitResult Hit;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(TPSWeaponTrace), false, OwnerPawn);

	World->LineTraceSingleByChannel(Hit, ViewLocation, TraceEnd, ECC_Visibility, QueryParams);
	const FVector AimPoint = Hit.bBlockingHit ? Hit.ImpactPoint : TraceEnd;
	// A corner visible to the camera can still block the character's shot.
	FHitResult Obstruction;
	if (World->LineTraceSingleByChannel(Obstruction, OwnerPawn->GetActorLocation()+FVector(0,0,36),
		AimPoint,ECC_Visibility,QueryParams) && Obstruction.GetActor()!=Hit.GetActor())
		Hit = Obstruction;
	if (Hit.bBlockingHit)
	{
		auto* Robot = Cast<ATPSAIEnemyCharacter>(Hit.GetActor());
		bool Critical = false;
		if (Robot)
		{
			const FVector Sensor = Robot->GetMesh()->GetSocketLocation(TEXT("helmet")) + FVector(0,0,9)
				+ Robot->GetActorForwardVector()*26.;
			Critical = FMath::PointDistToSegment(Sensor,ViewLocation,TraceEnd)<19.f;
		}
		const float Applied = UGameplayStatics::ApplyPointDamage(
			Hit.GetActor(),
			Critical ? Damage*2 : Damage,
			Direction,
			Hit,
			Controller,
			OwnerPawn,
			DamageTypeClass);
		if (Robot && Applied>0)
		{
			++Hits;
			bWeakHit = Critical;
			if (Critical) ++CriticalHits;
			LastHitTime = LastShotTime;
			if (Robot->HealthComponent->IsDead()) LastKillTime = LastShotTime;
			Night::Sound(OwnerPawn,Critical ? TEXT("Cell") : TEXT("Contact"),.8f);
		}
	}

	Night::Spark(World,Start,Hit.bBlockingHit ? Hit.ImpactPoint : TraceEnd,FLinearColor(1,.68,.27));
	OnShotFired.Broadcast();
}
