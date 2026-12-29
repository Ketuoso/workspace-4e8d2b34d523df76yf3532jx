// Ketuoso Games

#include "Game/Player/ACD_PlayerCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraComponent.h"

AACD_PlayerCharacter::AACD_PlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());

	ApplyFirstPersonRotationSettings();
}

void AACD_PlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Blueprint Class Defaults могут переопределить значения конструктора.
	ApplyFirstPersonRotationSettings();
}

void AACD_PlayerCharacter::ApplyFirstPersonRotationSettings()
{
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
	{
		MovementComponent->bOrientRotationToMovement = false;
		MovementComponent->bUseControllerDesiredRotation = false;
	}

	if (Camera)
	{
		Camera->SetRelativeLocation(FVector(0.0f, 0.0f, EyeHeight));
		Camera->bUsePawnControlRotation = false;
		// Положение камеры следует за капсулой, а мировой поворот — нет.
		Camera->SetUsingAbsoluteRotation(true);
	}
}

void AACD_PlayerCharacter::MoveToTool(FVector TargetLocation, FRotator TargetRotation)
{
	ApplyFirstPersonRotationSettings();

	if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
	{
		MovementComponent->StopMovementImmediately();
		MovementComponent->SetMovementMode(MOVE_None);
	}

	// InspectorPoint задаёт мировую позицию камеры. Актер смещается ниже,
	// чтобы после телепортации камера оказалась точно в этой позиции.
	FVector ActorTargetLocation = TargetLocation;
	if (Camera)
	{
		const FVector CameraOffset = Camera->GetComponentLocation() - GetActorLocation();
		ActorTargetLocation -= CameraOffset;
	}

	SetActorLocation(ActorTargetLocation, false, nullptr, ETeleportType::TeleportPhysics);

	if (Camera)
	{
		Camera->SetWorldRotation(TargetRotation);
	}
}

void AACD_PlayerCharacter::SaveFreeRoamState()
{
	SavedFreeRoamLocation = GetActorLocation();
	SavedFreeRoamCameraRotation = Camera
		? Camera->GetComponentRotation()
		: GetActorRotation();
	bHasSavedFreeRoamState = true;
}

void AACD_PlayerCharacter::RestoreFreeRoamState()
{
	if (!bHasSavedFreeRoamState)
	{
		return;
	}

	ApplyFirstPersonRotationSettings();

	if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
	{
		MovementComponent->StopMovementImmediately();
	}

	SetActorLocation(SavedFreeRoamLocation, false, nullptr, ETeleportType::TeleportPhysics);

	if (Camera)
	{
		Camera->SetWorldRotation(SavedFreeRoamCameraRotation);
	}

	if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
	{
		MovementComponent->SetMovementMode(MOVE_Walking);
	}

	bHasSavedFreeRoamState = false;
}

void AACD_PlayerCharacter::AddMoveInput(FVector2D ActionValue)
{
	if (!Camera || ActionValue.IsNearlyZero())
	{
		return;
	}

	const FRotator MoveRotation(0.0f, Camera->GetComponentRotation().Yaw, 0.0f);
	const FVector ForwardDirection = FRotationMatrix(MoveRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(MoveRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDirection, ActionValue.Y);
	AddMovementInput(RightDirection, ActionValue.X);
}

void AACD_PlayerCharacter::AddLookInput(FVector2D ActionValue)
{
	if (!Camera)
	{
		return;
	}

	FRotator NewRotation = Camera->GetComponentRotation();
	NewRotation.Pitch = FMath::Clamp(NewRotation.Pitch + ActionValue.Y * LookSensitivity, MinPitch, MaxPitch);
	NewRotation.Yaw += ActionValue.X * LookSensitivity;
	NewRotation.Roll = 0.0;

	Camera->SetWorldRotation(NewRotation);
}
