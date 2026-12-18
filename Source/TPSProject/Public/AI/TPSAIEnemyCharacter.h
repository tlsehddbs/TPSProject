// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TPSAIEnemyCharacter.generated.h"

/**
 * Minimal enemy pawn for the TPS prototype.
 *
 * Create a Blueprint child to assign a mesh and animation blueprint; the C++
 * controller already provides sight-gated chasing through the navigation mesh.
 */
UCLASS(Blueprintable)
class TPSPROJECT_API ATPSAIEnemyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ATPSAIEnemyCharacter();
	void StartAttack(APawn* Target);
	bool IsAttacking() const;
	void ConfigureWave(bool Ranged, int32 Wave);
	bool IsRanged() const { return bRanged; }
	FVector LockedPosition = FVector::ZeroVector;

	/** Reusable health state shared with the player pawn. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class UTPSHealthComponent* HealthComponent;

	/** Maximum distance at which this enemy can acquire the player. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI|Chase", meta = (ClampMin = "100.0", Units = "cm"))
	float ChaseRadius = 4000.0f;

	/** Distance from the player at which the enemy stops to prepare an attack. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI|Chase", meta = (ClampMin = "0.0", Units = "cm"))
	float AttackRange = 180.0f;

	/** Movement speed while pursuing the player. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI|Chase", meta = (ClampMin = "0.0", Units = "cm/s"))
	float ChaseSpeed = 350.0f;

protected:
	virtual void BeginPlay() override;

private:
	bool bRanged = false;
	FTimerHandle StrikeTimer;
	float NextAttack = 0;
	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> Sensor;
	UFUNCTION()
	void HandleHit(float Current, float Maximum);
	UFUNCTION()
	void HandleDeath();
};
