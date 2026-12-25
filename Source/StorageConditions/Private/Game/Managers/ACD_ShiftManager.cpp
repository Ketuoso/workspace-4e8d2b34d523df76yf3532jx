// Ketuoso Games

#include "Game/Managers/ACD_ShiftManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Game/Items/ACD_ItemBase.h"
#include "Game/Items/ACD_ItemGenerator.h"
#include "Game/Tools/ACD_PneumaticTube.h"

AACD_ShiftManager::AACD_ShiftManager()
{
	PrimaryActorTick.bCanEverTick = false;
	ItemClass = AACD_ItemBase::StaticClass();

	FormCode = NSLOCTEXT("ACD_Document", "DefaultFormCode", "ФОРМА ПК-04");
	DestinationDepartment = NSLOCTEXT("ACD_Document", "DefaultDestination", "Отдел карантинного контроля и распределения ГБАО");
	DefaultSeizureDate = NSLOCTEXT("ACD_Document", "DefaultSeizureDate", "17.08.56");
	DefaultInspectionDate = NSLOCTEXT("ACD_Document", "DefaultInspectionDate", "17.08.1956");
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

		FACD_AnomalyData NewItemData;
		if (!UACD_ItemGenerator::GenerateItemData(*Row, AnomalyDefinitions, NewItemData))
		{
			continue;
		}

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

	const FACD_AnomalyData ItemData = CurrentItem->GetItemData();
	const FACD_InspectorProfile InspectorProfile = CurrentItem->GetInspectorProfile();
	FACD_IncomingReportData ReportData;

	ReportData.ItemID = ItemData.ItemID;
	ReportData.ItemDisplayName = ItemData.DisplayName;
	ReportData.ObjectDescription = ItemData.ObjectDescription;
	ReportData.DocumentedMass = ItemData.DocumentedMass;
	ReportData.ExternalSigns = ItemData.ExternalSigns;
	ReportData.InitialAssessment = ItemData.InitialAssessment;
	ReportData.SeizureCircumstances = ItemData.SeizureCircumstances;
	ReportData.AnomalyActivity = ItemData.AnomalyActivity;
	ReportData.AnomalyBasis = ItemData.AnomalyBasis;
	ReportData.InspectorConclusion = ItemData.InspectorConclusion;

	ReportData.InspectorID = InspectorProfile.InspectorID;
	ReportData.InspectorDisplayName = InspectorProfile.DisplayName;
	ReportData.PersonnelNumber = InspectorProfile.PersonnelNumber;
	ReportData.TerritorialOffice = InspectorProfile.TerritorialOffice;
	ReportData.InspectionUnit = InspectorProfile.InspectionUnit;
	ReportData.SignatureText = InspectorProfile.SignatureText;

	ReportData.FormCode = FormCode;
	ReportData.DestinationDepartment = DestinationDepartment;

	UACD_InspectorObservationGenerator::GenerateObservations(
		ItemData,
		InspectorObservationSettings,
		ReportData.DocumentedPropertyTags,
		ReportData.DocumentedAnomalyTags);

	const FString ShiftText = FString::Printf(TEXT("%02d"), CurrentShiftNumber);
	const FString ItemText = FString::Printf(TEXT("%03d"), CurrentItemIndex + 1);
	ReportData.ShiftNumber = FText::FromString(ShiftText);
	ReportData.ItemNumber = FText::FromString(ItemText);
	ReportData.ObjectNumber = FText::FromString(FString::Printf(TEXT("%s-%s"), *ShiftText, *ItemText));
	ReportData.RegistrationNumber = FText::FromString(
		FString::Printf(TEXT("%s/%04d"), *RegistrationPrefix, NextRegistrationNumber));
	++NextRegistrationNumber;

	ReportData.SeizureDate = ItemData.SeizureDate.IsEmpty()
		? DefaultSeizureDate
		: ItemData.SeizureDate;
	ReportData.InspectionDate = ItemData.InspectionDate.IsEmpty()
		? DefaultInspectionDate
		: ItemData.InspectionDate;

	CurrentItem->SetIncomingReportData(ReportData);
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
