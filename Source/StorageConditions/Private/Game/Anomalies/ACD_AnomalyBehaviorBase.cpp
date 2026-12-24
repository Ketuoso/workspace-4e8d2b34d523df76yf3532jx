// Ketuoso Games

#include "Game/Anomalies/ACD_AnomalyBehaviorBase.h"

void UACD_AnomalyBehaviorBase::Initialize(
	UACD_AnomalyReactionComponent* InReactionComponent,
	const FACD_AnomalyData& InItemData,
	const FACD_AnomalyDefinition& InDefinition)
{
	ReactionComponent = InReactionComponent;
	ItemData = InItemData;
	Definition = InDefinition;
	OnInitialize();
}

float UACD_AnomalyBehaviorBase::GetParameter(FName ParameterID, float DefaultValue) const
{
	const float* Value = Definition.Parameters.Find(ParameterID);
	return Value ? *Value : DefaultValue;
}

void UACD_AnomalyBehaviorBase::OnStimulus_Implementation(FName, float, AActor*)
{
}

float UACD_AnomalyBehaviorBase::OnMeasure_Implementation(FName, float CurrentValue, AActor*)
{
	return CurrentValue;
}

void UACD_AnomalyBehaviorBase::OnTick_Implementation(float)
{
}
