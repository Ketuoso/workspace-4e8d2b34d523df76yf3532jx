// Ketuoso Games

#include "Game/Managers/ACD_ShiftManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Game/Items/ACD_ItemBase.h"
#include "Game/Tools/ACD_PneumaticTube.h"

namespace
{
	bool RollDocumentChance(float Chance)
	{
		return Chance > 0.0f && FMath::FRand() <= Chance;
	}
}

AACD_ShiftManager::AACD_ShiftManager()
{
	PrimaryActorTick.bCanEverTick = false;
	ItemClass = AACD_ItemBase::StaticClass();

	FormCode = NSLOCTEXT("ACD_Document", "DefaultFormCode", "ФОРМА ПК-04");
	DestinationDepartment = NSLOCTEXT("ACD_Document", "DefaultDestination", "Отдел карантинного контроля и распределения ГБАО");
	DefaultSeizureDate = NSLOCTEXT("ACD_Document", "DefaultSeizureDate", "17.08.56");
	DefaultInspectionDate = NSLOCTEXT("ACD_Document", "DefaultInspectionDate", "17.08.1956");

	IncorrectFormCodes = {
		NSLOCTEXT("ACD_Document", "WrongForm01", "ФОРМА ПК-03"),
		NSLOCTEXT("ACD_Document", "WrongForm02", "ФОРМА АК-04")
	};
	IncorrectDestinationDepartments = {
		NSLOCTEXT("ACD_Document", "WrongDestination01", "Отдел хранения аномальных объектов ГБАО"),
		NSLOCTEXT("ACD_Document", "WrongDestination02", "Отдел полевых исследований ГБАО")
	};

	NoAnomalyActivity = NSLOCTEXT("ACD_Document", "NoAnomalyActivity", "АНОМАЛЬНАЯ АКТИВНОСТЬ НЕ ВЫЯВЛЕНА");
	NoAnomalyBasis = NSLOCTEXT("ACD_Document", "NoAnomalyBasis", "Проявления не зафиксированы.");
	MissedAnomalyActivity = NSLOCTEXT("ACD_Document", "MissedAnomalyActivity", "АНОМАЛЬНАЯ АКТИВНОСТЬ НЕ ВЫЯВЛЕНА");
	MissedAnomalyBasis = NSLOCTEXT("ACD_Document", "MissedAnomalyBasis", "Инспектором не воспроизведено.");
	FalseAnomalyActivity = NSLOCTEXT("ACD_Document", "FalseAnomalyActivity", "ЗАМЕЧЕНА АНОМАЛЬНАЯ АКТИВНОСТЬ");
	DefaultAnomalyBasis = NSLOCTEXT("ACD_Document", "DefaultAnomalyBasis", "Основание: свидетельские показания.");
}

void AACD_ShiftManager::BeginPlay()
{
	Super::BeginPlay();

	if (!DeliveryTube)
	{
		DeliveryTube = Cast<AACD_PneumaticTube>(UGameplayStatics::GetActorOfClass(GetWorld(), AACD_PneumaticTube::StaticClass()));
	}

	if (DeliveryTube)
	{
		DeliveryTube->OnArrivalCompleted.AddDynamic(this, &AACD_ShiftManager::HandleArrivalCompleted);
		DeliveryTube->OnDepartureCompleted.AddDynamic(this, &AACD_ShiftManager::HandleDepartureCompleted);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("AACD_ShiftManager: no pneumatic tube found. Items will be delivered instantly."));
	}
}

void AACD_ShiftManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (DeliveryTube)
	{
		DeliveryTube->OnArrivalCompleted.RemoveDynamic(this, &AACD_ShiftManager::HandleArrivalCompleted);
		DeliveryTube->OnDepartureCompleted.RemoveDynamic(this, &AACD_ShiftManager::HandleDepartureCompleted);
	}

	Super::EndPlay(EndPlayReason);
}

FVector AACD_ShiftManager::GetSpawnPoint() const
{
	return IsValid(DeliveryTube) ? DeliveryTube->GetItemSpawnTransform().GetLocation() : SpawnPoint;
}

FTransform AACD_ShiftManager::GetItemSpawnTransform() const
{
	return IsValid(DeliveryTube)
		? DeliveryTube->GetItemSpawnTransform()
		: FTransform(SpawnRotation, SpawnPoint);
}

