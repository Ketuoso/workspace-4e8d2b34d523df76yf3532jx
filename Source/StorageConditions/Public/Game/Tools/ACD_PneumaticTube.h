// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "ACD_PneumaticTube.generated.h"

class AACD_ItemBase;
class USceneComponent;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FACD_OnTubeArrivalCompleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FACD_OnTubeDepartureCompleted);

UCLASS(Blueprintable)
class STORAGECONDITIONS_API AACD_PneumaticTube : public AActor
{
	GENERATED_BODY()
	
public:

	AACD_PneumaticTube();

	virtual void Tick(float DeltaSeconds) override;

	// Предмет уже должен быть заспавнен менеджером смены.
	UFUNCTION(BlueprintCallable, Category = "Delivery")
	void PlayArrival(AACD_ItemBase* Item);

	UFUNCTION(BlueprintCallable, Category = "Delivery")
	void PlayDeparture();

	UFUNCTION(BlueprintPure, Category = "Delivery")
	FTransform GetItemSpawnTransform() const;

	UFUNCTION(BlueprintCallable, Category = "Door")
	void SetDoorOpen(bool bOpen);

	UPROPERTY(BlueprintAssignable, Category = "Delivery")
	FACD_OnTubeArrivalCompleted OnArrivalCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Delivery")
	FACD_OnTubeDepartureCompleted OnDepartureCompleted;

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> TubeMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CapsuleMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> DoorMesh = nullptr;

	// По умолчанию находится в центре капсулы; при необходимости сместить в редакторе.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SpawnPoint = nullptr;

	UPROPERTY(EditAnywhere, Category = "Door")
	float DoorClosedZ = 115.0f;

	UPROPERTY(EditAnywhere, Category = "Door")
	float DoorOpenZ = 160.0f;

	UPROPERTY(EditAnywhere, Category = "Door", meta = (ClampMin = "0.01"))
	float DoorMoveDuration = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Delivery", meta = (ClampMin = "0.0"))
	float ArrivalDelay = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Delivery", meta = (ClampMin = "0.0"))
	float DepartureDelay = 1.0f;

private:

	enum class ETubeOperation : uint8
	{
		None,
		WaitingForArrival,
		OpeningForArrival,
		ClosingForDeparture,
		WaitingForDeparture
	};

	UPROPERTY(Transient)
	TObjectPtr<AACD_ItemBase> TransportedItem = nullptr;

	FTimerHandle ArrivalTimer;
	FTimerHandle DepartureTimer;

	ETubeOperation Operation = ETubeOperation::None;
	bool bDoorMoving = false;
	bool bDoorOpening = false;

	void HandleArrivalDelayElapsed();
	void HandleDepartureDelayElapsed();
	void HandleDoorReachedTarget();

};
