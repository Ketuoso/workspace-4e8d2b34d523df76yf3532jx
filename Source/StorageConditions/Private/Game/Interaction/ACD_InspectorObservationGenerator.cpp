// Ketuoso Games

#include "Game/Interaction/ACD_InspectorObservationGenerator.h"
#include "Engine/DataTable.h"
#include "Game/Data/ACD_DocumentTextData.h"

namespace
{
	FString JoinText(const TArray<FText>& Values, const FString& Separator)
	{
		FString Result;
		for (int32 Index = 0; Index < Values.Num(); ++Index)
		{
			if (!Result.IsEmpty())
			{
				Result += Separator;
			}
			Result += Values[Index].ToString();
		}
		return Result;
	}

	void AppendTags(FGameplayTagContainer& Destination, const FGameplayTagContainer& Source)
	{
		TArray<FGameplayTag> Tags;
		Source.GetGameplayTagArray(Tags);
		for (const FGameplayTag& Tag : Tags)
		{
			Destination.AddTag(Tag);
		}
	}

	FGameplayTag GetFirstTag(const FGameplayTagContainer& Container)
	{
		TArray<FGameplayTag> Tags;
		Container.GetGameplayTagArray(Tags);
		return Tags.IsEmpty() ? FGameplayTag() : Tags[0];
	}

	const FACD_AnomalyDefinition* FindAnomalyDefinition(const UDataTable* Table, const FGameplayTag& Tag)
	{
		if (!Table)
		{
			return nullptr;
		}
		const TArray<FName> RowNames = Table->GetRowNames();
		for (const FName& RowName : RowNames)
		{
			const FACD_AnomalyDefinition* Definition = Table->FindRow<FACD_AnomalyDefinition>(
				RowName, TEXT("Incoming report anomaly data"), false);
			if (Definition && Definition->AnomalyTag == Tag)
			{
				return Definition;
			}
		}
		return nullptr;
	}

	const FACD_PropertyDefinition* FindPropertyDefinition(const UDataTable* Table, const FGameplayTag& Tag)
	{
		if (!Table)
		{
			return nullptr;
		}
		const TArray<FName> RowNames = Table->GetRowNames();
		for (const FName& RowName : RowNames)
		{
			const FACD_PropertyDefinition* Definition = Table->FindRow<FACD_PropertyDefinition>(
				RowName, TEXT("Incoming report property data"), false);
			if (Definition && Definition->PropertyTag == Tag)
			{
				return Definition;
			}
		}
		return nullptr;
	}

	FText SelectText(
		const UDataTable* TextSets,
		EACD_DocumentTextType TextType,
		const FGameplayTag& SubjectTag,
		EACD_ReportActivityState ActivityState,
		const FGameplayTagContainer& ContextTags,
		const FText& Fallback)
	{
		if (!TextSets)
		{
			return Fallback;
		}

		const TArray<FName> RowNames = TextSets->GetRowNames();
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			const bool bSpecificPass = Pass == 0 && SubjectTag.IsValid();
			TArray<const FACD_ConditionedTextVariant*> Candidates;
			float TotalWeight = 0.0f;

			for (const FName& RowName : RowNames)
			{
				const FACD_DocumentTextSet* Set = TextSets->FindRow<FACD_DocumentTextSet>(
					RowName, TEXT("Incoming report text selection"), false);
				if (!Set || Set->TextType != TextType)
				{
					continue;
				}
				if (Set->ActivityState != EACD_ReportActivityState::Any && Set->ActivityState != ActivityState)
				{
					continue;
				}

				const bool bHasSubject = Set->SubjectTag.IsValid();
				if (bSpecificPass)
				{
					if (!bHasSubject || Set->SubjectTag != SubjectTag)
					{
						continue;
					}
				}
				else if (bHasSubject)
				{
					continue;
				}

				for (const FACD_ConditionedTextVariant& Variant : Set->Variants)
				{
					if (Variant.Text.IsEmpty() || Variant.Weight <= 0.0f)
					{
						continue;
					}
					if (!ContextTags.HasAll(Variant.RequiredTags) || ContextTags.HasAny(Variant.ExcludedTags))
					{
						continue;
					}
					Candidates.Add(&Variant);
					TotalWeight += Variant.Weight;
				}
			}

			if (!Candidates.IsEmpty())
			{
				float Roll = FMath::FRandRange(0.0f, TotalWeight);
				for (const FACD_ConditionedTextVariant* Candidate : Candidates)
				{
					Roll -= Candidate->Weight;
					if (Roll <= 0.0f)
					{
						return Candidate->Text;
					}
				}
				return Candidates.Last()->Text;
			}

			if (!bSpecificPass)
			{
				break;
			}
		}
		return Fallback;
	}
}

