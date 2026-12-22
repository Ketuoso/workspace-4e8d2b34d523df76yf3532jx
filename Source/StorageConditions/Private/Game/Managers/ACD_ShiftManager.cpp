// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/Managers/ACD_ShiftManager.h"
#include "Kismet/GameplayStatics.h"
#include "Game/Core/ACD_LevelGameMode.h"
#include "Kismet/DataTableFunctionLibrary.h"
#include "Game/Items/ACD_ItemBase.h"


AACD_ShiftManager::AACD_ShiftManager()
{

	PrimaryActorTick.bCanEverTick = false;

}


void AACD_ShiftManager::BeginPlay()
{
	Super::BeginPlay();
	
}

void AACD_ShiftManager::ShiftManagerChange(EACD_ShiftState NewState)
{
	if (CurrentShiftState == NewState) return;
	CurrentShiftState = NewState;

	switch (CurrentShiftState)
	{
	case EACD_ShiftState::NotStarted:
	{
		CreateShiftItems();
		break;
	}
	case EACD_ShiftState::ItemProgressing:
	{
		SpawnItem();
		break;
	}
	case EACD_ShiftState::ItemTransition:
	{
		SpawnNextItemShift();
		break;
	}
	case EACD_ShiftState::ReadyToFinish:
	{
		// call EndShiftDelegate
		break;
	}
	case EACD_ShiftState::Finished:
	{
		AACD_LevelGameMode* GameMode = Cast<AACD_LevelGameMode>(GetWorld()->GetAuthGameMode());
		
		// UGameplayStatics::OpenLevel() Получение название текущего уровня и перещапуск его
		break;
	}
	default:
		break;
	}
}

void AACD_ShiftManager::CreateShiftItems()
{
	TArray<FName> OutRowNames;
	UDataTableFunctionLibrary::GetDataTableRowNames(AnomalyData, OutRowNames);
	CountRowsInTable = OutRowNames.Num();
	if (CountRowsInTable <= 0) return;
	for (int32 Index = 0; Index < MaxCountItemsShift - 1; Index++)
	{
		FTableRowBase TableRowBase;
		UDataTableFunctionLibrary::GetDataTableRowFromName(AnomalyData, OutRowNames[FMath::RandRange(0, CountRowsInTable - 1)], TableRowBase);
		// преобразование TableRowBase в  SACD_AnomalyData
		// ShiftItems.Add(SACD_CurrentItem)
	}
}

void AACD_ShiftManager::SpawnItem()
{
	FTransform SpawnTransorm;
	SpawnTransorm.SetLocation(SpawnPoint);

	// CurrentItem = GetWorld()->SpawnActor<AACD_ItemBase>(); заспамнить актор в SpawnPoint
	// ItemData->SetItemData = ShiftItems[CurrentItemIndex];

	BuildProfileInspector();
	// CurrentItem->GetMesh()->setStaticMesh(ItemData.MeshObject)

	// ожидание 

	// OpenDoor
	// IncomingReport->SetActorHiddenInGame(false)
	// IncomingReport->bCanInteract(true)

}

void AACD_ShiftManager::SpawnNextItemShift()
{
	// IncomingReport->SetActorHiddenInGame(true)
	// IncomingReport->bCanInteract(false)
	// CloseDoor
	// Ожидание
	// CurrentItem->DestroyActor
	// if(CurrentItemIndex + 1 <= ShiftItems.Num() - 1)
	if (CurrentItemIndex + 1 <= -1)
	{
		CurrentItemIndex = CurrentItemIndex + 1;
		SpawnItem();
		ShiftManagerChange(EACD_ShiftState::ItemProgressing);
	}
	else
	{
		ShiftManagerChange(EACD_ShiftState::ReadyToFinish);
	}
}

void AACD_ShiftManager::BuildProfileInspector()
{
	TArray<FName> OutRowNames;
	UDataTableFunctionLibrary::GetDataTableRowNames(ProfileData, OutRowNames);
	int32 LenghtProfileData = OutRowNames.Num();
	FTableRowBase TableRowBase;
	UDataTableFunctionLibrary::GetDataTableRowFromName(ProfileData, OutRowNames[FMath::RandRange(0, CountRowsInTable - 1)], TableRowBase);
	// преобразование TableRowBase в  SACD_ProfileData
	// CurrentItem->SetInspectorProfile(SACD_ProfileData)
}



