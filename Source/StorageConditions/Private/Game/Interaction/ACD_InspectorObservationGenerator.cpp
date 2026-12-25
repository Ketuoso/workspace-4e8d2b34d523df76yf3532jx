// Ketuoso Games

#include "Game/Interaction/ACD_InspectorObservationGenerator.h"

void UACD_InspectorObservationGenerator::GenerateObservations(
	const FACD_AnomalyData& ItemData,
	const FACD_InspectorObservationSettings& Settings,
	FGameplayTagContainer& OutDocumentedPropertyTags,
	FGameplayTagContainer& OutDocumentedAnomalyTags)
{
	OutDocumentedPropertyTags = ItemData.PropertyTags;
	OutDocumentedAnomalyTags = FGameplayTagContainer();

	const float CompletePropertiesChance = FMath::Clamp(Settings.CompletePropertiesChance, 0.0f, 1.0f);
	const float FalsePropertyChance = FMath::Clamp(Settings.FalsePropertyChance, 0.0f, 1.0f);
	const float ActualOrNoneChance = FMath::Clamp(Settings.ActualOrNoneChance, 0.0f, 1.0f);
	const float CorrectAnomalyChance = FMath::Clamp(Settings.CorrectAnomalyChance, 0.0f, 1.0f);

	// Неполный список: сохраняем случайное подмножество фактических свойств.
	const TArray<FGameplayTag> ActualProperties = GetTagArray(ItemData.PropertyTags);
	if (ActualProperties.Num() > 0 && FMath::FRand() > CompletePropertiesChance)
	{
		TArray<FGameplayTag> RemainingProperties = ActualProperties;
		const int32 KeptPropertyCount = FMath::RandRange(0, ActualProperties.Num() - 1);
		OutDocumentedPropertyTags = FGameplayTagContainer();

		for (int32 Index = 0; Index < KeptPropertyCount; ++Index)
		{
			const int32 SelectedIndex = FMath::RandRange(0, RemainingProperties.Num() - 1);
			OutDocumentedPropertyTags.AddTag(RemainingProperties[SelectedIndex]);
			RemainingProperties.RemoveAtSwap(SelectedIndex);
		}
	}

	// Ложное свойство выбирается только вне фактического набора. Оно может
	// противоречить аномалии: документ фиксирует ошибочное наблюдение.
	if (FMath::FRand() < FalsePropertyChance)
	{
		AddRandomTag(
			OutDocumentedPropertyTags,
			GetFalseCandidates(ItemData.AvailablePropertyTags, ItemData.PropertyTags));
	}

	if (FMath::FRand() < ActualOrNoneChance)
	{
		const TArray<FGameplayTag> ActualAnomalies = GetTagArray(ItemData.AnomalyTags);
		if (!ActualAnomalies.IsEmpty() && FMath::FRand() < CorrectAnomalyChance)
		{
			OutDocumentedAnomalyTags = ItemData.AnomalyTags;
		}
		return;
	}

	// Редкая ошибка: заявлена другая аномалия из доступных этому предмету.
	AddRandomTag(
		OutDocumentedAnomalyTags,
		GetFalseCandidates(ItemData.AvailableAnomalyTags, ItemData.AnomalyTags));
}

TArray<FGameplayTag> UACD_InspectorObservationGenerator::GetTagArray(const FGameplayTagContainer& Container)
{
	TArray<FGameplayTag> Result;
	Container.GetGameplayTagArray(Result);
	return Result;
}

TArray<FGameplayTag> UACD_InspectorObservationGenerator::GetFalseCandidates(
	const FGameplayTagContainer& AvailableTags,
	const FGameplayTagContainer& ActualTags)
{
	TArray<FGameplayTag> Result;
	for (const FGameplayTag& Tag : GetTagArray(AvailableTags))
	{
		if (Tag.IsValid() && !ActualTags.HasTag(Tag))
		{
			Result.AddUnique(Tag);
		}
	}
	return Result;
}

void UACD_InspectorObservationGenerator::AddRandomTag(
	FGameplayTagContainer& Destination,
	const TArray<FGameplayTag>& Candidates)
{
	if (!Candidates.IsEmpty())
	{
		Destination.AddTag(Candidates[FMath::RandRange(0, Candidates.Num() - 1)]);
	}
}
