// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/Core/Interface/ACD_Interactable.h"
#include "TimerManager.h"
#include "ACD_ShiftControlButton.generated.h"

class AACD_ShiftManager;
class USceneComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class STORAGECONDITIONS_API AACD_ShiftControlButton : public AActor, public IACD_Interactable
{
	GENERATED_BODY()
	
public:

	AACD_ShiftControlButton();

	virtual bool CanInteract_Implementation(AACD_PlayerController* Interactor) override;
	virtual FText GetInteractionText_Implementation(AACD_PlayerController* Interactor) override;
	virtual void Interact_Implementation(AACD_PlayerController* Interactor) override;

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ButtonFrameMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ButtonMesh = nullptr;

	// Локальное смещение нажимаемой части. По умолчанию — 3 см вниз.
	UPROPERTY(EditAnywhere, Category = "Animation")
	FVector PressedOffset = FVector(0.0, 0.0, -3.0);

	UPROPERTY(EditAnywhere, Category = "Animation", meta = (ClampMin = "0.01"))
	float PressDuration = 0.12f;

private:

	UPROPERTY(Transient)
	TObjectPtr<AACD_ShiftManager> ShiftManager = nullptr;

	FVector ButtonRestLocation = FVector::ZeroVector;
	FTimerHandle ReleaseTimer;

	AACD_ShiftManager* ResolveShiftManager();
	void PressButton();
	void ReleaseButton();

};
