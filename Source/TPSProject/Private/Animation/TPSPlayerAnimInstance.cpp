// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/TPSPlayerAnimInstance.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Character.h"

void UTPSPlayerAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	PlayerCharacter = Cast<ACharacter>(TryGetPawnOwner());
}

void UTPSPlayerAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (!PlayerCharacter)
	{
		PlayerCharacter = Cast<ACharacter>(TryGetPawnOwner());
	}

	if (!PlayerCharacter)
	{
		return;
	}

	const FVector Velocity = PlayerCharacter->GetVelocity();
	GroundSpeed = Velocity.Size2D();
	// Separate start/stop thresholds avoid flickering between Idle and Move.
	bMoving = GroundSpeed > (bMoving ? 4.f : 8.f);
	bSprinting = GroundSpeed > 520.f;
	if (bMoving)
	{
		const FVector LocalVelocity = PlayerCharacter->GetActorTransform().InverseTransformVectorNoScale(Velocity);
		Direction = FMath::RadiansToDegrees(FMath::Atan2(LocalVelocity.Y, LocalVelocity.X));
	}

	if (const UCharacterMovementComponent* Movement = PlayerCharacter->GetCharacterMovement())
	{
		bIsInAir = Movement->IsFalling();
		bIsRising = bIsInAir && Velocity.Z > 0.f;
		bIsDescending = bIsInAir && !bIsRising;
		bIsAccelerating = Movement->GetCurrentAcceleration().SizeSquared2D() > 0.0f;
	}
}
