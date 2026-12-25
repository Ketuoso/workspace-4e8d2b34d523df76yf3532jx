// Ketuoso Games

#include "Game/Items/ACD_ItemGenerator.h"
#include "Engine/DataTable.h"

bool UACD_ItemGenerator::GenerateItemData(
	const FACD_AnomalyData& ItemTemplate,
	const UDataTable* AnomalyDefinitions,
	const UDataTable* PropertyDefinitions,
	FACD_AnomalyData& OutItemData)
{
	OutItemData = ItemTemplate;
	OutItemData.AnomalyTags = FGameplayTagContainer();
	OutItemData.PropertyTags = FGameplayTagContainer();
	OutItemData.ActualMassGrams = FMath::Max(0.0f, ItemTemplate.BaseMassGrams);

	TArray<FGameplayTag> AvailableAnomalies = GetUniqueTags(ItemTemplate.AvailableAnomalyTags);
	if (!AvailableAnomalies.IsEmpty() && !AnomalyDefinitions)
	{
		UE_LOG(LogTemp, Error, TEXT("Item '%s': AnomalyDefinitions is required for anomaly generation."), *ItemTemplate.ItemID.ToString());
		return false;
	}

	TMap<FGameplayTag, const FACD_AnomalyDefinition*> DefinitionsByTag;
	if (AnomalyDefinitions)
	{
		const TArray<FName> RowNames = AnomalyDefinitions->GetRowNames();
		for (const FName& RowName : RowNames)
		{
			const FACD_AnomalyDefinition* Definition = AnomalyDefinitions->FindRow<FACD_AnomalyDefinition>(
				RowName, TEXT("UACD_ItemGenerator::GenerateItemData"), false);
			if (!Definition || !Definition->AnomalyTag.IsValid())
			{
				continue;
			}
			if (!DefinitionsByTag.Contains(Definition->AnomalyTag))
			{
				DefinitionsByTag.Add(Definition->AnomalyTag, Definition);
			}
		}
	}

	for (int32 Index = AvailableAnomalies.Num() - 1; Index >= 0; --Index)
	{
		const FGameplayTag& AnomalyTag = AvailableAnomalies[Index];
		if (!DefinitionsByTag.Contains(AnomalyTag))
		{
			UE_LOG(LogTemp, Warning, TEXT("Item '%s': anomaly definition for tag '%s' was not found."), *ItemTemplate.ItemID.ToString(), *AnomalyTag.ToString());
			AvailableAnomalies.RemoveAtSwap(Index);
		}
	}

	const int32 AnomalyCount = GetRandomCount(ItemTemplate.MinAnomalyCount, ItemTemplate.MaxAnomalyCount, AvailableAnomalies.Num());
	if (AnomalyCount < 0)
	{
		return false;
	}

	const TArray<FGameplayTag> SelectedAnomalies = SelectRandomTags(AvailableAnomalies, AnomalyCount);
	for (const FGameplayTag& AnomalyTag : SelectedAnomalies)
	{
		OutItemData.AnomalyTags.AddTag(AnomalyTag);
		if (const FACD_AnomalyDefinition* Definition = DefinitionsByTag.FindRef(AnomalyTag))
		{
			OutItemData.ActualMassGrams *= GetRandomMultiplier(Definition->MassMultiplierRange);
		}
	}

	TArray<FGameplayTag> CompatibleProperties = GetUniqueTags(ItemTemplate.AvailablePropertyTags);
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

	const int32 PropertyCount = GetRandomCount(ItemTemplate.MinPropertyCount, ItemTemplate.MaxPropertyCount, CompatibleProperties.Num());
	if (PropertyCount < 0)
	{
		return false;
	}

	TMap<FGameplayTag, const FACD_PropertyDefinition*> PropertyDefinitionsByTag;
	if (PropertyDefinitions)
	{
		const TArray<FName> RowNames = PropertyDefinitions->GetRowNames();
		for (const FName& RowName : RowNames)
		{
			const FACD_PropertyDefinition* Definition = PropertyDefinitions->FindRow<FACD_PropertyDefinition>(
				RowName, TEXT("UACD_ItemGenerator property definitions"), false);
			if (Definition && Definition->PropertyTag.IsValid() && !PropertyDefinitionsByTag.Contains(Definition->PropertyTag))
			{
				PropertyDefinitionsByTag.Add(Definition->PropertyTag, Definition);
			}
		}
	}

	const TArray<FGameplayTag> SelectedProperties = SelectRandomTags(CompatibleProperties, PropertyCount);
	for (const FGameplayTag& PropertyTag : SelectedProperties)
	{
		OutItemData.PropertyTags.AddTag(PropertyTag);
		if (const FACD_PropertyDefinition* Definition = PropertyDefinitionsByTag.FindRef(PropertyTag))
		{
			OutItemData.ActualMassGrams *= GetRandomMultiplier(Definition->MassMultiplierRange);
		}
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

float UACD_ItemGenerator::GetRandomMultiplier(FVector2D Range)
{
	const float Min = FMath::Max(0.0f, FMath::Min(Range.X, Range.Y));
	const float Max = FMath::Max(Min, FMath::Max(Range.X, Range.Y));
	return FMath::FRandRange(Min, Max);
}
