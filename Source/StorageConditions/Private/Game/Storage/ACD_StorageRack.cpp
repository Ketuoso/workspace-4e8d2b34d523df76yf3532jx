// Ketuoso Games

#include "Game/Storage/ACD_StorageRack.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Game/Core/Interface/ACD_Interactable.h"
#include "Game/Items/ACD_ItemBase.h"
#include "UObject/ConstructorHelpers.h"

AACD_StorageRack::AACD_StorageRack()
{
	PrimaryActorTick.bCanEverTick = false;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
	RackMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RackMesh"));
	RackMesh->SetupAttachment(SceneRoot);
	RackMesh->SetRelativeScale3D(FVector(2.0, 0.4, 1.8));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeAsset.Succeeded())
	{
		RackMesh->SetStaticMesh(CubeAsset.Object);
	}
}

void AACD_StorageRack::BeginPlay()
{
	Super::BeginPlay();
	SlotOccupants.SetNum(GetSlotCount());
}

bool AACD_StorageRack::IsSlotAvailable(int32 SlotIndex) const
{
	return SlotOccupants.IsValidIndex(SlotIndex) && !IsValid(SlotOccupants[SlotIndex]);
}

TArray<int32> AACD_StorageRack::GetAvailableSlotIndices() const
{
	TArray<int32> Result;
	for (int32 Index = 0; Index < SlotOccupants.Num(); ++Index)
	{
		if (!IsValid(SlotOccupants[Index]))
		{
			Result.Add(Index);
		}
	}
	return Result;
}

FTransform AACD_StorageRack::GetSlotTransform(int32 SlotIndex) const
{
	if (SlotIndex < 0 || SlotIndex >= GetSlotCount() || Columns <= 0)
	{
		return GetActorTransform();
	}
	const int32 Column = SlotIndex % Columns;
	const int32 Row = SlotIndex / Columns;
	const FVector LocalLocation = FirstSlotOffset + FVector(Column * SlotSpacing.X, 0.0, Row * SlotSpacing.Z);
	const FVector WorldLocation = GetActorTransform().TransformPosition(LocalLocation);
	const FRotator WorldRotation = (GetActorQuat() * ItemRotation.Quaternion()).Rotator();
	return FTransform(WorldRotation, WorldLocation);
}

bool AACD_StorageRack::PlaceItem(AACD_ItemBase* Item, int32 SlotIndex)
{
	if (!IsValid(Item) || !IsSlotAvailable(SlotIndex))
	{
		return false;
	}

	const FTransform SlotTransform = GetSlotTransform(SlotIndex);
	Item->SetActorRotation(SlotTransform.GetRotation().Rotator(), ETeleportType::TeleportPhysics);
	FVector TargetLocation = SlotTransform.GetLocation();
	const FBox ItemBounds = Item->GetItemMeshBounds();
	if (ItemBounds.IsValid)
	{
		TargetLocation += Item->GetActorLocation() - ItemBounds.GetCenter();
	}
	IACD_Interactable::Execute_MoveItemToLocation(Item, TargetLocation, SlotTransform.GetRotation().Rotator());
	SlotOccupants[SlotIndex] = Item;
	return true;
}

FText AACD_StorageRack::GetRackDisplayName() const
{
	return RackDisplayName.IsEmpty() ? FText::FromString(GetName()) : RackDisplayName;
}

TArray<AACD_ItemBase*> AACD_StorageRack::GetStoredItems() const
{
	TArray<AACD_ItemBase*> Result;
	for (const TObjectPtr<AACD_ItemBase>& Item : SlotOccupants)
	{
		if (IsValid(Item)) Result.Add(Item.Get());
	}
	return Result;
}

AACD_ItemBase* AACD_StorageRack::GetStoredItemInSlot(int32 SlotIndex) const
{
	return SlotOccupants.IsValidIndex(SlotIndex) ? SlotOccupants[SlotIndex].Get() : nullptr;
}

void AACD_StorageRack::ClearStoredItems()
{
	for (TObjectPtr<AACD_ItemBase>& Item : SlotOccupants)
	{
		if (IsValid(Item)) Item->Destroy();
		Item = nullptr;
	}
}
