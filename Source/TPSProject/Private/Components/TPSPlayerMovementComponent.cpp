// Copyright Epic Games, Inc. All Rights Reserved.

#include "Components/TPSPlayerMovementComponent.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Math/RotationMatrix.h"

UTPSPlayerMovementComponent::UTPSPlayerMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UTPSPlayerMovementComponent::BeginPlay()
{
	Super::BeginPlay();
	ApplySpeed();
}

void UTPSPlayerMovementComponent::MoveForward(float Value)
{
	ACharacter* Character = GetOwnerCharacter();
	if (!Character || FMath::IsNearlyZero(Value))
	{
		return;
	}

	const FRotator YawRotation(0.0f, Character->GetControlRotation().Yaw, 0.0f);
	Character->AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X), Value);
}

void UTPSPlayerMovementComponent::MoveRight(float Value)
{
	ACharacter* Character = GetOwnerCharacter();
	if (!Character || FMath::IsNearlyZero(Value))
	{
		return;
	}

	const FRotator YawRotation(0.0f, Character->GetControlRotation().Yaw, 0.0f);
	Character->AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y), Value);
}

void UTPSPlayerMovementComponent::StartSprint()
{
	bIsSprinting = true;
	ApplySpeed();
}

void UTPSPlayerMovementComponent::StopSprint()
{
	bIsSprinting = false;
	ApplySpeed();
}

ACharacter* UTPSPlayerMovementComponent::GetOwnerCharacter() const
{
	return Cast<ACharacter>(GetOwner());
}

void UTPSPlayerMovementComponent::ApplySpeed() const
{
	if (ACharacter* Character = GetOwnerCharacter())
	{
		Character->GetCharacterMovement()->MaxWalkSpeed = bIsSprinting ? SprintSpeed : WalkSpeed;
	}
}
