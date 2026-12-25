// Ketuoso Games

#include "Game/Interaction/ACD_InspectorObservationGenerator.h"
#include "Engine/DataTable.h"

namespace
{
	FText ChooseVariant(const TArray<FText>& Variants, const FText& Fallback)
	{
		TArray<FText> ValidVariants;
		for (const FText& Variant : Variants)
		{
			if (!Variant.IsEmpty())
			{
				ValidVariants.Add(Variant);
			}
		}
		return ValidVariants.IsEmpty()
			? Fallback
			: ValidVariants[FMath::RandRange(0, ValidVariants.Num() - 1)];
	}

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
				RowName, TEXT("Incoming report anomaly display data"), false);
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
				RowName, TEXT("Incoming report property display data"), false);
			if (Definition && Definition->PropertyTag == Tag)
			{
				return Definition;
			}
		}
		return nullptr;
	}
}

FACD_InspectorObservationSettings::FACD_InspectorObservationSettings()
{
	UnidentifiedActivityBasisVariants = {
		NSLOCTEXT("ACD_Document", "UnknownBasis1", "Зафиксировано изменение показаний контрольного прибора. Источник отклонения не установлен."),
		NSLOCTEXT("ACD_Document", "UnknownBasis2", "Отмечена повторяющаяся реакция предмета на контрольное воздействие. Тип аномалии не определён.")
	};
	NoActivityBasisVariants = {
		NSLOCTEXT("ACD_Document", "NoActivityBasis1", "Визуальный осмотр и базовые измерения не выявили отклонений."),
		NSLOCTEXT("ACD_Document", "NoActivityBasis2", "Контрольные проверки не дали оснований для регистрации аномальной активности.")
	};
	IdentifiedConclusionVariants = {
		NSLOCTEXT("ACD_Document", "IdentifiedConclusion1", "Проведены проверки: {Methods}. Предварительно установлено: {Anomalies}."),
		NSLOCTEXT("ACD_Document", "IdentifiedConclusion2", "По результатам проверок ({Methods}) зарегистрировано: {Anomalies}. Объект направлен на повторный осмотр.")
	};
	UnidentifiedActivityConclusionVariants = {
		NSLOCTEXT("ACD_Document", "UnknownConclusion1", "Проведены базовые проверки. Зафиксированы отдельные проявления, однако их природа не установлена. Рекомендован повторный осмотр."),
		NSLOCTEXT("ACD_Document", "UnknownConclusion2", "Аномальная активность отмечена, но доступные методы не позволили классифицировать объект. Рекомендован карантин.")
	};
	NoActivityConclusionVariants = {
		NSLOCTEXT("ACD_Document", "NoActivityConclusion1", "Проведены визуальный осмотр и взвешивание. Отклонений не выявлено. Рекомендован повторный контроль при поступлении на склад."),
		NSLOCTEXT("ACD_Document", "NoActivityConclusion2", "Базовые проверки не выявили активности. Объект предварительно допущен к стандартному хранению.")
	};
}

