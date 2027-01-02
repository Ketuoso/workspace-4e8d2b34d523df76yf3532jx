// Ketuoso Games

#include "Game/Managers/ACD_ShiftManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Game/Items/ACD_ItemBase.h"
#include "Game/Items/ACD_ItemGenerator.h"
#include "Game/Persistence/ACD_SaveGame.h"
#include "Game/Storage/ACD_StorageRack.h"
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
	return IsValid(DeliveryTube) ? DeliveryTube->GetItemSpawnTransform() : FTransform(SpawnRotation, SpawnPoint);
}

void AACD_ShiftManager::StartShift()
{
	if (CurrentShiftState != EACD_ShiftState::NotStarted || !CreateShiftItems()) return;
	CurrentItemIndex = 0;
	bPreserveCurrentItem = false;
	SetShiftState(EACD_ShiftState::ItemTransition);
	BeginCurrentItemDelivery();
}

void AACD_ShiftManager::SubmitCurrentItem()
{
	// Старый путь через пневмотрубу оставлен для совместимости с прежними Blueprint-экранами.
	if (CurrentShiftState != EACD_ShiftState::ItemProcessing || !IsValid(CurrentItem)) return;
	bPreserveCurrentItem = false;
	SetShiftState(EACD_ShiftState::ItemTransition);
	if (DeliveryTube)
	{
		const FTransform TubeSpawnTransform = DeliveryTube->GetItemSpawnTransform();
		CurrentItem->SetActorLocationAndRotation(TubeSpawnTransform.GetLocation(), TubeSpawnTransform.GetRotation().Rotator(), false, nullptr, ETeleportType::TeleportPhysics);
		DeliveryTube->PlayDeparture();
	}
	else
	{
		AdvanceToNextItem();
	}
}

bool AACD_ShiftManager::SubmitCurrentItemToStorage(AACD_StorageRack* Rack, int32 SlotIndex)
{
	if (CurrentShiftState != EACD_ShiftState::ItemProcessing || !IsValid(CurrentItem) || !IsValid(Rack)) return false;
	if (!Rack->PlaceItem(CurrentItem, SlotIndex)) return false;
	bPreserveCurrentItem = true;
	SetShiftState(EACD_ShiftState::ItemTransition);
	AdvanceToNextItem();
	return true;
}

bool AACD_ShiftManager::DestroyCurrentItem()
{
	if (CurrentShiftState != EACD_ShiftState::ItemProcessing || !IsValid(CurrentItem)) return false;
	bPreserveCurrentItem = false;
	SetShiftState(EACD_ShiftState::ItemTransition);
	AdvanceToNextItem();
	return true;
}

void AACD_ShiftManager::FinishShift()
{
	if (CurrentShiftState != EACD_ShiftState::ReadyToFinish) return;

	LastShiftSummary = BuildShiftSummary();
	if (LastShiftSummary.bCycleFinished)
	{
		// Смена уже находится в ReadyToFinish, поэтому повторный вызов не сможет начислить результат дважды.
		AccountBalance += LastShiftSummary.NetProfit;
	}
	LastShiftSummary.AccountBalance = AccountBalance;
	SetShiftState(EACD_ShiftState::Finished);
}

void AACD_ShiftManager::ContinueAfterShift()
{
	if (CurrentShiftState != EACD_ShiftState::Finished) return;

	if (LastShiftSummary.bCycleFinished)
	{
		ClearStorageAfterCycle();
	}

	++CurrentShiftNumber;
	CurrentItemIndex = 0;
	ShiftItems.Reset();
	bPreserveCurrentItem = false;
	SetShiftState(EACD_ShiftState::NotStarted);
	StartShift();
}

int32 AACD_ShiftManager::GetCycleShiftNumber() const
{
	return ((FMath::Max(1, CurrentShiftNumber) - 1) % FMath::Max(1, ShiftsPerCycle)) + 1;
}