void UACD_InspectorObservationGenerator::GenerateObservations(
	const FACD_AnomalyData& ItemData,
	const FACD_InspectorObservationSettings& Settings,
	FGameplayTagContainer& OutDocumentedPropertyTags,
	FGameplayTagContainer& OutDocumentedAnomalyTags)
{
	OutDocumentedPropertyTags = ItemData.PropertyTags;
	OutDocumentedAnomalyTags = FGameplayTagContainer();

	const TArray<FGameplayTag> ActualProperties = GetTagArray(ItemData.PropertyTags);
	if (ActualProperties.Num() > 0 && FMath::FRand() > FMath::Clamp(Settings.CompletePropertiesChance, 0.0f, 1.0f))
	{
		TArray<FGameplayTag> RemainingProperties = ActualProperties;
		const int32 KeptPropertyCount = FMath::RandRange(0, ActualProperties.Num() - 1);
		OutDocumentedPropertyTags = FGameplayTagContainer();
		for (int32 Index = 0; Index < KeptPropertyCount; ++Index)
		{
			const int32 SelectedIndex = FMath::RandRange(0, RemainingProperties.Num() - 1);
			OutDocumentedPropertyTags.AddTag(RemainingProperties[SelectedIndex]);
			RemainingProperties.RemoveAtSwap(SelectedIndex);
		}
	}

	if (FMath::FRand() < FMath::Clamp(Settings.FalsePropertyChance, 0.0f, 1.0f))
	{
		AddRandomTag(OutDocumentedPropertyTags, GetFalseCandidates(ItemData.AvailablePropertyTags, ItemData.PropertyTags));
	}

	if (FMath::FRand() < FMath::Clamp(Settings.ActualOrNoneChance, 0.0f, 1.0f))
	{
		if (!ItemData.AnomalyTags.IsEmpty() && FMath::FRand() < FMath::Clamp(Settings.CorrectAnomalyChance, 0.0f, 1.0f))
		{
			OutDocumentedAnomalyTags = ItemData.AnomalyTags;
		}
		return;
	}
	AddRandomTag(OutDocumentedAnomalyTags, GetFalseCandidates(ItemData.AvailableAnomalyTags, ItemData.AnomalyTags));
}

