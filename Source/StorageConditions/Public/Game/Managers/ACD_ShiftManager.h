// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/Data/ACD_GameData.h"
#include "ACD_ShiftManager.generated.h"

class AACD_ItemBase;

UENUM(BlueprintType)
enum class EACD_ShiftState : uint8
{
	None, // Стадия смены не назначена.
	NotStarted, // Предмета нет. Доступна только кнопка «Начать смену».
	ItemProcessing, // Предмет получен. Доступны инструменты, документация и ПК.
	ItemTransition, // Отчёт отправлен, текущий предмет заменяется. Взаимодействия заблокированы.
	ReadyToFinish, // Все предметы обработаны. Доступна только кнопка «Завершить смену».
	Finished // Смена закрыта. Рабочие взаимодействия отключены, показан итог.
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FACD_OnShiftStateChanged, EACD_ShiftState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FACD_OnCurrentItemChanged, AACD_ItemBase*, NewItem);

UCLASS()
class STORAGECONDITIONS_API AACD_ShiftManager : public AActor
{
	GENERATED_BODY()

public:

	AACD_ShiftManager();

	UFUNCTION(BlueprintPure, Category = "Shift")
	EACD_ShiftState GetShiftState() const { return CurrentShiftState; }

	UFUNCTION(BlueprintPure, Category = "Shift")
	AACD_ItemBase* GetCurrentItem() const { return CurrentItem; }

	UFUNCTION(BlueprintPure, Category = "Shift")
	FVector GetSpawnPoint() const { return SpawnPoint; }

	UFUNCTION(BlueprintCallable, Category = "Shift")
	void StartShift();

	UFUNCTION(BlueprintCallable, Category = "Shift")
	void SubmitCurrentItem();

	UFUNCTION(BlueprintCallable, Category = "Shift")
	void FinishShift();

	UFUNCTION(BlueprintCallable, Category = "Shift")
	void RestartLevel();

	UPROPERTY(BlueprintAssignable, Category = "Shift")
	FACD_OnShiftStateChanged OnShiftStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Shift")
	FACD_OnCurrentItemChanged OnCurrentItemChanged;

private:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift", meta = (AllowPrivateAccess = "true"))
	EACD_ShiftState CurrentShiftState = EACD_ShiftState::NotStarted;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<AACD_ItemBase> CurrentItem = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "Shift")
	int32 CurrentItemIndex = 0;

	UPROPERTY(Transient)
	TArray<FACD_AnomalyData> ShiftItems;

	UPROPERTY(EditAnywhere, Category = "Data")
	TObjectPtr<UDataTable> AnomalyData = nullptr;

	UPROPERTY(EditAnywhere, Category = "Data")
	TObjectPtr<UDataTable> InspectorData = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Spawn")
	TSubclassOf<AACD_ItemBase> ItemClass;

	UPROPERTY(EditAnywhere, Category = "Spawn")
	FVector SpawnPoint = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "Spawn")
	FRotator SpawnRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, Category = "Shift", meta = (ClampMin = "1"))
	int32 MaxItemsPerShift = 3;

	void SetShiftState(EACD_ShiftState NewState);
	bool CreateShiftItems();
	bool SpawnCurrentItem();
	void AdvanceToNextItem();
	bool AssignRandomInspectorProfile();
};