bool AACD_ShiftManager::CaptureSaveData(UACD_SaveGame& OutSave, FText& OutError) const
{
	OutError = FText::GetEmpty();
	if (CurrentShiftState == EACD_ShiftState::None || CurrentShiftState == EACD_ShiftState::ItemTransition)
	{
		OutError = NSLOCTEXT("ACD_Save", "TransitionSaveBlocked", "Дождитесь завершения перемещения предмета, затем сохранитесь.");
		return false;
	}
	if (CurrentShiftState == EACD_ShiftState::ItemProcessing && !IsValid(CurrentItem))
	{
		OutError = NSLOCTEXT("ACD_Save", "CurrentItemMissing", "Текущий предмет недоступен. Сохранение отменено.");
		return false;
	}

	OutSave.SaveVersion = UACD_SaveGame::CurrentSaveVersion;
	OutSave.ShiftState = static_cast<uint8>(CurrentShiftState);
	OutSave.CurrentShiftNumber = CurrentShiftNumber;
	OutSave.CurrentItemIndex = CurrentItemIndex;
	OutSave.NextRegistrationNumber = NextRegistrationNumber;
	OutSave.AccountBalance = AccountBalance;
	OutSave.LastShiftSummary = LastShiftSummary;
	OutSave.ShiftItems = ShiftItems;
	OutSave.StoredItems.Reset();
	OutSave.bHasCurrentItem = IsValid(CurrentItem);

	auto CaptureItem = [](const AACD_ItemBase* Item, FACD_ItemSaveData& OutItem)
	{
		OutItem.ItemData = Item->GetItemData();
		OutItem.InspectorProfile = Item->GetInspectorProfile();
		OutItem.IncomingReport = Item->GetIncomingReportData();
		OutItem.PlayerReport = Item->GetPlayerReportData();
		OutItem.ActorTransform = Item->GetActorTransform();
	};

	if (IsValid(CurrentItem)) CaptureItem(CurrentItem, OutSave.CurrentItem);

	TArray<AActor*> RackActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AACD_StorageRack::StaticClass(), RackActors);
	for (AActor* Actor : RackActors)
	{
		const AACD_StorageRack* Rack = Cast<AACD_StorageRack>(Actor);
		if (!Rack) continue;
		for (int32 SlotIndex = 0; SlotIndex < Rack->GetSlotCount(); ++SlotIndex)
		{
			const AACD_ItemBase* Item = Rack->GetStoredItemInSlot(SlotIndex);
			if (!IsValid(Item)) continue;
			FACD_StoredItemSaveData StoredSave;
			CaptureItem(Item, StoredSave.Item);
			StoredSave.RackName = Rack->GetFName();
			StoredSave.SlotIndex = SlotIndex;
			OutSave.StoredItems.Add(MoveTemp(StoredSave));
		}
	}
	return true;
}

