// Ketuoso Games

#include "Game/Anomalies/ACD_AnomalyReactionComponent.h"
#include "Engine/DataTable.h"
#include "Game/Anomalies/ACD_AnomalyBehaviorBase.h"

UACD_AnomalyReactionComponent::UACD_AnomalyReactionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UACD_AnomalyReactionComponent::TickComponent(
	float DeltaTime,
	ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	for (UACD_AnomalyBehaviorBase* Behavior : BehaviorInstances)
	{
		if (Behavior && Behavior->RequiresTick())
		{
			Behavior->OnTick(DeltaTime);
		}
	}
}

void UACD_AnomalyReactionComponent::InitializeFromItemData(
	const FACD_AnomalyData& NewItemDefinition,
	UDataTable* NewAnomalyDefinitions)
{
	SetComponentTickEnabled(false);
	BehaviorInstances.Empty();
	ItemDefinition = NewItemDefinition;

	RuntimeState = FACD_AnomalyRuntimeState();
	RuntimeState.CurrentMassGrams = ItemDefinition.BaseMassGrams;
	RuntimeState.CurrentPropertyIDs = ItemDefinition.PropertyIDs;
	RuntimeState.ActiveAnomalyIDs = ItemDefinition.AnomalyIDs;
	RuntimeState.Values = ItemDefinition.InitialRuntimeValues;

	CreateBehaviors(NewAnomalyDefinitions);
	NotifyStateChanged();
}

void UACD_AnomalyReactionComponent::CreateBehaviors(UDataTable* AnomalyDefinitions)
{
	if (!AnomalyDefinitions)
	{
		if (RuntimeState.ActiveAnomalyIDs.Num() > 0)
		{
			UE_LOG(LogTemp, Warning, TEXT("%s has anomaly IDs, but AnomalyDefinitions is not assigned."), *GetNameSafe(GetOwner()));
		}
		return;
	}

	bool bHasTickingBehavior = false;

	for (const FName AnomalyID : RuntimeState.ActiveAnomalyIDs)
	{
		if (AnomalyID.IsNone())
		{
			continue;
		}

		const FString ContextString = FString::Printf(TEXT("%s anomaly definition"), *AnomalyID.ToString());
		const FACD_AnomalyDefinition* Definition =
			AnomalyDefinitions->FindRow<FACD_AnomalyDefinition>(AnomalyID, ContextString, false);

		if (!Definition)
		{
			UE_LOG(LogTemp, Warning, TEXT("Anomaly definition '%s' was not found for %s."), *AnomalyID.ToString(), *GetNameSafe(GetOwner()));
			continue;
		}

		if (!Definition->BehaviorClass || Definition->BehaviorClass->HasAnyClassFlags(CLASS_Abstract))
		{
			UE_LOG(LogTemp, Warning, TEXT("Anomaly '%s' has no valid concrete BehaviorClass."), *AnomalyID.ToString());
			continue;
		}

		UACD_AnomalyBehaviorBase* Behavior =
			NewObject<UACD_AnomalyBehaviorBase>(this, Definition->BehaviorClass);
		if (!Behavior)
		{
			continue;
		}

		BehaviorInstances.Add(Behavior);
		Behavior->Initialize(this, ItemDefinition, *Definition);
		bHasTickingBehavior |= Behavior->RequiresTick();
	}

	SetComponentTickEnabled(bHasTickingBehavior);
}

void UACD_AnomalyReactionComponent::ApplyStimulus(FName StimulusID, float Value, AActor* SourceActor)
{
	if (StimulusID.IsNone())
	{
		return;
	}

	for (UACD_AnomalyBehaviorBase* Behavior : BehaviorInstances)
	{
		if (Behavior)
		{
			Behavior->OnStimulus(StimulusID, Value, SourceActor);
		}
	}
}

float UACD_AnomalyReactionComponent::Measure(FName MeasurementID, float BaselineValue, AActor* Instrument)
{
	float CurrentValue = BaselineValue;

	if (MeasurementID.IsNone())
	{
		return CurrentValue;
	}

	for (UACD_AnomalyBehaviorBase* Behavior : BehaviorInstances)
	{
		if (Behavior)
		{
			CurrentValue = Behavior->OnMeasure(MeasurementID, CurrentValue, Instrument);
		}
	}

	return CurrentValue;
}

void UACD_AnomalyReactionComponent::SetRuntimeValue(FName ValueID, float NewValue)
{
	if (ValueID.IsNone())
	{
		return;
	}

	const float* PreviousValue = RuntimeState.Values.Find(ValueID);
	if (PreviousValue && FMath::IsNearlyEqual(*PreviousValue, NewValue))
	{
		return;
	}

	RuntimeState.Values.Add(ValueID, NewValue);
	NotifyStateChanged();
}

float UACD_AnomalyReactionComponent::GetRuntimeValue(FName ValueID, float DefaultValue) const
{
	const float* Value = RuntimeState.Values.Find(ValueID);
	return Value ? *Value : DefaultValue;
}

void UACD_AnomalyReactionComponent::SetRuntimeFlag(FName FlagID, bool bNewValue)
{
	if (FlagID.IsNone())
	{
		return;
	}

	const bool* PreviousValue = RuntimeState.Flags.Find(FlagID);
	if (PreviousValue && *PreviousValue == bNewValue)
	{
		return;
	}

	RuntimeState.Flags.Add(FlagID, bNewValue);
	NotifyStateChanged();
}

bool UACD_AnomalyReactionComponent::GetRuntimeFlag(FName FlagID, bool bDefaultValue) const
{
	const bool* Value = RuntimeState.Flags.Find(FlagID);
	return Value ? *Value : bDefaultValue;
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
	}
}

bool UACD_AnomalyReactionComponent::HasProperty(FName PropertyID) const
{
	return RuntimeState.CurrentPropertyIDs.Contains(PropertyID);
}

void UACD_AnomalyReactionComponent::NotifyStateChanged()
{
	OnRuntimeStateChanged.Broadcast(RuntimeState);
}
