// Ketuoso Games


#include "Game/Items/ACD_ItemBase.h"
#include "Components/StaticMeshComponent.h"

AACD_ItemBase::AACD_ItemBase()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMesh"));
	ItemMesh->SetupAttachment(SceneRoot);
}

void AACD_ItemBase::SetItemData(const FACD_AnomalyData& NewItemData)
{
	ItemData = NewItemData;

	if (!ItemMesh)
	{
		return;
	}

	ItemMesh->SetStaticMesh(ItemData.Mesh);
	ItemMesh->SetRelativeLocation(ItemData.MeshOffset);
	ItemMesh->SetRelativeRotation(ItemData.MeshRotation);
	ItemMesh->SetRelativeScale3D(ItemData.MeshScale);
}

void AACD_ItemBase::SetInspectorProfile(const FACD_InspectorProfile& NewInspectorProfile)
{
	InspectorProfile = NewInspectorProfile;
}

void AACD_ItemBase::SetIncomingReportData(const FACD_IncomingReportData& NewReportData)
{
	IncomingReportData = NewReportData;
}

void AACD_ItemBase::RotateItem(FVector2D ActionValue)
{
	const FRotator DeltaRotation(ActionValue.Y * RotationSensitivity, ActionValue.X * RotationSensitivity, 0.0);
	AddActorWorldRotation(DeltaRotation);
}

void AACD_ItemBase::MoveItemToLocation_Implementation(FVector TargetLocation, FRotator TargetRotation)
{
	SetActorLocationAndRotation(TargetLocation, TargetRotation, false, nullptr, ETeleportType::TeleportPhysics);
}