bool AACD_ShiftManager::RestoreSaveData(const UACD_SaveGame& SaveData, FText& OutError)
{
	OutError = FText::GetEmpty();
	if (SaveData.SaveVersion != UACD_SaveGame::CurrentSaveVersion)
	{
		OutError = NSLOCTEXT("ACD_Save", "UnsupportedVersion", "Версия сохранения не поддерживается.");
		return false;
	}

	const EACD_ShiftState RestoredState = static_cast<EACD_ShiftState>(SaveData.ShiftState);
	if (RestoredState != EACD_ShiftState::NotStarted
		&& RestoredState != EACD_ShiftState::ItemProcessing
		&& RestoredState != EACD_ShiftState::ReadyToFinish
		&& RestoredState != EACD_ShiftState::Finished)
	{
		OutError = NSLOCTEXT("ACD_Save", "InvalidShiftState", "Сохранение содержит недопустимое состояние смены.");
		return false;
	}
	if ((RestoredState == EACD_ShiftState::ItemProcessing) != SaveData.bHasCurrentItem)
	{
		OutError = NSLOCTEXT("ACD_Save", "CurrentItemMismatch", "Данные текущего предмета в сохранении повреждены.");
		return false;
	}
	if (SaveData.CurrentItemIndex < 0 || SaveData.CurrentShiftNumber < 1)
	{
		OutError = NSLOCTEXT("ACD_Save", "InvalidShiftNumbers", "Номера смены или предмета в сохранении повреждены.");
		return false;
	}
	if (RestoredState == EACD_ShiftState::ItemProcessing && !SaveData.ShiftItems.IsValidIndex(SaveData.CurrentItemIndex))
	{
		OutError = NSLOCTEXT("ACD_Save", "ShiftItemsMismatch", "Список предметов смены в сохранении повреждён.");
		return false;
	}

	UWorld* World = GetWorld();
	if (!World || !ItemClass)
	{
		OutError = NSLOCTEXT("ACD_Save", "NoWorldOrItemClass", "Не удалось подготовить мир для загрузки сохранения.");
		return false;
	}

	// Проверяем все ссылки до удаления текущего состояния, чтобы ошибка не уничтожила игровой прогресс.
	TMap<FName, AACD_StorageRack*> RacksByName;
	TArray<AActor*> RackActors;
	UGameplayStatics::GetAllActorsOfClass(World, AACD_StorageRack::StaticClass(), RackActors);
	for (AActor* Actor : RackActors)
	{
		if (AACD_StorageRack* Rack = Cast<AACD_StorageRack>(Actor)) RacksByName.Add(Rack->GetFName(), Rack);
	}

	TMap<FName, TSet<int32>> OccupiedSlots;
	for (const FACD_StoredItemSaveData& StoredSave : SaveData.StoredItems)
	{
		AACD_StorageRack* Rack = RacksByName.FindRef(StoredSave.RackName);
		if (!Rack || StoredSave.SlotIndex < 0 || StoredSave.SlotIndex >= Rack->GetSlotCount())
		{
			OutError = NSLOCTEXT("ACD_Save", "RackMismatch", "Стеллаж или слот из сохранения отсутствует на карте.");
			return false;
		}
		bool bAlreadyOccupied = false;
		OccupiedSlots.FindOrAdd(StoredSave.RackName).Add(StoredSave.SlotIndex, &bAlreadyOccupied);
		if (bAlreadyOccupied)
		{
			OutError = NSLOCTEXT("ACD_Save", "DuplicateSlot", "В сохранении два предмета назначены в один слот.");
			return false;
		}
	}

	if (IsValid(CurrentItem)) CurrentItem->Destroy();
	CurrentItem = nullptr;
	ClearStorageAfterCycle();
	OnCurrentItemChanged.Broadcast(nullptr);

	CurrentShiftNumber = SaveData.CurrentShiftNumber;
	CurrentItemIndex = SaveData.CurrentItemIndex;
	NextRegistrationNumber = SaveData.NextRegistrationNumber;
	AccountBalance = SaveData.AccountBalance;
	LastShiftSummary = SaveData.LastShiftSummary;
	ShiftItems = SaveData.ShiftItems;
	bPreserveCurrentItem = false;

	for (const FACD_StoredItemSaveData& StoredSave : SaveData.StoredItems)
	{
		AACD_StorageRack* Rack = RacksByName.FindRef(StoredSave.RackName);
		AACD_ItemBase* Item = SpawnSavedItem(StoredSave.Item, Rack->GetSlotTransform(StoredSave.SlotIndex));
		if (!Item || !Rack->PlaceItem(Item, StoredSave.SlotIndex))
		{
			if (IsValid(Item)) Item->Destroy();
			OutError = NSLOCTEXT("ACD_Save", "StoredItemSpawnFailed", "Не удалось восстановить предмет на складе.");
			return false;
		}
	}

	if (SaveData.bHasCurrentItem)
	{
		CurrentItem = SpawnSavedItem(SaveData.CurrentItem, SaveData.CurrentItem.ActorTransform);
		if (!CurrentItem)
		{
			OutError = NSLOCTEXT("ACD_Save", "CurrentItemSpawnFailed", "Не удалось восстановить текущий предмет.");
			return false;
		}
		if (DeliveryTube) DeliveryTube->SetDoorOpen(true);
	}

	CurrentShiftState = EACD_ShiftState::None;
	SetShiftState(RestoredState);
	OnCurrentItemChanged.Broadcast(CurrentItem);
	return true;
}