void AACD_ShiftManager::StartShift()
{
	if (CurrentShiftState != EACD_ShiftState::NotStarted || !CreateShiftItems())
	{
		return;
	}

	CurrentItemIndex = 0;
	SetShiftState(EACD_ShiftState::ItemTransition);
	BeginCurrentItemDelivery();
}

void AACD_ShiftManager::SubmitCurrentItem()
{
	if (CurrentShiftState != EACD_ShiftState::ItemProcessing || !IsValid(CurrentItem))
	{
		return;
	}

	SetShiftState(EACD_ShiftState::ItemTransition);

	if (DeliveryTube)
	{
		// Возвращаем предмет в капсулу до закрытия дверцы и запуска отправки.
		const FTransform TubeSpawnTransform = DeliveryTube->GetItemSpawnTransform();
		CurrentItem->SetActorLocationAndRotation(
			TubeSpawnTransform.GetLocation(),
			TubeSpawnTransform.GetRotation().Rotator(),
			false,
			nullptr,
			ETeleportType::TeleportPhysics);

		DeliveryTube->PlayDeparture();
	}
	else
	{
		AdvanceToNextItem();
	}
}

void AACD_ShiftManager::FinishShift()
{
	if (CurrentShiftState == EACD_ShiftState::ReadyToFinish)
	{
		SetShiftState(EACD_ShiftState::Finished);
	}
}

void AACD_ShiftManager::RestartLevel()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FString CurrentLevelName = UGameplayStatics::GetCurrentLevelName(World, true);
	if (!CurrentLevelName.IsEmpty())
	{
		UGameplayStatics::OpenLevel(World, FName(*CurrentLevelName));
	}
}

void AACD_ShiftManager::SetShiftState(EACD_ShiftState NewState)
{
	if (CurrentShiftState == NewState)
	{
		return;
	}

	CurrentShiftState = NewState;
	OnShiftStateChanged.Broadcast(NewState);
}

bool AACD_ShiftManager::CreateShiftItems()
{
	ShiftItems.Reset();

	if (!AnomalyData)
	{
		UE_LOG(LogTemp, Error, TEXT("AACD_ShiftManager: AnomalyData is not assigned."));
		return false;
	}

	const TArray<FName> RowNames = AnomalyData->GetRowNames();
	if (RowNames.IsEmpty())
	{
		UE_LOG(LogTemp, Error, TEXT("AACD_ShiftManager: AnomalyData contains no rows."));
		return false;
	}

	for (int32 Index = 0; Index < MaxItemsPerShift; ++Index)
	{
		const FName RowName = RowNames[FMath::RandRange(0, RowNames.Num() - 1)];
		const FACD_AnomalyData* Row = AnomalyData->FindRow<FACD_AnomalyData>(RowName, TEXT("AACD_ShiftManager::CreateShiftItems"));
		if (!Row)
		{
			continue;
		}

		FACD_AnomalyData NewItemData = *Row;
		if (NewItemData.ItemID.IsNone())
		{
			NewItemData.ItemID = RowName;
		}

		ShiftItems.Add(MoveTemp(NewItemData));
	}

	return !ShiftItems.IsEmpty();
}

bool AACD_ShiftManager::SpawnCurrentItem()
{
	UWorld* World = GetWorld();
	if (!World || !ItemClass || !ShiftItems.IsValidIndex(CurrentItemIndex))
	{
		return false;
	}

	const FTransform SpawnTransform = IsValid(DeliveryTube)
		? DeliveryTube->GetItemSpawnTransform()
		: FTransform(SpawnRotation, SpawnPoint);

	CurrentItem = World->SpawnActorDeferred<AACD_ItemBase>(ItemClass, SpawnTransform);
	if (!CurrentItem)
	{
		UE_LOG(LogTemp, Error, TEXT("AACD_ShiftManager: failed to spawn item at index %d."), CurrentItemIndex);
		return false;
	}

	CurrentItem->SetItemData(ShiftItems[CurrentItemIndex]);
	AssignRandomInspectorProfile();
	BuildIncomingReportData();
	UGameplayStatics::FinishSpawningActor(CurrentItem, SpawnTransform);

	if (DeliveryTube)
	{
		CurrentItem->SetActorHiddenInGame(true);
	}

	OnCurrentItemChanged.Broadcast(CurrentItem);
	return true;
}

