// Ketuoso Games

#include "Game/Items/ACD_ItemGenerator.h"
#include "Engine/DataTable.h"

bool UACD_ItemGenerator::GenerateItemData(
	const FACD_AnomalyData& ItemTemplate,
	const UDataTable* AnomalyDefinitions,
	FACD_AnomalyData& OutItemData)
{
	OutItemData = ItemTemplate;
	OutItemData.AnomalyTags = FGameplayTagContainer();
	OutItemData.PropertyTags = FGameplayTagContainer();

	TArray<FGameplayTag> AvailableAnomalies = GetUniqueTags(ItemTemplate.AvailableAnomalyTags);
	if (!AvailableAnomalies.IsEmpty() && !AnomalyDefinitions)
	{
		UE_LOG(LogTemp, Error, TEXT("Item '%s': AnomalyDefinitions is required for anomaly generation."), *ItemTemplate.ItemID.ToString());
		return false;
	}

	// Индексируем строки по AnomalyTag, чтобы Row Name мог быть любым.
	TMap<FGameplayTag, const FACD_AnomalyDefinition*> DefinitionsByTag;
	if (AnomalyDefinitions)
	{
		const TArray<FName> RowNames = AnomalyDefinitions->GetRowNames();
		for (const FName& RowName : RowNames)
		{
			const FACD_AnomalyDefinition* Definition =
				AnomalyDefinitions->FindRow<FACD_AnomalyDefinition>(
					RowName,
					TEXT("UACD_ItemGenerator::GenerateItemData"),
					false);
			if (!Definition)
			{
				continue;
			}

			if (!Definition->AnomalyTag.IsValid())
			{
				UE_LOG(LogTemp, Warning, TEXT("Anomaly definition row '%s' has no valid AnomalyTag."), *RowName.ToString());
				continue;
			}

			if (DefinitionsByTag.Contains(Definition->AnomalyTag))
			{
				UE_LOG(LogTemp, Warning, TEXT("Anomaly tag '%s' is assigned to more than one definition row. Row '%s' is ignored."), *Definition->AnomalyTag.ToString(), *RowName.ToString());
				continue;
			}

			DefinitionsByTag.Add(Definition->AnomalyTag, Definition);
		}
	}

	// Неизвестные аномалии исключаются до выбора количества, чтобы генератор
	// не создавал экземпляр с отсутствующим определением.
	for (int32 Index = AvailableAnomalies.Num() - 1; Index >= 0; --Index)
	{
		const FGameplayTag& AnomalyTag = AvailableAnomalies[Index];
		if (!DefinitionsByTag.Contains(AnomalyTag))
		{
			UE_LOG(LogTemp, Warning, TEXT("Item '%s': anomaly definition for tag '%s' was not found."), *ItemTemplate.ItemID.ToString(), *AnomalyTag.ToString());
			AvailableAnomalies.RemoveAtSwap(Index);
		}
	}

	const int32 AnomalyCount = GetRandomCount(
		ItemTemplate.MinAnomalyCount,
		ItemTemplate.MaxAnomalyCount,
		AvailableAnomalies.Num());
	if (AnomalyCount < 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Item '%s': not enough valid anomalies to satisfy MinAnomalyCount."), *ItemTemplate.ItemID.ToString());
		return false;
	}

	const TArray<FGameplayTag> SelectedAnomalies = SelectRandomTags(AvailableAnomalies, AnomalyCount);
	for (const FGameplayTag& AnomalyTag : SelectedAnomalies)
	{
		OutItemData.AnomalyTags.AddTag(AnomalyTag);
	}

	TArray<FGameplayTag> CompatibleProperties = GetUniqueTags(ItemTemplate.AvailablePropertyTags);

	// При нескольких аномалиях остаётся пересечение их списков:
	// свойство должно быть совместимо с каждой выбранной аномалией.
	for (const FGameplayTag& AnomalyTag : SelectedAnomalies)
	{
		const FACD_AnomalyDefinition* Definition = DefinitionsByTag.FindRef(AnomalyTag);
		if (!Definition)
		{
			return false;
		}

		CompatibleProperties.RemoveAll([Definition](const FGameplayTag& PropertyTag)
		{
			return !Definition->CompatiblePropertyTags.HasTag(PropertyTag);
		});
	}

	const int32 PropertyCount = GetRandomCount(
		ItemTemplate.MinPropertyCount,
		ItemTemplate.MaxPropertyCount,
		CompatibleProperties.Num());
	if (PropertyCount < 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Item '%s': selected anomalies leave too few compatible properties."), *ItemTemplate.ItemID.ToString());
		return false;
	}

	const TArray<FGameplayTag> SelectedProperties = SelectRandomTags(CompatibleProperties, PropertyCount);
	for (const FGameplayTag& PropertyTag : SelectedProperties)
	{
		OutItemData.PropertyTags.AddTag(PropertyTag);
	}

	return true;
}

int32 UACD_ItemGenerator::GetRandomCount(int32 MinCount, int32 MaxCount, int32 AvailableCount)
{
	const int32 ClampedMin = FMath::Max(0, MinCount);
	const int32 ClampedMax = FMath::Max(ClampedMin, MaxCount);

	if (ClampedMin > AvailableCount)
	{
		return -1;
	}

	return FMath::RandRange(ClampedMin, FMath::Min(ClampedMax, AvailableCount));
}

TArray<FGameplayTag> UACD_ItemGenerator::SelectRandomTags(const TArray<FGameplayTag>& AvailableTags, int32 Count)
{
	TArray<FGameplayTag> RemainingTags = AvailableTags;
	TArray<FGameplayTag> SelectedTags;
	SelectedTags.Reserve(Count);

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const int32 SelectedIndex = FMath::RandRange(0, RemainingTags.Num() - 1);
		SelectedTags.Add(RemainingTags[SelectedIndex]);
		RemainingTags.RemoveAtSwap(SelectedIndex);
	}

	return SelectedTags;
}

TArray<FGameplayTag> UACD_ItemGenerator::GetUniqueTags(const FGameplayTagContainer& SourceTags)
{
	TArray<FGameplayTag> SourceArray;
	SourceTags.GetGameplayTagArray(SourceArray);

	TArray<FGameplayTag> Result;
	TSet<FGameplayTag> SeenTags;

	for (const FGameplayTag& Tag : SourceArray)
	{
		if (Tag.IsValid() && !SeenTags.Contains(Tag))
		{
			SeenTags.Add(Tag);
			Result.Add(Tag);
		}
	}

	return Result;
}
