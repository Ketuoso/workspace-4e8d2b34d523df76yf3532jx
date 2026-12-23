// Ketuoso Games


#include "Game/Tools/ACD_PneumaticTube.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Game/Items/ACD_ItemBase.h"

AACD_PneumaticTube::AACD_PneumaticTube()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	TubeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TubeMesh"));
	TubeMesh->SetupAttachment(SceneRoot);

	CapsuleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CapsuleMesh"));
	CapsuleMesh->SetupAttachment(SceneRoot);

	DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
	DoorMesh->SetupAttachment(SceneRoot);
	DoorMesh->SetRelativeLocation(FVector(0.0, 0.0, DoorClosedZ));

	SpawnPoint = CreateDefaultSubobject<USceneComponent>(TEXT("SpawnPoint"));
	SpawnPoint->SetupAttachment(CapsuleMesh);
}

void AACD_PneumaticTube::BeginPlay()
{
	Super::BeginPlay();

	if (DoorMesh)
	{
		FVector DoorLocation = DoorMesh->GetRelativeLocation();
		DoorLocation.Z = DoorClosedZ;
		DoorMesh->SetRelativeLocation(DoorLocation);
	}

	SetActorTickEnabled(false);
}

void AACD_PneumaticTube::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ArrivalTimer);
	GetWorldTimerManager().ClearTimer(DepartureTimer);
	Super::EndPlay(EndPlayReason);
}

void AACD_PneumaticTube::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bDoorMoving || !DoorMesh)
	{
		SetActorTickEnabled(false);
		return;
	}

	const float TargetZ = bDoorOpening ? DoorOpenZ : DoorClosedZ;
	const float MoveSpeed = FMath::Abs(DoorOpenZ - DoorClosedZ) / FMath::Max(DoorMoveDuration, 0.01f);

	FVector DoorLocation = DoorMesh->GetRelativeLocation();
	DoorLocation.Z = FMath::FInterpConstantTo(DoorLocation.Z, TargetZ, DeltaSeconds, MoveSpeed);

	if (FMath::IsNearlyEqual(DoorLocation.Z, TargetZ, 0.01f))
	{
		DoorLocation.Z = TargetZ;
		bDoorMoving = false;
		SetActorTickEnabled(false);
		DoorMesh->SetRelativeLocation(DoorLocation);
		HandleDoorReachedTarget();
		return;
	}

	DoorMesh->SetRelativeLocation(DoorLocation);
}

FTransform AACD_PneumaticTube::GetItemSpawnTransform() const
{
	return SpawnPoint ? SpawnPoint->GetComponentTransform() : GetActorTransform();
}

void AACD_PneumaticTube::PlayArrival(AACD_ItemBase* Item)
{
	if (Operation != ETubeOperation::None || !IsValid(Item))
	{
		return;
	}

	TransportedItem = Item;
	TransportedItem->SetActorHiddenInGame(true);
	Operation = ETubeOperation::WaitingForArrival;

	SetDoorOpen(false);
	GetWorldTimerManager().ClearTimer(DepartureTimer);

	if (ArrivalDelay <= 0.0f)
	{
		HandleArrivalDelayElapsed();
		return;
	}

	GetWorldTimerManager().SetTimer(
		ArrivalTimer,
		this,
		&AACD_PneumaticTube::HandleArrivalDelayElapsed,
		ArrivalDelay,
		false);
}

void AACD_PneumaticTube::PlayDeparture()
{
	if (Operation != ETubeOperation::None)
	{
		return;
	}

	Operation = ETubeOperation::ClosingForDeparture;
	GetWorldTimerManager().ClearTimer(ArrivalTimer);
	SetDoorOpen(false);
}

void AACD_PneumaticTube::SetDoorOpen(bool bOpen)
{
	if (!DoorMesh)
	{
		return;
	}

	bDoorOpening = bOpen;
	const float TargetZ = bDoorOpening ? DoorOpenZ : DoorClosedZ;

	if (FMath::IsNearlyEqual(DoorMesh->GetRelativeLocation().Z, TargetZ, 0.01f))
	{
		bDoorMoving = false;
		SetActorTickEnabled(false);
		HandleDoorReachedTarget();
		return;
	}

	bDoorMoving = true;
	SetActorTickEnabled(true);
}

void AACD_PneumaticTube::HandleArrivalDelayElapsed()
{
	if (Operation != ETubeOperation::WaitingForArrival)
	{
		return;
	}

	if (IsValid(TransportedItem))
	{
		TransportedItem->SetActorHiddenInGame(false);
	}

	Operation = ETubeOperation::OpeningForArrival;
	SetDoorOpen(true);
}

void AACD_PneumaticTube::HandleDepartureDelayElapsed()
{
	if (Operation != ETubeOperation::WaitingForDeparture)
	{
		return;
	}

	Operation = ETubeOperation::None;
	// Очищаем ссылку до Broadcast: обработчик может сразу запустить доставку следующего предмета.
	TransportedItem = nullptr;
	OnDepartureCompleted.Broadcast();
}

void AACD_PneumaticTube::HandleDoorReachedTarget()
{
	if (bDoorOpening && Operation == ETubeOperation::OpeningForArrival)
	{
		Operation = ETubeOperation::None;
		OnArrivalCompleted.Broadcast();
		return;
	}

	if (!bDoorOpening && Operation == ETubeOperation::ClosingForDeparture)
	{
		Operation = ETubeOperation::WaitingForDeparture;

		if (IsValid(TransportedItem))
		{
			TransportedItem->SetActorHiddenInGame(true);
		}

		if (DepartureDelay <= 0.0f)
		{
			HandleDepartureDelayElapsed();
			return;
		}

		GetWorldTimerManager().SetTimer(
			DepartureTimer,
			this,
			&AACD_PneumaticTube::HandleDepartureDelayElapsed,
			DepartureDelay,
			false);
	}
}

