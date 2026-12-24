// Ketuoso Games

#include "Game/Anomalies/ACD_AnomalyReactionComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

UACD_AnomalyReactionComponent::UACD_AnomalyReactionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UACD_AnomalyReactionComponent::BeginPlay()
{
	Super::BeginPlay();
	bComponentBeganPlay = true;
	UpdateSelfCleaningTimer();
}

void UACD_AnomalyReactionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetTimerManager().ClearTimer(SelfCleaningTimer);
	bComponentBeganPlay = false;
	Super::EndPlay(EndPlayReason);
}

void UACD_AnomalyReactionComponent::InitializeFromItemData(const FACD_AnomalyData& NewItemDefinition)
{
	GetWorld()->GetTimerManager().ClearTimer(SelfCleaningTimer);
	ItemDefinition = NewItemDefinition;

	if (UStaticMeshComponent* Mesh = GetOwner() ? GetOwner()->GetComponentByClass<UStaticMeshComponent>() : nullptr)
	{
		FallbackBaseMaterial = Mesh->GetMaterial(0);
	}

	RuntimeState = FACD_AnomalyRuntimeState();
	RuntimeState.CurrentMassGrams = ItemDefinition.BaseMassGrams;
	RuntimeState.CurrentPropertyIDs = ItemDefinition.PropertyIDs;
	RuntimeState.ActiveAnomalyIDs = ItemDefinition.AnomalyIDs;

	NotifyStateChanged();
	UpdateSelfCleaningTimer();
}

void UACD_AnomalyReactionComponent::ApplyHeat(float NewTemperatureCelsius)
{
	RuntimeState.TemperatureCelsius = NewTemperatureCelsius;
	RuntimeState.bIsHeated = NewTemperatureCelsius >= ItemDefinition.WaterProductionTemperatureCelsius;

	if (RuntimeState.bIsHeated
		&& RuntimeState.ActiveAnomalyIDs.Contains(ProducesWaterWhenHeatedAnomalyID)
		&& !RuntimeState.bIsWet)
	{
		RuntimeState.bIsWet = true;
		OnWaterProduced.Broadcast();
	}

	NotifyStateChanged();
}

void UACD_AnomalyReactionComponent::SetWet(bool bNewWet)
{
	if (RuntimeState.bIsWet == bNewWet)
	{
		return;
	}

	RuntimeState.bIsWet = bNewWet;
	NotifyStateChanged();
}

void UACD_AnomalyReactionComponent::AddProperty(FName PropertyID)
{
	if (PropertyID.IsNone() || RuntimeState.CurrentPropertyIDs.Contains(PropertyID))
	{
		return;
	}

	RuntimeState.CurrentPropertyIDs.Add(PropertyID);
	NotifyStateChanged();
}

void UACD_AnomalyReactionComponent::RemoveProperty(FName PropertyID)
{
	if (RuntimeState.CurrentPropertyIDs.Remove(PropertyID) > 0)
	{
		NotifyStateChanged();
		UpdateSelfCleaningTimer();
	}
}

bool UACD_AnomalyReactionComponent::HasProperty(FName PropertyID) const
{
	return RuntimeState.CurrentPropertyIDs.Contains(PropertyID);
}

void UACD_AnomalyReactionComponent::RefreshVisuals()
{
	UStaticMeshComponent* Mesh = GetOwner() ? GetOwner()->GetComponentByClass<UStaticMeshComponent>() : nullptr;
	if (!Mesh)
	{
		return;
	}

	UMaterialInterface* MaterialToApply = ItemDefinition.BaseMaterial
		? ItemDefinition.BaseMaterial.Get()
		: FallbackBaseMaterial.Get();

	if (RuntimeState.CurrentPropertyIDs.Contains(WornPropertyID) && ItemDefinition.WornMaterial)
	{
		MaterialToApply = ItemDefinition.WornMaterial;
	}

	if (RuntimeState.CurrentPropertyIDs.Contains(RustPropertyID) && ItemDefinition.RustedMaterial)
	{
		MaterialToApply = ItemDefinition.RustedMaterial;
	}

	for (const FACD_PropertyVisualOverride& Override : ItemDefinition.VisualOverrides)
	{
		if (Override.Material && RuntimeState.CurrentPropertyIDs.Contains(Override.PropertyID))
		{
			MaterialToApply = Override.Material;
		}
	}

	if (RuntimeState.bIsWet && ItemDefinition.WetMaterial)
	{
		MaterialToApply = ItemDefinition.WetMaterial;
	}

	if (MaterialToApply)
	{
		Mesh->SetMaterial(0, MaterialToApply);
	}
}

void UACD_AnomalyReactionComponent::NotifyStateChanged()
{
	RefreshVisuals();
	OnRuntimeStateChanged.Broadcast(RuntimeState);
}

void UACD_AnomalyReactionComponent::UpdateSelfCleaningTimer()
{
	GetWorld()->GetTimerManager().ClearTimer(SelfCleaningTimer);

	if (!bComponentBeganPlay
		|| !bEnableSelfCleaningTimer
		|| !RuntimeState.ActiveAnomalyIDs.Contains(SelfCleaningAnomalyID)
		|| !HasCleaningTargets()
		|| ItemDefinition.SelfCleaningIntervalSeconds <= 0.0f)
	{
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(
		SelfCleaningTimer,
		this,
		&UACD_AnomalyReactionComponent::HandleSelfCleaningInterval,
		ItemDefinition.SelfCleaningIntervalSeconds,
		true);
}

void UACD_AnomalyReactionComponent::HandleSelfCleaningInterval()
{
	if (!RuntimeState.ActiveAnomalyIDs.Contains(SelfCleaningAnomalyID) || !HasCleaningTargets())
	{
		UpdateSelfCleaningTimer();
		return;
	}

	RuntimeState.CurrentPropertyIDs.Remove(RustPropertyID);
	RuntimeState.CurrentPropertyIDs.Remove(DirtPropertyID);
	NotifyStateChanged();
	UpdateSelfCleaningTimer();
}

bool UACD_AnomalyReactionComponent::HasCleaningTargets() const
{
	return RuntimeState.CurrentPropertyIDs.Contains(RustPropertyID)
		|| RuntimeState.CurrentPropertyIDs.Contains(DirtPropertyID);
}
