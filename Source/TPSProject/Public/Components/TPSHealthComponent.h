// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TPSHealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FTPSHealthChanged, float, CurrentHealth, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FTPSDeath);

/**
 * Reusable health state for characters and destructible gameplay actors.
 *
 * The component subscribes to its owner's standard damage event, so callers
 * can use UGameplayStatics::ApplyDamage without knowing the concrete pawn.
 */
UCLASS(ClassGroup = (TPS), meta = (BlueprintSpawnableComponent))
class TPSPROJECT_API UTPSHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTPSHealthComponent();

	/** Starting and maximum health after ResetHealth is called. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Health", meta = (ClampMin = "1.0"))
	float MaxHealth = 100.0f;

	/** Current health, kept visible for Blueprint UI and debugging. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Health", meta = (ClampMin = "0.0"))
	float CurrentHealth = 100.0f;

	UPROPERTY(BlueprintAssignable, Category = "Health")
	FTPSHealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Health")
	FTPSDeath OnDeath;

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHealthPercent() const;

	UFUNCTION(BlueprintPure, Category = "Health")
	bool IsDead() const;

	UFUNCTION(BlueprintCallable, Category = "Health")
	void ResetHealth();

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOwnerDamaged(
		AActor* DamagedActor,
		float Damage,
		const UDamageType* DamageType,
		AController* InstigatedBy,
		AActor* DamageCauser);
};
