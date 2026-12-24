// Ketuoso Games

#include "Game/Items/ACD_ItemGenerator.h"
#include "Engine/DataTable.h"

bool UACD_ItemGenerator::GenerateItemData(
	const FACD_AnomalyData& ItemTemplate,
	const UDataTable* AnomalyDefinitions,
	FACD_AnomalyData& OutItemData)
{
	OutItemData = ItemTemplate;
	OutItemData.AnomalyIDs.Reset();
	OutItemData.PropertyIDs.Reset();

	TArray<FName> AvailableAnomalies = GetUniqueIDs(ItemTemplate.AvailableAnomalyIDs);
	if (!AvailableAnomalies.IsEmpty() && !AnomalyDefinitions)
	{
		UE_LOG(LogTemp, Error, TEXT("Item '%s': AnomalyDefinitions is required for anomaly generation."), *ItemTemplate.ItemID.ToString());
		return false;
	}

	// Неизвестные аномалии исключаются до выбора количества, чтобы генератор
	// не создавал экземпляр с отсутствующим определением.
	for (int32 Index = AvailableAnomalies.Num() - 1; Index >= 0; --Index)
	{
		const FName AnomalyID = AvailableAnomalies[Index];
		const FString Context = FString::Printf(TEXT("Item '%s' anomaly validation"), *ItemTemplate.ItemID.ToString());
		if (!AnomalyDefinitions->FindRow<FACD_AnomalyDefinition>(AnomalyID, Context, false))
		{
			UE_LOG(LogTemp, Warning, TEXT("Item '%s': anomaly definition '%s' was not found."), *ItemTemplate.ItemID.ToString(), *AnomalyID.ToString());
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

	OutItemData.AnomalyIDs = SelectRandomIDs(AvailableAnomalies, AnomalyCount);

	TArray<FName> CompatibleProperties = GetUniqueIDs(ItemTemplate.AvailablePropertyIDs);

	// При нескольких аномалиях остаётся пересечение их списков:
	// свойство должно быть совместимо с каждой выбранной аномалией.
	for (const FName AnomalyID : OutItemData.AnomalyIDs)
	{
		const FString Context = FString::Printf(TEXT("Item '%s' property filtering"), *ItemTemplate.ItemID.ToString());
		const FACD_AnomalyDefinition* Definition =
			AnomalyDefinitions->FindRow<FACD_AnomalyDefinition>(AnomalyID, Context, false);
		if (!Definition)
		{
			return false;
		}

		CompatibleProperties.RemoveAll([Definition](const FName PropertyID)
		{
			return !Definition->CompatiblePropertyIDs.Contains(PropertyID);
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

	OutItemData.PropertyIDs = SelectRandomIDs(CompatibleProperties, PropertyCount);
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

TArray<FName> UACD_ItemGenerator::SelectRandomIDs(const TArray<FName>& AvailableIDs, int32 Count)
{
	TArray<FName> RemainingIDs = AvailableIDs;
	TArray<FName> SelectedIDs;
	SelectedIDs.Reserve(Count);

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const int32 SelectedIndex = FMath::RandRange(0, RemainingIDs.Num() - 1);
		SelectedIDs.Add(RemainingIDs[SelectedIndex]);
		RemainingIDs.RemoveAtSwap(SelectedIndex);
	}

	return SelectedIDs;
}

TArray<FName> UACD_ItemGenerator::GetUniqueIDs(const TArray<FName>& SourceIDs)
{
	TArray<FName> Result;
	TSet<FName> SeenIDs;

	for (const FName ID : SourceIDs)
	{
		if (!ID.IsNone() && !SeenIDs.Contains(ID))
		{
			SeenIDs.Add(ID);
			Result.Add(ID);
		}
	}

	return Result;
}
