// Copyright Epic Games, Inc. All Rights Reserved.

#include "Player/TPSPlayerCharacter.h"

#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/TPSCombatComponent.h"
#include "Components/TPSHealthComponent.h"
#include "Components/TPSPlayerMovementComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Core/TPSGameMode.h"
#include "NightEffects.h"

ATPSPlayerCharacter::ATPSPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
	GetCharacterMovement()->JumpZVelocity = 700.0f;
	GetCharacterMovement()->AirControl = 0.35f;

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> CourierMesh(
		TEXT("/Game/TPS/Crew/Courier/SK_Operator.SK_Operator"));
	if (CourierMesh.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(CourierMesh.Object);
		GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -96.0f));
	}

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 350.0f;
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->PostProcessSettings.bOverride_AutoExposureBias = true;
	FollowCamera->PostProcessSettings.AutoExposureBias = -.65f;
	FollowCamera->PostProcessSettings.bOverride_MotionBlurAmount = true;
	FollowCamera->PostProcessSettings.MotionBlurAmount = .05f;

	PlayerMovement = CreateDefaultSubobject<UTPSPlayerMovementComponent>(TEXT("PlayerMovement"));
	HealthComponent = CreateDefaultSubobject<UTPSHealthComponent>(TEXT("HealthComponent"));
	CombatComponent = CreateDefaultSubobject<UTPSCombatComponent>(TEXT("CombatComponent"));
}

void ATPSPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	check(PlayerMovement);

	PlayerInputComponent->BindAxis(TEXT("MoveForward"), PlayerMovement, &UTPSPlayerMovementComponent::MoveForward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), PlayerMovement, &UTPSPlayerMovementComponent::MoveRight);
	PlayerInputComponent->BindAxis(TEXT("Turn"), this, &ThisClass::Turn);
	PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &ThisClass::LookUp);
	PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &ACharacter::Jump);
	PlayerInputComponent->BindAction(TEXT("Jump"), IE_Released, this, &ACharacter::StopJumping);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, PlayerMovement, &UTPSPlayerMovementComponent::StartSprint);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, PlayerMovement, &UTPSPlayerMovementComponent::StopSprint);
	PlayerInputComponent->BindAction(TEXT("Fire"), IE_Pressed, CombatComponent, &UTPSCombatComponent::StartFire);
	PlayerInputComponent->BindAction(TEXT("Fire"), IE_Released, CombatComponent, &UTPSCombatComponent::StopFire).bExecuteWhenPaused=true;
	PlayerInputComponent->BindAction(TEXT("Aim"), IE_Pressed, this, &ThisClass::Aim);
	PlayerInputComponent->BindAction(TEXT("Aim"), IE_Released, this, &ThisClass::ReleaseAim).bExecuteWhenPaused=true;
	PlayerInputComponent->BindAction(TEXT("Recharge"), IE_Pressed, CombatComponent, &UTPSCombatComponent::Recharge);
	if (auto* Game = GetWorld()->GetAuthGameMode<ATPSGameMode>())
	{
		PlayerInputComponent->BindAction(TEXT("PauseShift"),IE_Pressed,Game,&ATPSGameMode::TogglePause).bExecuteWhenPaused=true;
		PlayerInputComponent->BindAction(TEXT("Retry"),IE_Pressed,Game,&ATPSGameMode::Retry).bExecuteWhenPaused=true;
	}
}

void ATPSPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	HealthComponent->OnHealthChanged.AddDynamic(this,&ThisClass::OnHealth);
}

void ATPSPlayerCharacter::OnHealth(float Current, float Maximum)
{
	LastDamageTime = GetWorld()->GetTimeSeconds();
	Night::Sound(this,TEXT("Hurt"));
}

void ATPSPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const bool Facing = bAiming || GetWorld()->GetTimeSeconds()-CombatComponent->LastShotTime<.45f;
	bUseControllerRotationYaw = Facing;
	GetCharacterMovement()->bOrientRotationToMovement = !Facing;
	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength,bAiming ? 138.f : 219.f,DeltaSeconds,15.f);
	CameraBoom->SocketOffset = FMath::VInterpTo(CameraBoom->SocketOffset,FVector(0,bAiming ? 66 : 79,60),DeltaSeconds,16.f);
	const float Kick = FMath::Max(0.f,1.f-(GetWorld()->GetTimeSeconds()-CombatComponent->LastShotTime)*11.f);
	FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView,(bAiming ? 54.f : 80.f)+Kick*1.7f,DeltaSeconds,20.f));
	if (GetCharacterMovement()->IsMovingOnGround() && GetVelocity().Size2D()>80)
	{
		StepTime -= DeltaSeconds;
		if (StepTime<=0)
		{
			StepTime = GetVelocity().Size2D()>480 ? .25f : .34f;
			Night::Sound(this,TEXT("Step"),.33f);
		}
	}
}

void ATPSPlayerCharacter::Aim() { bAiming = true; }
void ATPSPlayerCharacter::ReleaseAim() { bAiming = false; }

void ATPSPlayerCharacter::Turn(float Value)
{
	AddControllerYawInput(bAiming ? Value*.62f : Value);
}

void ATPSPlayerCharacter::LookUp(float Value)
{
	AddControllerPitchInput(bAiming ? Value*.62f : Value);
}
