// Ketuoso Games

#include "Game/Player/ACD_PlayerCharacter.h"
#include "GameFramework/SpringArmComponent.h"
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
}

void AACD_PlayerCharacter::MoveToTool(FVector TargetLocation, FRotator TargetRotation)
{
	SetActorLocation(TargetLocation, false, nullptr, ETeleportType::TeleportPhysics);

	if (CameraSpringArm)
	{
		// InspectorPoint хранит мировой поворот, поэтому относительный поворот здесь не подходит.
		CameraSpringArm->SetWorldRotation(TargetRotation);
	}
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
