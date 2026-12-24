// Ketuoso Games

#include "Game/Items/ACD_ItemBase.h"
#include "Components/StaticMeshComponent.h"
#include "Game/Anomalies/ACD_AnomalyReactionComponent.h"

AACD_ItemBase::AACD_ItemBase()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMesh"));
	ItemMesh->SetupAttachment(SceneRoot);

	AnomalyReactionComponent = CreateDefaultSubobject<UACD_AnomalyReactionComponent>(TEXT("AnomalyReactionComponent"));
}

void AACD_ItemBase::SetItemData(const FACD_AnomalyData& NewItemData)
{
	ItemData = NewItemData;

	if (ItemMesh)
	{
		ItemMesh->SetStaticMesh(ItemData.Mesh);
		ItemMesh->SetRelativeLocation(ItemData.MeshOffset);
		ItemMesh->SetRelativeRotation(ItemData.MeshRotation);
		ItemMesh->SetRelativeScale3D(ItemData.MeshScale);
	}

	if (AnomalyReactionComponent)
	{
		AnomalyReactionComponent->InitializeFromItemData(ItemData, AnomalyDefinitions);
	}
}

void AACD_ItemBase::SetInspectorProfile(const FACD_InspectorProfile& NewInspectorProfile)
{
	InspectorProfile = NewInspectorProfile;
}

void AACD_ItemBase::SetIncomingReportData(const FACD_IncomingReportData& NewReportData)
{
	IncomingReportData = NewReportData;
}

FACD_AnomalyRuntimeState AACD_ItemBase::GetRuntimeState() const
{
	return AnomalyReactionComponent
		? AnomalyReactionComponent->GetRuntimeState()
		: FACD_AnomalyRuntimeState();
}

void AACD_ItemBase::ApplyAnomalyStimulus(FName StimulusID, float Value, AActor* SourceActor)
{
	if (AnomalyReactionComponent)
	{
		AnomalyReactionComponent->ApplyStimulus(StimulusID, Value, SourceActor);
	}
}

float AACD_ItemBase::MeasureAnomaly(FName MeasurementID, float BaselineValue, AActor* Instrument)
{
	return AnomalyReactionComponent
		? AnomalyReactionComponent->Measure(MeasurementID, BaselineValue, Instrument)
		: BaselineValue;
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