void AACD_ShiftManager::BeginCurrentItemDelivery()
{
	if (!SpawnCurrentItem())
	{
		SetShiftState(CurrentItemIndex == 0 ? EACD_ShiftState::NotStarted : EACD_ShiftState::ReadyToFinish);
		return;
	}

	if (DeliveryTube)
	{
		DeliveryTube->PlayArrival(CurrentItem);
	}
	else
	{
		SetShiftState(EACD_ShiftState::ItemProcessing);
	}
}

void AACD_ShiftManager::AdvanceToNextItem()
{
	if (IsValid(CurrentItem))
	{
		CurrentItem->Destroy();
	}

	CurrentItem = nullptr;
	OnCurrentItemChanged.Broadcast(nullptr);

	if (!ShiftItems.IsValidIndex(CurrentItemIndex + 1))
	{
		SetShiftState(EACD_ShiftState::ReadyToFinish);
		return;
	}

	++CurrentItemIndex;
	BeginCurrentItemDelivery();
}

bool AACD_ShiftManager::AssignRandomInspectorProfile()
{
	if (!CurrentItem || !InspectorData)
	{
		UE_LOG(LogTemp, Warning, TEXT("AACD_ShiftManager: InspectorData is not assigned."));
		return false;
	}

	const TArray<FName> RowNames = InspectorData->GetRowNames();
	if (RowNames.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("AACD_ShiftManager: InspectorData contains no rows."));
		return false;
	}

	const FName RowName = RowNames[FMath::RandRange(0, RowNames.Num() - 1)];
	const FACD_InspectorProfile* Profile = InspectorData->FindRow<FACD_InspectorProfile>(RowName, TEXT("AACD_ShiftManager::AssignRandomInspectorProfile"));
	if (!Profile)
	{
		return false;
	}

	FACD_InspectorProfile SelectedProfile = *Profile;
	SelectedProfile.InspectorID = RowName;
	CurrentItem->SetInspectorProfile(SelectedProfile);
	return true;
}

void AACD_ShiftManager::BuildIncomingReportData()
{
	if (!CurrentItem)
	{
		return;
	}

	FACD_IncomingReportData ReportData;
	ReportData.ItemData = CurrentItem->GetItemData();
	ReportData.InspectorProfile = CurrentItem->GetInspectorProfile();
	ReportData.FormCode = FormCode;
	ReportData.DestinationDepartment = DestinationDepartment;

	const FString ShiftText = FString::Printf(TEXT("%02d"), CurrentShiftNumber);
	const FString ItemText = FString::Printf(TEXT("%03d"), CurrentItemIndex + 1);
	ReportData.ShiftNumber = FText::FromString(ShiftText);
	ReportData.ItemNumber = FText::FromString(ItemText);
	ReportData.ObjectNumber = FText::FromString(FString::Printf(TEXT("%s-%s"), *ShiftText, *ItemText));
	ReportData.RegistrationNumber = FText::FromString(
		FString::Printf(TEXT("%s/%04d"), *RegistrationPrefix, NextRegistrationNumber));
	++NextRegistrationNumber;

	ReportData.SeizureDate = ReportData.ItemData.SeizureDate.IsEmpty()
		? DefaultSeizureDate
		: ReportData.ItemData.SeizureDate;
	ReportData.InspectionDate = ReportData.ItemData.InspectionDate.IsEmpty()
		? DefaultInspectionDate
		: ReportData.ItemData.InspectionDate;

	ApplyDocumentVariations(ReportData);
	CurrentItem->SetIncomingReportData(ReportData);
}