void UACD_InspectorObservationGenerator::GenerateReportContent(
	const FACD_AnomalyData& ItemData,
	const FACD_InspectorObservationSettings& Settings,
	const UDataTable* AnomalyDefinitions,
	const UDataTable* PropertyDefinitions,
	const UDataTable* DocumentTextSets,
	FACD_IncomingReportData& OutReportData)
{
	GenerateObservations(ItemData, Settings, OutReportData.DocumentedPropertyTags, OutReportData.DocumentedAnomalyTags);

	OutReportData.ItemID = ItemData.ItemID;
	OutReportData.ItemTag = ItemData.ItemTag;
	OutReportData.ItemDisplayName = ItemData.DisplayName;
	OutReportData.DocumentedMassGrams = ItemData.ActualMassGrams;
	OutReportData.DocumentedMass = FText::FromString(FString::Printf(TEXT("%.0f г"), OutReportData.DocumentedMassGrams));

	OutReportData.DocumentedPropertyNames.Reset();
	for (const FGameplayTag& Tag : GetTagArray(OutReportData.DocumentedPropertyTags))
	{
		const FACD_PropertyDefinition* Definition = FindPropertyDefinition(PropertyDefinitions, Tag);
		OutReportData.DocumentedPropertyNames.Add(Definition && !Definition->DisplayName.IsEmpty()
			? Definition->DisplayName
			: FText::FromString(Tag.ToString()));
	}
	OutReportData.ExternalSigns = OutReportData.DocumentedPropertyNames.IsEmpty()
		? NSLOCTEXT("ACD_Document", "NoExternalSigns", "НЕ ОТМЕЧЕНЫ")
		: FText::FromString(JoinText(OutReportData.DocumentedPropertyNames, TEXT(", ")));

	OutReportData.DocumentedAnomalyNames.Reset();
	for (const FGameplayTag& Tag : GetTagArray(OutReportData.DocumentedAnomalyTags))
	{
		const FACD_AnomalyDefinition* Definition = FindAnomalyDefinition(AnomalyDefinitions, Tag);
		OutReportData.DocumentedAnomalyNames.Add(Definition && !Definition->DisplayName.IsEmpty()
			? Definition->DisplayName
			: FText::FromString(Tag.ToString()));
	}

	EACD_ReportActivityState ActivityState = EACD_ReportActivityState::NoActivity;
	FGameplayTag SubjectTag;
	if (!OutReportData.DocumentedAnomalyTags.IsEmpty())
	{
		ActivityState = EACD_ReportActivityState::Identified;
		SubjectTag = GetFirstTag(OutReportData.DocumentedAnomalyTags);
	}
	else
	{
		const bool bHasActualAnomaly = !ItemData.AnomalyTags.IsEmpty();
		const bool bActivityObserved = bHasActualAnomaly
			? FMath::FRand() < FMath::Clamp(Settings.UnidentifiedActivityChance, 0.0f, 1.0f)
			: FMath::FRand() < FMath::Clamp(Settings.FalseActivityChance, 0.0f, 1.0f);
		if (bActivityObserved)
		{
			ActivityState = EACD_ReportActivityState::UnidentifiedActivity;
			SubjectTag = GetFirstTag(ItemData.AnomalyTags);
		}
	}

	FGameplayTagContainer PerformedTestTags;
	PerformedTestTags.AddTag(FGameplayTag::RequestGameplayTag(FName(TEXT("Test.VisualInspection")), false));
	PerformedTestTags.AddTag(FGameplayTag::RequestGameplayTag(FName(TEXT("Test.Weighing")), false));
	if (ActivityState == EACD_ReportActivityState::Identified || ActivityState == EACD_ReportActivityState::UnidentifiedActivity)
	{
		const FGameplayTagContainer& RelevantAnomalies = ActivityState == EACD_ReportActivityState::Identified
			? OutReportData.DocumentedAnomalyTags
			: ItemData.AnomalyTags;
		for (const FGameplayTag& Tag : GetTagArray(RelevantAnomalies))
		{
			if (const FACD_AnomalyDefinition* Definition = FindAnomalyDefinition(AnomalyDefinitions, Tag))
			{
				AppendTags(PerformedTestTags, Definition->PossibleDetectionTestTags);
			}
		}
	}

	FGameplayTagContainer ItemContextTags;
	AppendTags(ItemContextTags, ItemData.AnomalyTags);
	AppendTags(ItemContextTags, ItemData.PropertyTags);
	OutReportData.ObjectDescription = SelectText(
		DocumentTextSets, EACD_DocumentTextType::ObjectDescription, ItemData.ItemTag, EACD_ReportActivityState::Any,
		ItemContextTags, NSLOCTEXT("ACD_Document", "DescriptionFallback", "Описание не заполнено."));
	OutReportData.SeizureCircumstances = SelectText(
		DocumentTextSets, EACD_DocumentTextType::SeizureCircumstances, ItemData.ItemTag, EACD_ReportActivityState::Any,
		ItemContextTags, NSLOCTEXT("ACD_Document", "CircumstancesFallback", "Обстоятельства изъятия не указаны."));

	FGameplayTagContainer TestContextTags = PerformedTestTags;
	AppendTags(TestContextTags, OutReportData.DocumentedAnomalyTags);
	if (ItemData.ItemTag.IsValid())
	{
		TestContextTags.AddTag(ItemData.ItemTag);
	}

	OutReportData.InitialAssessment = ActivityState == EACD_ReportActivityState::Identified
		? FText::FromString(JoinText(OutReportData.DocumentedAnomalyNames, TEXT(", ")))
		: NSLOCTEXT("ACD_Document", "NotIdentified", "НЕ УСТАНОВЛЕНО");
	OutReportData.AnomalyActivity = ActivityState == EACD_ReportActivityState::NoActivity
		? NSLOCTEXT("ACD_Document", "NoActivityObserved", "АНОМАЛЬНАЯ АКТИВНОСТЬ НЕ ЗАМЕЧЕНА")
		: NSLOCTEXT("ACD_Document", "ActivityObserved", "ЗАМЕЧЕНА АНОМАЛЬНАЯ АКТИВНОСТЬ");

	OutReportData.AnomalyBasis = SelectText(
		DocumentTextSets, EACD_DocumentTextType::AnomalyBasis, SubjectTag, ActivityState, TestContextTags,
		ActivityState == EACD_ReportActivityState::NoActivity
			? NSLOCTEXT("ACD_Document", "NoActivityBasisFallback", "Базовые проверки не выявили отклонений.")
			: NSLOCTEXT("ACD_Document", "ActivityBasisFallback", "Зафиксированы отдельные отклонения. Их природа требует повторной проверки."));

	const FText MethodsText = SelectText(
		DocumentTextSets, EACD_DocumentTextType::DetectionMethod, SubjectTag, ActivityState, TestContextTags,
		NSLOCTEXT("ACD_Document", "DefaultMethods", "визуальный осмотр и взвешивание"));
	FText ConclusionFallback = NSLOCTEXT("ACD_Document", "NoActivityConclusionFallback", "Отклонений не выявлено. Рекомендован стандартный контроль.");
	if (ActivityState == EACD_ReportActivityState::Identified)
	{
		ConclusionFallback = NSLOCTEXT("ACD_Document", "IdentifiedConclusionFallback", "Проведены проверки: {Methods}. Установлено: {Anomalies}.");
	}
	else if (ActivityState == EACD_ReportActivityState::UnidentifiedActivity)
	{
		ConclusionFallback = NSLOCTEXT("ACD_Document", "UnknownConclusionFallback", "Активность отмечена. Требуется повторный осмотр.");
	}
	FString Conclusion = SelectText(
		DocumentTextSets, EACD_DocumentTextType::InspectorConclusion, SubjectTag, ActivityState, TestContextTags, ConclusionFallback).ToString();
	Conclusion.ReplaceInline(TEXT("{Methods}"), *MethodsText.ToString());
	Conclusion.ReplaceInline(TEXT("{Anomalies}"), *JoinText(OutReportData.DocumentedAnomalyNames, TEXT(", ")));
	OutReportData.InspectorConclusion = FText::FromString(Conclusion);
}

TArray<FGameplayTag> UACD_InspectorObservationGenerator::GetTagArray(const FGameplayTagContainer& Container)
{
	TArray<FGameplayTag> Result;
	Container.GetGameplayTagArray(Result);
	return Result;
}

TArray<FGameplayTag> UACD_InspectorObservationGenerator::GetFalseCandidates(const FGameplayTagContainer& AvailableTags, const FGameplayTagContainer& ActualTags)
{
	TArray<FGameplayTag> Result;
	for (const FGameplayTag& Tag : GetTagArray(AvailableTags))
	{
		if (Tag.IsValid() && !ActualTags.HasTag(Tag))
		{
			Result.AddUnique(Tag);
		}
	}
	return Result;
}

void UACD_InspectorObservationGenerator::AddRandomTag(FGameplayTagContainer& Destination, const TArray<FGameplayTag>& Candidates)
{
	if (!Candidates.IsEmpty())
	{
		Destination.AddTag(Candidates[FMath::RandRange(0, Candidates.Num() - 1)]);
	}
}
