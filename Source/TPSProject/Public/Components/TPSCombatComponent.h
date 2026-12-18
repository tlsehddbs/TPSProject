// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TPSCombatComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FTPSShotFired);

/**
 * Lightweight reusable hitscan combat component.
 *
 * It traces from the owning player's view and uses the engine damage pipeline,
 * allowing any actor with UTPSHealthComponent to receive the shot.
 */
UCLASS(ClassGroup = (TPS), meta = (BlueprintSpawnableComponent))
class TPSPROJECT_API UTPSCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTPSCombatComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "1.0", Units = "cm"))
	float FireRange = 10000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0"))
	float Damage = 25.0f;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FTPSShotFired OnShotFired;

	/** Fires a ray from the player's active view. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void Fire();
	void StartFire();
	void StopFire();
	float GetSpread() const;

	virtual void BeginPlay() override;
	void Recharge();
	float RechargeProgress() const;
	bool IsCharging() const;
	static constexpr int32 Capacity = 18;
	UPROPERTY(BlueprintReadOnly, Category="Power")
	int32 Energy = Capacity;
	float LastHitTime = -1.f;
	float LastShotTime = -1.f;
	float LastKillTime = -2.f;
	bool bWeakHit = false;
	int32 Shots = 0;
	int32 Hits = 0;
	int32 CriticalHits = 0;

private:
	void CompleteCharge();
	void UpdateCells();
	FTimerHandle ChargeTimer;
	FTimerHandle BurstTimer;
	float Bloom = 0.f;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Cells;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Emitter;
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TSubclassOf<class UDamageType> DamageTypeClass;
};
