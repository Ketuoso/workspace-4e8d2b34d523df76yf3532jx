// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Game/Data/ACD_GameData.h"
#include "ACD_ItemGenerator.generated.h"

class UDataTable;

UCLASS()
class STORAGECONDITIONS_API UACD_ItemGenerator : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	// Сначала выбирает аномалии, затем только совместимые с ними свойства.
	// Возвращает false, если обязательные минимальные количества невозможно выполнить.
	UFUNCTION(BlueprintCallable, Category = "Item|Generation")
	static bool GenerateItemData(
		const FACD_AnomalyData& ItemTemplate,
		const UDataTable* AnomalyDefinitions,
		FACD_AnomalyData& OutItemData);

private:

	static int32 GetRandomCount(int32 MinCount, int32 MaxCount, int32 AvailableCount);
	static TArray<FGameplayTag> SelectRandomTags(const TArray<FGameplayTag>& AvailableTags, int32 Count);
	static TArray<FGameplayTag> GetUniqueTags(const FGameplayTagContainer& SourceTags);
};