AACD_ItemBase* AACD_ShiftManager::SpawnSavedItem(const FACD_ItemSaveData& ItemSave, const FTransform& SpawnTransform)
{
	UWorld* World = GetWorld();
	if (!World || !ItemClass) return nullptr;
	AACD_ItemBase* Item = World->SpawnActorDeferred<AACD_ItemBase>(ItemClass, SpawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Item) return nullptr;
	Item->SetItemData(ItemSave.ItemData);
	Item->SetInspectorProfile(ItemSave.InspectorProfile);
	Item->SetIncomingReportData(ItemSave.IncomingReport);
	Item->SetPlayerReportData(ItemSave.PlayerReport);
	UGameplayStatics::FinishSpawningActor(Item, SpawnTransform);
	Item->SetActorHiddenInGame(false);
	return Item;
}

void AACD_ShiftManager::RestartLevel()
{
	UWorld* World = GetWorld();
	if (!World) return;
	const FString CurrentLevelName = UGameplayStatics::GetCurrentLevelName(World, true);
	if (!CurrentLevelName.IsEmpty()) UGameplayStatics::OpenLevel(World, FName(*CurrentLevelName));
}

void AACD_ShiftManager::SetShiftState(EACD_ShiftState NewState)
{
	if (CurrentShiftState == NewState) return;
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
	if (RowNames.IsEmpty()) return false;
	for (int32 Index = 0; Index < MaxItemsPerShift; ++Index)
	{
		const FName RowName = RowNames[FMath::RandRange(0, RowNames.Num() - 1)];
		const FACD_AnomalyData* Row = AnomalyData->FindRow<FACD_AnomalyData>(RowName, TEXT("AACD_ShiftManager::CreateShiftItems"));
		if (!Row) continue;
		FACD_AnomalyData NewItemData;
		if (!UACD_ItemGenerator::GenerateItemData(*Row, AnomalyDefinitions, PropertyDefinitions, NewItemData)) continue;
		if (NewItemData.ItemID.IsNone()) NewItemData.ItemID = RowName;
		ShiftItems.Add(MoveTemp(NewItemData));
	}
	return !ShiftItems.IsEmpty();
}

bool AACD_ShiftManager::SpawnCurrentItem()
{
	UWorld* World = GetWorld();
	if (!World || !ItemClass || !ShiftItems.IsValidIndex(CurrentItemIndex)) return false;
	const FTransform SpawnTransform = IsValid(DeliveryTube) ? DeliveryTube->GetItemSpawnTransform() : FTransform(SpawnRotation, SpawnPoint);
	CurrentItem = World->SpawnActorDeferred<AACD_ItemBase>(ItemClass, SpawnTransform);
	if (!CurrentItem) return false;
	CurrentItem->SetItemData(ShiftItems[CurrentItemIndex]);
	AssignRandomInspectorProfile();
	BuildIncomingReportData();
	UGameplayStatics::FinishSpawningActor(CurrentItem, SpawnTransform);
	if (DeliveryTube) CurrentItem->SetActorHiddenInGame(true);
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
	if (DeliveryTube) DeliveryTube->PlayArrival(CurrentItem);
	else SetShiftState(EACD_ShiftState::ItemProcessing);
}

void AACD_ShiftManager::AdvanceToNextItem()
{
	if (IsValid(CurrentItem) && !bPreserveCurrentItem) CurrentItem->Destroy();
	CurrentItem = nullptr;
	bPreserveCurrentItem = false;
	OnCurrentItemChanged.Broadcast(nullptr);
	if (!ShiftItems.IsValidIndex(CurrentItemIndex + 1))
	{
		SetShiftState(EACD_ShiftState::ReadyToFinish);
		return;
	}
	++CurrentItemIndex;
	BeginCurrentItemDelivery();
}

TArray<AACD_ItemBase*> AACD_ShiftManager::GetStoredItems() const
{
	TArray<AACD_ItemBase*> Result;
	if (!GetWorld()) return Result;

	TArray<AActor*> RackActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AACD_StorageRack::StaticClass(), RackActors);
	for (AActor* Actor : RackActors)
	{
		if (const AACD_StorageRack* Rack = Cast<AACD_StorageRack>(Actor))
		{
			Result.Append(Rack->GetStoredItems());
		}
	}
	return Result;
}

