#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "ACD_GameData.generated.h"

class UStaticMesh;

USTRUCT(BlueprintType)
struct FACD_AnomalyDefinition : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anomaly", meta = (Categories = "Anomaly"))
	FGameplayTag AnomalyTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anomaly")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anomaly", meta = (Categories = "Property.Visual"))
	FGameplayTagContainer CompatiblePropertyTags;

	// Итоговая масса умножается на случайное значение из диапазона. 1..1 не меняет массу.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mass")
	FVector2D MassMultiplierRange = FVector2D(1.0, 1.0);

	// Что инспектор наблюдал при обнаружении этой аномалии.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	TArray<FText> ActivityBasisVariants;

	// Проверки, которые инспектор мог провести для обнаружения аномалии.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	TArray<FText> DetectionMethodVariants;
};

USTRUCT(BlueprintType)
struct FACD_PropertyDefinition : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Property", meta = (Categories = "Property.Visual"))
	FGameplayTag PropertyTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Property")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mass")
	FVector2D MassMultiplierRange = FVector2D(1.0, 1.0);
};

USTRUCT(BlueprintType)
struct FACD_AnomalyData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FName ItemID = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0.0"))
	float BaseMassGrams = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Generation|Anomalies", meta = (Categories = "Anomaly"))
	FGameplayTagContainer AvailableAnomalyTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Generation|Anomalies", meta = (ClampMin = "0"))
	int32 MinAnomalyCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Generation|Anomalies", meta = (ClampMin = "0"))
	int32 MaxAnomalyCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Generation|Properties", meta = (Categories = "Property.Visual"))
	FGameplayTagContainer AvailablePropertyTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Generation|Properties", meta = (ClampMin = "0"))
	int32 MinPropertyCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Generation|Properties", meta = (ClampMin = "0"))
	int32 MaxPropertyCount = 2;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Generated")
	FGameplayTagContainer AnomalyTags;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Generated")
	FGameplayTagContainer PropertyTags;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Generated")
	float ActualMassGrams = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UStaticMesh> Mesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FVector MeshOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FRotator MeshRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FVector MeshScale = FVector::OneVector;

	// Одиночные поля используются как fallback, если массивы вариантов пусты.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	FText ObjectDescription;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	TArray<FText> ObjectDescriptionVariants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	FText SeizureCircumstances;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	TArray<FText> SeizureCircumstanceVariants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document")
	FText SeizureDate;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document")
	FText InspectionDate;
};

USTRUCT(BlueprintType)
struct FACD_InspectorProfile : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspector")
	FName InspectorID = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inspector")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inspector")
	FText PersonnelNumber;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inspector")
	FText TerritorialOffice;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inspector")
	FText InspectionUnit;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inspector")
	FText SignatureText;
};

// Плоский снимок готового акта. Все поля доступны из одного Break IncomingReportData.
USTRUCT(BlueprintType)
struct FACD_IncomingReportData
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Registration")
	FText FormCode;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Registration")
	FText RegistrationNumber;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Registration")
	FText SeizureDate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Registration")
	FText InspectionDate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Registration")
	FText ShiftNumber;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Registration")
	FText ItemNumber;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Registration")
	FText ObjectNumber;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Registration")
	FText DestinationDepartment;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Item")
	FName ItemID;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Item")
	FText ItemDisplayName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Item", meta = (MultiLine = true))
	FText ObjectDescription;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Item")
	float DocumentedMassGrams = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Item")
	FText DocumentedMass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Observations", meta = (Categories = "Property.Visual"))
	FGameplayTagContainer DocumentedPropertyTags;

	// Готовый массив для создания дочерних виджетов через Add Child.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Observations")
	TArray<FText> DocumentedPropertyNames;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Observations", meta = (Categories = "Anomaly"))
	FGameplayTagContainer DocumentedAnomalyTags;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Observations")
	TArray<FText> DocumentedAnomalyNames;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Observations", meta = (MultiLine = true))
	FText ExternalSigns;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Observations")
	FText InitialAssessment;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Observations", meta = (MultiLine = true))
	FText SeizureCircumstances;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Observations")
	FText AnomalyActivity;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Observations", meta = (MultiLine = true))
	FText AnomalyBasis;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Conclusion", meta = (MultiLine = true))
	FText InspectorConclusion;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Inspector")
	FName InspectorID;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Inspector")
	FText InspectorDisplayName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Inspector")
	FText PersonnelNumber;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Inspector")
	FText TerritorialOffice;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Inspector")
	FText InspectionUnit;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document|Inspector")
	FText SignatureText;
};
