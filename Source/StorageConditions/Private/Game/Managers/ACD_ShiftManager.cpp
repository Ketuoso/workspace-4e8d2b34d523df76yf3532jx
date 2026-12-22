// Ketuoso Games

#include "Game/Managers/ACD_ShiftManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Game/Items/ACD_ItemBase.h"

AACD_ShiftManager::AACD_ShiftManager()
{
	PrimaryActorTick.bCanEverTick = false;
	ItemClass = AACD_ItemBase::StaticClass();
}

void AACD_ShiftManager::StartShift()
{
	if (CurrentShiftState != EACD_ShiftState::NotStarted || !CreateShiftItems())
	{
		return;
	}

	CurrentItemIndex = 0;
	if (SpawnCurrentItem())
	{
		SetShiftState(EACD_ShiftState::ItemProcessing);
	}
}

void AACD_ShiftManager::SubmitCurrentItem()
{
	if (CurrentShiftState != EACD_ShiftState::ItemProcessing || !IsValid(CurrentItem))
	{
		return;
	}

	SetShiftState(EACD_ShiftState::ItemTransition);

	// TODO: здесь запускать закрытие шлюза и скрытие документации.
	// После появления анимации AdvanceToNextItem следует вызывать по её завершении.
	AdvanceToNextItem();
}

void AACD_ShiftManager::FinishShift()
{
	if (CurrentShiftState != EACD_ShiftState::ReadyToFinish)
	{
		return;
	}

	SetShiftState(EACD_ShiftState::Finished);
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

	const FTransform SpawnTransform(SpawnRotation, SpawnPoint);
	CurrentItem = World->SpawnActorDeferred<AACD_ItemBase>(ItemClass, SpawnTransform);
	if (!CurrentItem)
	{
		UE_LOG(LogTemp, Error, TEXT("AACD_ShiftManager: failed to spawn item at index %d."), CurrentItemIndex);
		return false;
	}

	CurrentItem->SetItemData(ShiftItems[CurrentItemIndex]);
	AssignRandomInspectorProfile();
	UGameplayStatics::FinishSpawningActor(CurrentItem, SpawnTransform);

	OnCurrentItemChanged.Broadcast(CurrentItem);
	return true;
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
	if (SpawnCurrentItem())
	{
		SetShiftState(EACD_ShiftState::ItemProcessing);
	}
	else
	{
		// Не оставляем игрока навсегда в ItemTransition при ошибке спавна.
		SetShiftState(EACD_ShiftState::ReadyToFinish);
	}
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

	CurrentItem->SetInspectorProfile(*Profile);
	return true;
}
