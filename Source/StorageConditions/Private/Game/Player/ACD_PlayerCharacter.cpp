// Ketuoso Games

#include "Game/Player/ACD_PlayerCharacter.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraComponent.h"

AACD_PlayerCharacter::AACD_PlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	CameraSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraSpringArm"));
	CameraSpringArm->SetupAttachment(GetCapsuleComponent());
	CameraSpringArm->TargetArmLength = 0.0f;
	CameraSpringArm->bDoCollisionTest = false;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraSpringArm);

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

	if (CameraSpringArm)
	{
		CameraSpringArm->bUsePawnControlRotation = false;
	}

	if (Camera)
	{
		Camera->bUsePawnControlRotation = false;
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

	// InspectorPoint определяет только положение по XY и направление камеры.
	// Высоту оставляем от текущего положения игрока, а не от точки инструмента.
	TargetLocation.Z = GetActorLocation().Z;
	SetActorLocation(TargetLocation, false, nullptr, ETeleportType::TeleportPhysics);

	if (CameraSpringArm)
	{
		// InspectorPoint хранит мировой поворот, поэтому относительный поворот здесь не подходит.
		CameraSpringArm->SetWorldRotation(TargetRotation);
	}
}

void AACD_PlayerCharacter::SaveFreeRoamState()
{
	SavedFreeRoamLocation = GetActorLocation();
	SavedFreeRoamCameraRotation = CameraSpringArm
		? CameraSpringArm->GetComponentRotation()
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

	if (CameraSpringArm)
	{
		CameraSpringArm->SetWorldRotation(SavedFreeRoamCameraRotation);
	}

	if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
	{
		MovementComponent->SetMovementMode(MOVE_Walking);
	}

	bHasSavedFreeRoamState = false;
}

void AACD_PlayerCharacter::AddMoveInput(FVector2D ActionValue)
{
	if (!CameraSpringArm || ActionValue.IsNearlyZero())
	{
		return;
	}

	const FRotator MoveRotation(0.0f, CameraSpringArm->GetComponentRotation().Yaw, 0.0f);
	const FVector ForwardDirection = FRotationMatrix(MoveRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(MoveRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDirection, ActionValue.Y);
	AddMovementInput(RightDirection, ActionValue.X);
}

void AACD_PlayerCharacter::AddLookInput(FVector2D ActionValue)
{
	if (!CameraSpringArm)
	{
		return;
	}

	FRotator NewRotation = CameraSpringArm->GetRelativeRotation();
	NewRotation.Pitch = FMath::Clamp(NewRotation.Pitch + ActionValue.Y * LookSensitivity, MinPitch, MaxPitch);
	NewRotation.Yaw += ActionValue.X * LookSensitivity;
	NewRotation.Roll = 0.0;

	CameraSpringArm->SetRelativeRotation(NewRotation);
}
