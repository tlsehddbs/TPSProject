// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "TPSPlayerAnimInstance.generated.h"

/** Shared motion state for Courier and Warden. */
UCLASS(Blueprintable, BlueprintType)
class TPSPROJECT_API UTPSPlayerAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	float GroundSpeed = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bMoving = false;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bSprinting = false;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	float Direction = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bIsInAir = false;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bIsRising = false;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bIsDescending = false;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bIsAccelerating = false;

private:
	UPROPERTY(Transient)
	class ACharacter* PlayerCharacter;
};
