// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Game/Data/ACD_GameData.h"
#include "ACD_InspectorObservationGenerator.generated.h"

USTRUCT(BlueprintType)
struct FACD_InspectorObservationSettings
{
	GENERATED_BODY()

	// Вероятность выбора между фактической аномалией и "не обнаружено".
	// В остальных случаях инспектор пытается выбрать другую доступную аномалию.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anomaly", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ActualOrNoneChance = 0.85f;

	// Условный шанс выбрать фактические аномалии внутри ActualOrNoneChance.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anomaly", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CorrectAnomalyChance = 0.65f;

	// Если проверка не пройдена, из документа исключается случайная часть свойств.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Properties", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CompletePropertiesChance = 0.65f;

	// Добавляет не более одного свойства, которого фактически нет у предмета.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Properties", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FalsePropertyChance = 0.15f;
};

UCLASS()
class STORAGECONDITIONS_API UACD_InspectorObservationGenerator : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	// Создаёт только наблюдения инспектора. ItemData остаётся неизменным.
	UFUNCTION(BlueprintCallable, Category = "Incoming Report|Generation")
	static void GenerateObservations(
		const FACD_AnomalyData& ItemData,
		const FACD_InspectorObservationSettings& Settings,
		FGameplayTagContainer& OutDocumentedPropertyTags,
		FGameplayTagContainer& OutDocumentedAnomalyTags);

private:

	static TArray<FGameplayTag> GetTagArray(const FGameplayTagContainer& Container);
	static TArray<FGameplayTag> GetFalseCandidates(
		const FGameplayTagContainer& AvailableTags,
		const FGameplayTagContainer& ActualTags);
	static void AddRandomTag(FGameplayTagContainer& Destination, const TArray<FGameplayTag>& Candidates);
};
