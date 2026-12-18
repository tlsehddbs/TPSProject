// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TPSPlayerCharacter.generated.h"

/**
 * Third-person maintenance courier.
 * All control bindings use Unreal's legacy Action/Axis mapping system.
 */
UCLASS(Blueprintable)
class TPSPROJECT_API ATPSPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ATPSPlayerCharacter();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	bool bAiming = false;
	float LastDamageTime = -2.f;

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class UCameraComponent* FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class UTPSPlayerMovementComponent* PlayerMovement;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class UTPSHealthComponent* HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class UTPSCombatComponent* CombatComponent;

private:
	void Aim();
	void ReleaseAim();
	UFUNCTION()
	void OnHealth(float Current, float Maximum);
	float StepTime = 0.f;
	void Turn(float Value);
	void LookUp(float Value);
};
