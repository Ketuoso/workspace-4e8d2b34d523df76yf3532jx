// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ACD_PlayerCharacter.generated.h"

class UCameraComponent;

UCLASS()
class STORAGECONDITIONS_API AACD_PlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:

	AACD_PlayerCharacter();

	void MoveToTool(FVector TargetLocation, FRotator TargetRotation);
	void AddMoveInput(FVector2D ActionValue);
	void AddLookInput(FVector2D ActionValue);
	void SaveFreeRoamState();
	void RestoreFreeRoamState();

protected:

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera = nullptr;

	// Высота камеры относительно центра капсулы.
	UPROPERTY(EditAnywhere, Category = "Camera")
	float EyeHeight = 70.0f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float LookSensitivity = 2.0f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float MinPitch = -80.0f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float MaxPitch = 80.0f;

private:

	void ApplyFirstPersonRotationSettings();

	FVector SavedFreeRoamLocation = FVector::ZeroVector;
	FRotator SavedFreeRoamCameraRotation = FRotator::ZeroRotator;
	bool bHasSavedFreeRoamState = false;
};
