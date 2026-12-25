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

	FACD_InspectorObservationSettings();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anomaly", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ActualOrNoneChance = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anomaly", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CorrectAnomalyChance = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Properties", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CompletePropertiesChance = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Properties", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FalsePropertyChance = 0.15f;

	// Шанс заметить активность, но не установить фактическую аномалию.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Activity", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float UnidentifiedActivityChance = 0.65f;

	// Шанс ложной активности у предмета без фактической и заявленной аномалии.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Activity", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FalseActivityChance = 0.10f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text", meta = (MultiLine = true))
	TArray<FText> UnidentifiedActivityBasisVariants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text", meta = (MultiLine = true))
	TArray<FText> NoActivityBasisVariants;

	// Поддерживаются placeholders {Methods} и {Anomalies}.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text", meta = (MultiLine = true))
	TArray<FText> IdentifiedConclusionVariants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text", meta = (MultiLine = true))
	TArray<FText> UnidentifiedActivityConclusionVariants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text", meta = (MultiLine = true))
	TArray<FText> NoActivityConclusionVariants;
};

UCLASS()
class STORAGECONDITIONS_API UACD_InspectorObservationGenerator : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Category = "Incoming Report|Generation")
	static void GenerateObservations(
		const FACD_AnomalyData& ItemData,
		const FACD_InspectorObservationSettings& Settings,
		FGameplayTagContainer& OutDocumentedPropertyTags,
		FGameplayTagContainer& OutDocumentedAnomalyTags);

	// Заполняет предметную и текстовую часть готового акта, не изменяя ItemData.
	UFUNCTION(BlueprintCallable, Category = "Incoming Report|Generation")
	static void GenerateReportContent(
		const FACD_AnomalyData& ItemData,
		const FACD_InspectorObservationSettings& Settings,
		const UDataTable* AnomalyDefinitions,
		const UDataTable* PropertyDefinitions,
		FACD_IncomingReportData& OutReportData);

private:

	static TArray<FGameplayTag> GetTagArray(const FGameplayTagContainer& Container);
	static TArray<FGameplayTag> GetFalseCandidates(const FGameplayTagContainer& AvailableTags, const FGameplayTagContainer& ActualTags);
	static void AddRandomTag(FGameplayTagContainer& Destination, const TArray<FGameplayTag>& Candidates);
};
