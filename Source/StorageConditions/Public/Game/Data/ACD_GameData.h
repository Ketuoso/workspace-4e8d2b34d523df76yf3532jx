#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "ACD_GameData.generated.h"

class UStaticMesh;

// Общие правила аномалии. На этом этапе задаёт только совместимость
// с начальными визуальными свойствами предмета.
USTRUCT(BlueprintType)
struct FACD_AnomalyDefinition : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anomaly", meta = (Categories = "Anomaly"))
	FGameplayTag AnomalyTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anomaly")
	FText DisplayName;

	// Если контейнер пуст, аномалия не допускает начальных визуальных свойств.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anomaly", meta = (Categories = "Property.Visual"))
	FGameplayTagContainer CompatiblePropertyTags;
};

USTRUCT(BlueprintType)
struct FACD_AnomalyData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FName ItemID = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	// Доступные варианты для генерации конкретного экземпляра.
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

	// Результат генерации. В шаблоне DataTable эти поля не заполняются.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Generated")
	FGameplayTagContainer AnomalyTags;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Generated")
	FGameplayTagContainer PropertyTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UStaticMesh> Mesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FVector MeshOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FRotator MeshRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FVector MeshScale = FVector::OneVector;

	// Документированные сведения, а не обязательно истинное состояние предмета.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	FText ObjectDescription;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document")
	FText DocumentedMass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	FText ExternalSigns;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document")
	FText InitialAssessment;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	FText SeizureCircumstances;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document")
	FText AnomalyActivity;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	FText AnomalyBasis;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	FText InspectorConclusion;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document")
	FText SeizureDate;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document")
	FText InspectionDate;
};

USTRUCT(BlueprintType)
struct FACD_InspectorProfile : public FTableRowBase
{
	GENERATED_BODY()

	// Заполняется из Row Name при выборе инспектора.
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

// Готовый снимок данных конкретного акта. Создаётся один раз при выдаче предмета.
USTRUCT(BlueprintType)
struct FACD_IncomingReportData
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document")
	FText FormCode;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document")
	FText RegistrationNumber;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document")
	FText SeizureDate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document")
	FText InspectionDate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document")
	FText ShiftNumber;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document")
	FText ItemNumber;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document")
	FText ObjectNumber;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document")
	FText DestinationDepartment;

	// Наблюдения инспектора. Могут быть неполными или ложными.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Observations", meta = (Categories = "Property.Visual"))
	FGameplayTagContainer DocumentedPropertyTags;

	// Пустой контейнер означает "аномалия не обнаружена".
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Observations", meta = (Categories = "Anomaly"))
	FGameplayTagContainer DocumentedAnomalyTags;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document")
	FACD_AnomalyData ItemData;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document")
	FACD_InspectorProfile InspectorProfile;
};
