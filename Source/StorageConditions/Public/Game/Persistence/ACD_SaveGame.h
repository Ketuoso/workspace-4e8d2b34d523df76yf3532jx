// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Game/Data/ACD_GameData.h"
#include "ACD_SaveGame.generated.h"

USTRUCT()
struct FACD_ItemSaveData
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, Category = "Save")
	FACD_AnomalyData ItemData;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	FACD_InspectorProfile InspectorProfile;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	FACD_IncomingReportData IncomingReport;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	FACD_PlayerReportData PlayerReport;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	FTransform ActorTransform = FTransform::Identity;
};

USTRUCT()
struct FACD_StoredItemSaveData
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, Category = "Save")
	FACD_ItemSaveData Item;

	// Имя размещённого на карте актора стеллажа. Оно стабильно между загрузками одной карты.
	UPROPERTY(VisibleAnywhere, Category = "Save")
	FName RackName = NAME_None;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	int32 SlotIndex = INDEX_NONE;
};

UCLASS()
class STORAGECONDITIONS_API UACD_SaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 CurrentSaveVersion = 1;
	static inline const FString ProgressSlotName = TEXT("ACD_Progress");
	static constexpr int32 ProgressUserIndex = 0;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	int32 SaveVersion = CurrentSaveVersion;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	FDateTime SavedAtUtc;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	FString LevelName;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	uint8 ShiftState = 0;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	int32 CurrentShiftNumber = 1;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	int32 CurrentItemIndex = 0;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	int32 NextRegistrationNumber = 418;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	int64 AccountBalance = 0;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	FACD_ShiftSummaryData LastShiftSummary;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	TArray<FACD_AnomalyData> ShiftItems;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	bool bHasCurrentItem = false;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	FACD_ItemSaveData CurrentItem;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	TArray<FACD_StoredItemSaveData> StoredItems;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	FTransform PlayerTransform = FTransform::Identity;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	FRotator ViewRotation = FRotator::ZeroRotator;

	UPROPERTY(VisibleAnywhere, Category = "Save")
	int32 CurrentToolIndex = 0;
};
