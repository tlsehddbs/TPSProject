// Copyright Epic Games, Inc. All Rights Reserved.

#include "AI/TPSAIEnemyController.h"

#include "AI/TPSAIEnemyCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "TimerManager.h"

ATPSAIEnemyController::ATPSAIEnemyController()
{
	bAttachToPawn = true;
}

void ATPSAIEnemyController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	MovingUntil = 0.f;
	StrafeSide = InPawn->GetActorLocation().Y>0 ? 1.f : -1.f;

	UpdateChaseTarget();
	GetWorld()->GetTimerManager().SetTimer(
		TargetUpdateTimer,
		this,
		&ThisClass::UpdateChaseTarget,
		TargetUpdateInterval,
		true);
}

void ATPSAIEnemyController::OnUnPossess()
{
	GetWorld()->GetTimerManager().ClearTimer(TargetUpdateTimer);
	StopMovement();
	ClearFocus(EAIFocusPriority::Gameplay);

	Super::OnUnPossess();
}

void ATPSAIEnemyController::UpdateChaseTarget()
{
	ATPSAIEnemyCharacter* Enemy = GetControlledEnemy();
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);

	if (!Enemy || !PlayerPawn)
	{
		StopMovement();
		ClearFocus(EAIFocusPriority::Gameplay);
		return;
	}

	const float DistanceSquared = FVector::DistSquared(Enemy->GetActorLocation(), PlayerPawn->GetActorLocation());
	if (Enemy->IsAttacking() || GetWorld()->GetTimeSeconds() < MovingUntil) return;
	const bool bCanChase = DistanceSquared <= FMath::Square(Enemy->ChaseRadius);

	if (!bCanChase)
	{
		StopMovement();
		ClearFocus(EAIFocusPriority::Gameplay);
		return;
	}

	SetFocus(PlayerPawn, EAIFocusPriority::Gameplay);

	if (DistanceSquared <= FMath::Square(Enemy->AttackRange) && LineOfSightTo(PlayerPawn))
	{
		StopMovement();
		Enemy->StartAttack(PlayerPawn);
		return;
	}

	// A jumping player or a raised floor strip can put the pawn outside a walkable polygon.
	auto* Navigation = UNavigationSystemV1::GetCurrent(GetWorld());
	FNavLocation Goal;
	if (Navigation && Navigation->ProjectPointToNavigation(PlayerPawn->GetActorLocation(), Goal, FVector(160,160,450)))
	{
		// Keep following the existing path while its destination is within the acceptance radius.
		constexpr float Acceptance = 45.f;
		const auto Path = GetPathFollowingComponent()->GetPath();
		if (GetMoveStatus() == EPathFollowingStatus::Moving && Path.IsValid() && Path->IsValid() &&
			FVector::DistSquared(Path->GetEndLocation(), Goal.Location) <= FMath::Square(Acceptance))
			return;
		MoveToLocation(Goal.Location, Acceptance, false, true, false, false, nullptr, true);
	}
}

void ATPSAIEnemyController::MoveAfterVolley()
{
	auto* Enemy = GetControlledEnemy();
	auto* Nav = UNavigationSystemV1::GetCurrent(GetWorld());
	if (!Enemy || !Nav) return;
	const FVector Here = Enemy->GetActorLocation();
	for (int Attempt = 0; Attempt < 2; ++Attempt)
	{
		const FVector Destination = Here + Enemy->GetActorRightVector()*StrafeSide*320.f;
		StrafeSide *= -1.f;
		FNavLocation Floor;
		if (Nav->ProjectPointToNavigation(Destination,Floor,FVector(95,95,145))
			&& FMath::Abs(Floor.Location.Z-Here.Z+96)<50
			&& MoveToLocation(Floor.Location,25,false,true,false,true,nullptr,false)==EPathFollowingRequestResult::RequestSuccessful)
		{
			MovingUntil = GetWorld()->GetTimeSeconds()+1.4f;
			break;
		}
	}
}

ATPSAIEnemyCharacter* ATPSAIEnemyController::GetControlledEnemy() const
{
	return Cast<ATPSAIEnemyCharacter>(GetPawn());
}
