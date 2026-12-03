

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FR_CharacterBase.generated.h"

UENUM()
enum class EFR_MovementState
{
	Walking,
	Sprinting,
	Crouching
};

class USpringArmComponent;
class UCameraComponent;
class USphereComponent;
class UFR_InteractionComponent;
class UFR_VisionComponent;
class UMaterialInterface;

UCLASS()
class FALSEROUTES_API AFR_CharacterBase : public ACharacter
{
	GENERATED_BODY()

public:

	AFR_CharacterBase();

	void Move(float InX, float InY);
	void LookAtRotation(FRotator& NewRotation);
	virtual bool CanFollowCursor() const;

	// Управляется ли персонаж локальным игроком (не AI).
	bool IsControlledByLocalPlayer() const;

	void Sprint(bool bIsSprint);
	void MovementStateCrouch(bool bIsCrounch);
	
	EFR_MovementState GetMovementState() const{ return CurrentMovementState; }

	void SetMovementState(EFR_MovementState NewState);

	UFR_InteractionComponent* GetInteractionComponent() { return FR_InteractionComponent; }
	USphereComponent* GetInteractionSphere() { return InteractionSphere; }

	// Восприятие этого персонажа другими (UFR_VisionComponent).
	virtual bool IsPerceivableByOthers() const;
	void SetPerceivedVisible(bool bNewVisible);
	TArray<FVector> GetVisionAnchorPoints() const;

	// Параметры зрения для UFR_VisionComponent.
	float GetViewingAngle() const { return ViewingAngle; }
	float GetForwardVisionDistance() const { return ForwardVisiondDistance; }
	float GetNearVisionRadius() const { return NearVisionRadius; }
	float GetVisionEyeOffsetZ() const { return OffsetLocationToZ; }

protected:

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;



	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera") TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera") TObjectPtr<UCameraComponent> Camera;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction") TObjectPtr<USphereComponent> InteractionSphere;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction") TObjectPtr<UFR_InteractionComponent> FR_InteractionComponent;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vision") TObjectPtr<UFR_VisionComponent> VisionComponent;



private:

	void InizializationRenderTarget();
	void UpdateFOGOrigin();
	void UpdateFrontVisionRays();
	void UpdateNearVisionRays();
	void BuildFrontFOGTriangles();
	void DrawNearFOGMask();
	FVector2D WorldToFOGPixel(FVector WorldLocation);
	void RefreshFOG();
	void SnapOriginToTexelGrid();

	void UpdateIdleCursorRotation(float DeltaTime);

	UPROPERTY(EditDefaultsOnly, Category = "FR_Rotation") float CursorFollowSpeedThreshold = 25.f;
	UPROPERTY(EditDefaultsOnly, Category = "FR_Rotation") float IdleCursorGraceDuration = 0.3f;
	UPROPERTY(EditDefaultsOnly, Category = "FR_Rotation") float IdleTurnSpeedDegPerSec = 540.f;

	float TargetCursorYaw = 0.f;
	float IdleCursorGraceTimer = 0.f;
	bool bHasCursorYawTarget = false;

	UPROPERTY(EditAnywhere, Category = "FR_Movement") EFR_MovementState CurrentMovementState = EFR_MovementState::Walking;
	UPROPERTY(EditAnywhere, Category = "FR_Movement") float WalkSpeed = 200.f;
	UPROPERTY(EditAnywhere, Category = "FR_Movement") float SprintSpeed = 400.f;

	UPROPERTY(Transient) UMaterialInstanceDynamic* FOG_MID;
	FVector2D FOG_OriginXY = FVector2D::ZeroVector;
	UPROPERTY(Transient) UTextureRenderTarget2D* FOG_RT;

	TArray<FVector> FrontVisionPoints;
	TArray<FVector> NearVisionPoints;
	TArray<FCanvasUVTri> NearFOGTriangles;
	TArray<FCanvasUVTri> FrontFOGTriangles;

	bool bIsPerceivedVisible = true;

	UPROPERTY(EditDefaultsOnly, Category = "FOG") TObjectPtr<UMaterialInterface> FOG_Material;
	UPROPERTY(EditDefaultsOnly, Category = "FOG") float FOG_WorldSpan = 2800.f;
	UPROPERTY(EditDefaultsOnly, Category = "FOG") int32 FOG_RTResolution = 3072;
	UPROPERTY(EditDefaultsOnly, Category = "FOG") int32 FrontRayCount = 40;
	UPROPERTY(EditDefaultsOnly, Category = "FOG") int32 NearRayCount = 72;
	UPROPERTY(EditDefaultsOnly, Category = "FOG") float ViewingAngle = 110.f;
	UPROPERTY(EditDefaultsOnly, Category = "FOG") float ForwardVisiondDistance = 900.f;
	UPROPERTY(EditDefaultsOnly, Category = "FOG") float NearVisionRadius = 150.f;
	UPROPERTY(EditDefaultsOnly, Category = "FOG") float OffsetLocationToZ = 200.f;

	
};
