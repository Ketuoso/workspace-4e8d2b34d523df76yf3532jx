// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ACD_PlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;

UCLASS()
class STORAGECONDITIONS_API AACD_PlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AACD_PlayerCharacter();

	void MoveToTool(FVector TargetLocation, FRotator TargetRotation);
	void LookAtRotation(FVector2D ActionValue);

protected:

	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere) TObjectPtr<USpringArmComponent> SpringArm;
	UPROPERTY(EditAnywhere) TObjectPtr<UCameraComponent> Camera;
};