void UACD_InspectorObservationGenerator::GenerateObservations(
	const FACD_AnomalyData& ItemData,
	const FACD_InspectorObservationSettings& Settings,
	FGameplayTagContainer& OutDocumentedPropertyTags,
	FGameplayTagContainer& OutDocumentedAnomalyTags)
{
	OutDocumentedPropertyTags = ItemData.PropertyTags;
	OutDocumentedAnomalyTags = FGameplayTagContainer();

	const float CompletePropertiesChance = FMath::Clamp(Settings.CompletePropertiesChance, 0.0f, 1.0f);
	const float FalsePropertyChance = FMath::Clamp(Settings.FalsePropertyChance, 0.0f, 1.0f);
	const float ActualOrNoneChance = FMath::Clamp(Settings.ActualOrNoneChance, 0.0f, 1.0f);
	const float CorrectAnomalyChance = FMath::Clamp(Settings.CorrectAnomalyChance, 0.0f, 1.0f);

	const TArray<FGameplayTag> ActualProperties = GetTagArray(ItemData.PropertyTags);
	if (ActualProperties.Num() > 0 && FMath::FRand() > CompletePropertiesChance)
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

	if (FMath::FRand() < FalsePropertyChance)
	{
		AddRandomTag(OutDocumentedPropertyTags, GetFalseCandidates(ItemData.AvailablePropertyTags, ItemData.PropertyTags));
	}

	if (FMath::FRand() < ActualOrNoneChance)
	{
		const TArray<FGameplayTag> ActualAnomalies = GetTagArray(ItemData.AnomalyTags);
		if (!ActualAnomalies.IsEmpty() && FMath::FRand() < CorrectAnomalyChance)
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
	FACD_IncomingReportData& OutReportData)
{
	GenerateObservations(
		ItemData,
		Settings,
		OutReportData.DocumentedPropertyTags,
		OutReportData.DocumentedAnomalyTags);

	OutReportData.ItemID = ItemData.ItemID;
	OutReportData.ItemDisplayName = ItemData.DisplayName;
	OutReportData.ObjectDescription = ChooseVariant(ItemData.ObjectDescriptionVariants, ItemData.ObjectDescription);
	OutReportData.SeizureCircumstances = ChooseVariant(ItemData.SeizureCircumstanceVariants, ItemData.SeizureCircumstances);
	OutReportData.DocumentedMassGrams = ItemData.ActualMassGrams;
	OutReportData.DocumentedMass = FText::FromString(FString::Printf(TEXT("%.0f г"), OutReportData.DocumentedMassGrams));

	OutReportData.DocumentedPropertyNames.Reset();
	for (const FGameplayTag& Tag : GetTagArray(OutReportData.DocumentedPropertyTags))
	{
		const FACD_PropertyDefinition* Definition = FindPropertyDefinition(PropertyDefinitions, Tag);
		OutReportData.DocumentedPropertyNames.Add(
			Definition && !Definition->DisplayName.IsEmpty()
				? Definition->DisplayName
				: FText::FromString(Tag.ToString()));
	}
	OutReportData.ExternalSigns = OutReportData.DocumentedPropertyNames.IsEmpty()
		? NSLOCTEXT("ACD_Document", "NoExternalSigns", "НЕ ОТМЕЧЕНЫ")
		: FText::FromString(JoinText(OutReportData.DocumentedPropertyNames, TEXT(", ")));

	OutReportData.DocumentedAnomalyNames.Reset();
	TArray<FText> ActivityBasisVariants;
	TArray<FText> DetectionMethodVariants;
	for (const FGameplayTag& Tag : GetTagArray(OutReportData.DocumentedAnomalyTags))
	{
		const FACD_AnomalyDefinition* Definition = FindAnomalyDefinition(AnomalyDefinitions, Tag);
		OutReportData.DocumentedAnomalyNames.Add(
			Definition && !Definition->DisplayName.IsEmpty()
				? Definition->DisplayName
				: FText::FromString(Tag.ToString()));
		if (Definition)
		{
			ActivityBasisVariants.Append(Definition->ActivityBasisVariants);
			const FText Method = ChooseVariant(Definition->DetectionMethodVariants, FText::GetEmpty());
			if (!Method.IsEmpty())
			{
				DetectionMethodVariants.Add(Method);
			}
		}
	}

	const bool bHasIdentifiedAnomaly = !OutReportData.DocumentedAnomalyNames.IsEmpty();
	if (bHasIdentifiedAnomaly)
	{
		OutReportData.InitialAssessment = FText::FromString(JoinText(OutReportData.DocumentedAnomalyNames, TEXT(", ")));
		OutReportData.AnomalyActivity = NSLOCTEXT("ACD_Document", "ActivityObserved", "ЗАМЕЧЕНА АНОМАЛЬНАЯ АКТИВНОСТЬ");
		OutReportData.AnomalyBasis = ChooseVariant(
			ActivityBasisVariants,
			NSLOCTEXT("ACD_Document", "IdentifiedBasisFallback", "Зафиксированы отклонения, соответствующие заявленной аномалии."));

		if (DetectionMethodVariants.IsEmpty())
		{
			DetectionMethodVariants.Add(NSLOCTEXT("ACD_Document", "DefaultMethods", "визуальный осмотр и взвешивание"));
		}
		FString Conclusion = ChooseVariant(
			Settings.IdentifiedConclusionVariants,
			NSLOCTEXT("ACD_Document", "IdentifiedConclusionFallback", "Проведены проверки: {Methods}. Установлено: {Anomalies}.")).ToString();
		Conclusion.ReplaceInline(TEXT("{Methods}"), *JoinText(DetectionMethodVariants, TEXT("; ")));
		Conclusion.ReplaceInline(TEXT("{Anomalies}"), *JoinText(OutReportData.DocumentedAnomalyNames, TEXT(", ")));
		OutReportData.InspectorConclusion = FText::FromString(Conclusion);
		return;
	}

	OutReportData.InitialAssessment = NSLOCTEXT("ACD_Document", "NotIdentified", "НЕ УСТАНОВЛЕНО");
	const TArray<FGameplayTag> ActualAnomalies = GetTagArray(ItemData.AnomalyTags);
	const bool bActivityObserved = !ActualAnomalies.IsEmpty()
		? FMath::FRand() < FMath::Clamp(Settings.UnidentifiedActivityChance, 0.0f, 1.0f)
		: FMath::FRand() < FMath::Clamp(Settings.FalseActivityChance, 0.0f, 1.0f);

	if (bActivityObserved)
	{
		OutReportData.AnomalyActivity = NSLOCTEXT("ACD_Document", "ActivityObserved", "ЗАМЕЧЕНА АНОМАЛЬНАЯ АКТИВНОСТЬ");
		for (const FGameplayTag& Tag : ActualAnomalies)
		{
			if (const FACD_AnomalyDefinition* Definition = FindAnomalyDefinition(AnomalyDefinitions, Tag))
			{
				ActivityBasisVariants.Append(Definition->ActivityBasisVariants);
			}
		}
		OutReportData.AnomalyBasis = ChooseVariant(
			ActivityBasisVariants,
			ChooseVariant(
				Settings.UnidentifiedActivityBasisVariants,
				NSLOCTEXT("ACD_Document", "UnknownBasisFallback", "Зафиксированы отдельные отклонения. Их природа не установлена.")));
		OutReportData.InspectorConclusion = ChooseVariant(
			Settings.UnidentifiedActivityConclusionVariants,
			NSLOCTEXT("ACD_Document", "UnknownConclusionFallback", "Активность отмечена. Требуется повторный осмотр."));
	}
	else
	{
		OutReportData.AnomalyActivity = NSLOCTEXT("ACD_Document", "NoActivityObserved", "АНОМАЛЬНАЯ АКТИВНОСТЬ НЕ ЗАМЕЧЕНА");
		OutReportData.AnomalyBasis = ChooseVariant(
			Settings.NoActivityBasisVariants,
			NSLOCTEXT("ACD_Document", "NoActivityBasisFallback", "Базовые проверки не выявили отклонений."));
		OutReportData.InspectorConclusion = ChooseVariant(
			Settings.NoActivityConclusionVariants,
			NSLOCTEXT("ACD_Document", "NoActivityConclusionFallback", "Отклонений не выявлено. Рекомендован стандартный контроль."));
	}
}

TArray<FGameplayTag> UACD_InspectorObservationGenerator::GetTagArray(const FGameplayTagContainer& Container)
{
	TArray<FGameplayTag> Result;
	Container.GetGameplayTagArray(Result);
	return Result;
}

TArray<FGameplayTag> UACD_InspectorObservationGenerator::GetFalseCandidates(
	const FGameplayTagContainer& AvailableTags,
	const FGameplayTagContainer& ActualTags)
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
