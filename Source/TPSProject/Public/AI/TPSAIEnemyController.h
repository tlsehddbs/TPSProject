// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Engine/TimerHandle.h"
#include "TPSAIEnemyController.generated.h"

class ATPSAIEnemyCharacter;

/**
 * A lightweight prototype controller: it periodically finds player zero,
 * checks range and line of sight, then requests a navigation move.
 */
UCLASS()
class TPSPROJECT_API ATPSAIEnemyController : public AAIController
{
	GENERATED_BODY()

public:
	ATPSAIEnemyController();
	void MoveAfterVolley();

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

private:
	void UpdateChaseTarget();
	ATPSAIEnemyCharacter* GetControlledEnemy() const;

	/** How often the controller reassesses visibility and distance. */
	UPROPERTY(EditDefaultsOnly, Category = "AI|Chase", meta = (ClampMin = "0.05", Units = "s"))
	float TargetUpdateInterval = 0.25f;

	FTimerHandle TargetUpdateTimer;
	float MovingUntil = 0.f;
	float StrafeSide = 1.f;
};