void AACD_ShiftManager::ApplyDocumentVariations(FACD_IncomingReportData& ReportData)
{
	if (RollDocumentChance(WrongFormChance))
	{
		ReportData.FormCode = GetRandomTextVariant(IncorrectFormCodes, ReportData.FormCode);
	}

	if (RollDocumentChance(WrongDestinationChance))
	{
		ReportData.DestinationDepartment = GetRandomTextVariant(IncorrectDestinationDepartments, ReportData.DestinationDepartment);
	}

	ReportData.SignatureText = ReportData.InspectorProfile.SignatureText;
	if (RollDocumentChance(WrongSignatureChance))
	{
		ReportData.SignatureText = GetRandomSignature(ReportData.InspectorProfile.InspectorID, ReportData.SignatureText);
	}

	FACD_AnomalyData& DocumentedItem = ReportData.ItemData;
	const FText FullCircumstances = GetRandomTextVariant(
		DocumentedItem.SeizureCircumstanceVariants,
		DocumentedItem.SeizureCircumstances);

	if (RollDocumentChance(LocationOnlyCircumstancesChance) && !DocumentedItem.SeizureLocation.IsEmpty())
	{
		DocumentedItem.SeizureCircumstances = FText::FromString(
			FString::Printf(TEXT("Место изъятия: %s"), *DocumentedItem.SeizureLocation.ToString()));
	}
	else if (RollDocumentChance(PartialCircumstancesChance))
	{
		DocumentedItem.SeizureCircumstances = GetRandomTextVariant(
			DocumentedItem.PartialSeizureCircumstanceVariants,
			FullCircumstances);
	}
	else
	{
		DocumentedItem.SeizureCircumstances = FullCircumstances;
	}

	const FText CorrectConclusion = GetRandomTextVariant(
		DocumentedItem.InspectorConclusionVariants,
		DocumentedItem.InspectorConclusion);
	DocumentedItem.InspectorConclusion = RollDocumentChance(WrongConclusionChance)
		? GetRandomTextVariant(DocumentedItem.IncorrectInspectorConclusionVariants, CorrectConclusion)
		: CorrectConclusion;

	if (!DocumentedItem.AnomalyIDs.IsEmpty())
	{
		if (RollDocumentChance(MissedAnomalyChance))
		{
			DocumentedItem.AnomalyActivity = MissedAnomalyActivity;
			DocumentedItem.AnomalyBasis = MissedAnomalyBasis;
		}
		else
		{
			DocumentedItem.AnomalyActivity = DocumentedItem.AnomalyActivity.IsEmpty()
				? FalseAnomalyActivity
				: DocumentedItem.AnomalyActivity;
			DocumentedItem.AnomalyBasis = GetRandomTextVariant(
				DocumentedItem.AnomalyBasisVariants,
				DocumentedItem.AnomalyBasis.IsEmpty() ? DefaultAnomalyBasis : DocumentedItem.AnomalyBasis);
		}
	}
	else if (RollDocumentChance(FalseAnomalyChance))
	{
		DocumentedItem.AnomalyActivity = FalseAnomalyActivity;
		DocumentedItem.AnomalyBasis = GetRandomTextVariant(
			DocumentedItem.FalseAnomalyBasisVariants,
			DocumentedItem.AnomalyBasis.IsEmpty() ? DefaultAnomalyBasis : DocumentedItem.AnomalyBasis);
	}
	else
	{
		DocumentedItem.AnomalyActivity = NoAnomalyActivity;
		DocumentedItem.AnomalyBasis = GetRandomTextVariant(
			DocumentedItem.NoAnomalyBasisVariants,
			NoAnomalyBasis);
	}
}

FText AACD_ShiftManager::GetRandomTextVariant(const TArray<FText>& Variants, const FText& Fallback) const
{
	return Variants.IsEmpty() ? Fallback : Variants[FMath::RandRange(0, Variants.Num() - 1)];
}

FText AACD_ShiftManager::GetRandomSignature(FName ExcludedInspectorID, const FText& Fallback) const
{
	if (!InspectorData)
	{
		return Fallback;
	}

	TArray<FName> CandidateRowNames;
	for (const FName& RowName : InspectorData->GetRowNames())
	{
		if (RowName != ExcludedInspectorID)
		{
			CandidateRowNames.Add(RowName);
		}
	}

	if (CandidateRowNames.IsEmpty())
	{
		return Fallback;
	}

	const FName SelectedRowName = CandidateRowNames[FMath::RandRange(0, CandidateRowNames.Num() - 1)];
	const FACD_InspectorProfile* SignatureProfile = InspectorData->FindRow<FACD_InspectorProfile>(
		SelectedRowName,
		TEXT("AACD_ShiftManager::GetRandomSignature"));

	return SignatureProfile && !SignatureProfile->SignatureText.IsEmpty()
		? SignatureProfile->SignatureText
		: Fallback;
}

void AACD_ShiftManager::HandleArrivalCompleted()
{
	if (CurrentShiftState == EACD_ShiftState::ItemTransition && IsValid(CurrentItem))
	{
		SetShiftState(EACD_ShiftState::ItemProcessing);
	}
}

void AACD_ShiftManager::HandleDepartureCompleted()
{
	if (CurrentShiftState == EACD_ShiftState::ItemTransition)
	{
		AdvanceToNextItem();
	}
}
