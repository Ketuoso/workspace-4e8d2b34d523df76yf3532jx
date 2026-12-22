// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/Player/ACD_PlayerCharacter.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraComponent.h"


// Sets default values
AACD_PlayerCharacter::AACD_PlayerCharacter()
{

	PrimaryActorTick.bCanEverTick = false;

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));

	SpringArm->SetupAttachment(GetCapsuleComponent());
	Camera->SetupAttachment(SpringArm);


}

void AACD_PlayerCharacter::MoveToTool(FVector TargetLocation, FRotator TargetRotation)
{
	SetActorLocation(TargetLocation);
	SpringArm->SetRelativeRotation(TargetRotation);
}

void AACD_PlayerCharacter::LookAtRotation(FVector2D ActionValue)
{
	if (SpringArm->GetRelativeRotation().Pitch + (ActionValue.Y * 2) <= 80.f && SpringArm->GetRelativeRotation().Pitch + (ActionValue.Y * 2) >= -80.f)
	{
		SpringArm->SetRelativeRotation(FRotator(ActionValue.Y * 2, ActionValue.X * 2, 0));
	}
	else
	{
		SpringArm->SetRelativeRotation(FRotator(0, ActionValue.X * 2, 0));
	}
}


void AACD_PlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	
}



