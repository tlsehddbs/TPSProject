// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TPSPlayerMovementComponent.generated.h"

/**
 * Translates legacy input axes into third-person movement for its owner.
 * Keeping this separate from the pawn makes sprint and locomotion rules easy
 * to replace without changing camera, health, or combat code.
 */
UCLASS(ClassGroup = (TPS), meta = (BlueprintSpawnableComponent))
class TPSPROJECT_API UTPSPlayerMovementComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTPSPlayerMovementComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.0", Units = "cm/s"))
	float WalkSpeed = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.0", Units = "cm/s"))
	float SprintSpeed = 650.0f;

	UFUNCTION(BlueprintCallable, Category = "Movement")
	void MoveForward(float Value);

	UFUNCTION(BlueprintCallable, Category = "Movement")
	void MoveRight(float Value);

	UFUNCTION(BlueprintCallable, Category = "Movement")
	void StartSprint();

	UFUNCTION(BlueprintCallable, Category = "Movement")
	void StopSprint();

	UFUNCTION(BlueprintPure, Category = "Movement")
	bool IsSprinting() const { return bIsSprinting; }

protected:
	virtual void BeginPlay() override;

private:
	class ACharacter* GetOwnerCharacter() const;
	void ApplySpeed() const;

	bool bIsSprinting = false;
};