int64 AACD_ShiftManager::GetPropertyMonetaryValue(FGameplayTag PropertyTag) const
{
	if (!PropertyDefinitions || !PropertyTag.IsValid()) return 0;
	for (const FName& RowName : PropertyDefinitions->GetRowNames())
	{
		const FACD_PropertyDefinition* Definition = PropertyDefinitions->FindRow<FACD_PropertyDefinition>(RowName, TEXT("Shift property valuation"), false);
		if (Definition && Definition->PropertyTag == PropertyTag) return FMath::Max(0, Definition->MonetaryValue);
	}
	return 0;
}

int64 AACD_ShiftManager::GetAnomalyMonetaryValue(FGameplayTag AnomalyTag) const
{
	if (!AnomalyDefinitions || !AnomalyTag.IsValid()) return 0;
	for (const FName& RowName : AnomalyDefinitions->GetRowNames())
	{
		const FACD_AnomalyDefinition* Definition = AnomalyDefinitions->FindRow<FACD_AnomalyDefinition>(RowName, TEXT("Shift anomaly valuation"), false);
		if (Definition && Definition->AnomalyTag == AnomalyTag) return FMath::Max(0, Definition->MonetaryValue);
	}
	return 0;
}

FACD_ShiftSummaryData AACD_ShiftManager::BuildShiftSummary() const
{
	FACD_ShiftSummaryData Summary;
	Summary.ShiftNumber = CurrentShiftNumber;
	Summary.CycleShiftNumber = GetCycleShiftNumber();
	Summary.bCycleFinished = Summary.CycleShiftNumber == FMath::Max(1, ShiftsPerCycle);
	Summary.AccountBalance = AccountBalance;

	for (const AACD_ItemBase* Item : GetStoredItems())
	{
		if (!IsValid(Item)) continue;
		const FACD_AnomalyData ActualData = Item->GetItemData();
		const FACD_PlayerReportData PlayerReport = Item->GetPlayerReportData();
		++Summary.StoredItemCount;

		// Промежуточная оценка намеренно зависит только от базы и записей игрока.
		int64 ReportedItemValue = ActualData.BaseValue;
		for (const FGameplayTag& Tag : PlayerReport.ReportedPropertyTags)
		{
			ReportedItemValue += GetPropertyMonetaryValue(Tag);
		}
		for (const FGameplayTag& Tag : PlayerReport.ReportedAnomalyTags)
		{
			ReportedItemValue += GetAnomalyMonetaryValue(Tag);
		}
		Summary.ReportedWarehouseValue += ReportedItemValue;

		if (!Summary.bCycleFinished) continue;
		Summary.ActualBaseValue += ActualData.BaseValue;

		auto ProcessFindings = [&Summary](const FGameplayTagContainer& ActualTags, const FGameplayTagContainer& ReportedTags, auto&& ValueForTag)
		{
			for (const FGameplayTag& ActualTag : ActualTags)
			{
				const int64 Value = ValueForTag(ActualTag);
				if (ReportedTags.HasTag(ActualTag))
				{
					Summary.CorrectFindingsValue += Value;
					++Summary.CorrectFindingsCount;
				}
				else
				{
					Summary.MissedFindingsPenalty += Value;
					++Summary.MissedFindingsCount;
				}
			}
			for (const FGameplayTag& ReportedTag : ReportedTags)
			{
				if (ActualTags.HasTag(ReportedTag)) continue;
				Summary.FalseFindingsPenalty += ValueForTag(ReportedTag);
				++Summary.FalseFindingsCount;
			}
		};

		ProcessFindings(ActualData.PropertyTags, PlayerReport.ReportedPropertyTags, [this](FGameplayTag Tag) { return GetPropertyMonetaryValue(Tag); });
		ProcessFindings(ActualData.AnomalyTags, PlayerReport.ReportedAnomalyTags, [this](FGameplayTag Tag) { return GetAnomalyMonetaryValue(Tag); });
	}

	if (Summary.bCycleFinished)
	{
		Summary.NetProfit = Summary.ActualBaseValue + Summary.CorrectFindingsValue
			- Summary.MissedFindingsPenalty - Summary.FalseFindingsPenalty;
	}
	return Summary;
}

void AACD_ShiftManager::ClearStorageAfterCycle()
{
	if (!GetWorld()) return;
	TArray<AActor*> RackActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AACD_StorageRack::StaticClass(), RackActors);
	for (AActor* Actor : RackActors)
	{
		if (AACD_StorageRack* Rack = Cast<AACD_StorageRack>(Actor)) Rack->ClearStoredItems();
	}
}

