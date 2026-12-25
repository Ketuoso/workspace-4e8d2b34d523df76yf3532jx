// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "ACD_DocumentTextData.generated.h"

UENUM(BlueprintType)
enum class EACD_DocumentTextType : uint8
{
	ObjectDescription,
	SeizureCircumstances,
	AnomalyBasis,
	DetectionMethod,
	InspectorConclusion
};

UENUM(BlueprintType)
enum class EACD_ReportActivityState : uint8
{
	Any,
	Identified,
	UnidentifiedActivity,
	NoActivity
};

USTRUCT(BlueprintType)
struct FACD_ConditionedTextVariant
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text", meta = (MultiLine = true))
	FText Text;

	// Все перечисленные теги должны присутствовать в контексте.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Conditions")
	FGameplayTagContainer RequiredTags;

	// Любой перечисленный тег запрещает вариант.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Conditions")
	FGameplayTagContainer ExcludedTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selection", meta = (ClampMin = "0.0"))
	float Weight = 1.0f;
};

// Одна строка содержит набор текстов для предмета, аномалии или общего состояния.
USTRUCT(BlueprintType)
struct FACD_DocumentTextSet : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text Set")
	FGameplayTag SubjectTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text Set")
	EACD_DocumentTextType TextType = EACD_DocumentTextType::ObjectDescription;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text Set")
	EACD_ReportActivityState ActivityState = EACD_ReportActivityState::Any;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text Set")
	TArray<FACD_ConditionedTextVariant> Variants;
};
