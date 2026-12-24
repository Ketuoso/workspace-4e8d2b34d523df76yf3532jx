// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ACD_GameData.generated.h"

class UStaticMesh;
class UMaterialInterface;

USTRUCT(BlueprintType)
struct FACD_PropertyVisualOverride
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FName PropertyID = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UMaterialInterface> Material = nullptr;
};

USTRUCT(BlueprintType)
struct FACD_AnomalyRuntimeState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Runtime")
	float CurrentMassGrams = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Runtime")
	float TemperatureCelsius = 20.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Runtime")
	bool bIsHeated = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Runtime")
	bool bIsWet = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Runtime")
	TArray<FName> CurrentPropertyIDs;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Runtime")
	TArray<FName> ActiveAnomalyIDs;
};

USTRUCT(BlueprintType)
struct FACD_AnomalyData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FName ItemID = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	// Фактические данные предмета. Могут быть пустыми массивами.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actual State")
	TArray<FName> PropertyIDs;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actual State")
	TArray<FName> AnomalyIDs;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actual State")
	float BaseMassGrams = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UStaticMesh> Mesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FVector MeshOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FRotator MeshRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FVector MeshScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UMaterialInterface> BaseMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UMaterialInterface> RustedMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UMaterialInterface> WornMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UMaterialInterface> WetMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TArray<FACD_PropertyVisualOverride> VisualOverrides;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reactions")
	float SelfCleaningIntervalSeconds = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reactions")
	float WaterProductionTemperatureCelsius = 50.0f;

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

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	TArray<FText> SeizureCircumstanceVariants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	TArray<FText> PartialSeizureCircumstanceVariants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document")
	FText SeizureLocation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document")
	FText AnomalyActivity;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	FText AnomalyBasis;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	TArray<FText> AnomalyBasisVariants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	TArray<FText> NoAnomalyBasisVariants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	TArray<FText> FalseAnomalyBasisVariants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	FText InspectorConclusion;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	TArray<FText> InspectorConclusionVariants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document", meta = (MultiLine = true))
	TArray<FText> IncorrectInspectorConclusionVariants;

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

	// Может отличаться от InspectorProfile.SignatureText при ошибке подписи.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document")
	FText SignatureText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document")
	FACD_AnomalyData ItemData;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Document")
	FACD_InspectorProfile InspectorProfile;
};