bool AACD_ShiftManager::AssignRandomInspectorProfile()
{
	if (!CurrentItem || !InspectorData) return false;
	const TArray<FName> RowNames = InspectorData->GetRowNames();
	if (RowNames.IsEmpty()) return false;
	const FName RowName = RowNames[FMath::RandRange(0, RowNames.Num() - 1)];
	const FACD_InspectorProfile* Profile = InspectorData->FindRow<FACD_InspectorProfile>(RowName, TEXT("AACD_ShiftManager::AssignRandomInspectorProfile"));
	if (!Profile) return false;
	FACD_InspectorProfile SelectedProfile = *Profile;
	SelectedProfile.InspectorID = RowName;
	CurrentItem->SetInspectorProfile(SelectedProfile);
	return true;
}

void AACD_ShiftManager::BuildIncomingReportData()
{
	if (!CurrentItem) return;
	const FACD_AnomalyData ItemData = CurrentItem->GetItemData();
	const FACD_InspectorProfile InspectorProfile = CurrentItem->GetInspectorProfile();
	FACD_IncomingReportData ReportData;
	UACD_InspectorObservationGenerator::GenerateReportContent(ItemData, InspectorObservationSettings, AnomalyDefinitions, PropertyDefinitions, DocumentTextSets, ReportData);

	const auto TagsToString = [](const FGameplayTagContainer& TagContainer)
	{
		TArray<FGameplayTag> TagArray;
		TagContainer.GetGameplayTagArray(TagArray);
		TArray<FString> TagNames;
		for (const FGameplayTag& Tag : TagArray) TagNames.Add(Tag.ToString());
		return TagNames.IsEmpty() ? FString(TEXT("None")) : FString::Join(TagNames, TEXT(", "));
	};
	UE_LOG(LogTemp, Warning, TEXT("ACTUAL ITEM | %s | Anomalies: %s | Properties: %s | Mass: %.0f g"), *ItemData.DisplayName.ToString(), *TagsToString(ItemData.AnomalyTags), *TagsToString(ItemData.PropertyTags), ItemData.ActualMassGrams);

	ReportData.InspectorID = InspectorProfile.InspectorID;
	ReportData.InspectorDisplayName = InspectorProfile.DisplayName;
	ReportData.PersonnelNumber = InspectorProfile.PersonnelNumber;
	ReportData.TerritorialOffice = InspectorProfile.TerritorialOffice;
	ReportData.InspectionUnit = InspectorProfile.InspectionUnit;
	ReportData.SignatureText = InspectorProfile.SignatureText;
	ReportData.FormCode = FormCode;
	ReportData.DestinationDepartment = DestinationDepartment;
	const FString ShiftText = FString::Printf(TEXT("%02d"), CurrentShiftNumber);
	const FString ItemText = FString::Printf(TEXT("%03d"), CurrentItemIndex + 1);
	ReportData.ShiftNumber = FText::FromString(ShiftText);
	ReportData.ItemNumber = FText::FromString(ItemText);
	ReportData.ObjectNumber = FText::FromString(FString::Printf(TEXT("%s-%s"), *ShiftText, *ItemText));
	ReportData.RegistrationNumber = FText::FromString(FString::Printf(TEXT("%s/%04d"), *RegistrationPrefix, NextRegistrationNumber));
	++NextRegistrationNumber;
	ReportData.SeizureDate = ItemData.SeizureDate.IsEmpty() ? DefaultSeizureDate : ItemData.SeizureDate;
	ReportData.InspectionDate = ItemData.InspectionDate.IsEmpty() ? DefaultInspectionDate : ItemData.InspectionDate;
	CurrentItem->SetIncomingReportData(ReportData);
}

void AACD_ShiftManager::HandleArrivalCompleted()
{
	if (CurrentShiftState == EACD_ShiftState::ItemTransition && IsValid(CurrentItem)) SetShiftState(EACD_ShiftState::ItemProcessing);
}

void AACD_ShiftManager::HandleDepartureCompleted()
{
	if (CurrentShiftState == EACD_ShiftState::ItemTransition) AdvanceToNextItem();
}
