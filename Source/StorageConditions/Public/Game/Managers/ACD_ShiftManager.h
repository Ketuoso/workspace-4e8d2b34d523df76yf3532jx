// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ACD_ShiftManager.generated.h"

class AACD_ItemBase;

UENUM(BlueprintType)
enum class EACD_ShiftState : uint8
{
	None, // Стадия смены не назначена
	NotStarted, // Предмета нет. Доступна только кнопка «Начать смену».
	ItemProgressing, // Предмет получен. Доступны инструменты, документация и ПК.
	ItemTransition, // Отчёт отправлен, старый предмет удаляется, пневмотруба доставляет следующий. Все взаимодействия временно заблокированы.
	ReadyToFinish, // Все три предмета обработаны. Доступна только кнопка «Завершить смену».
	Finished // Смена закрыта. Рабочие взаимодействия отключены, показан итог.
};

UCLASS()
class STORAGECONDITIONS_API AACD_ShiftManager : public AActor
{
	GENERATED_BODY()
	
public:	

	AACD_ShiftManager();

	EACD_ShiftState GetShiftState() { return CurrentShiftState; }
	AACD_ItemBase* GetCurrentItem() { return CurrentItem; }
	FVector GetSpawnPoint() { return SpawnPoint; }

protected:

	virtual void BeginPlay() override;

private:

	EACD_ShiftState CurrentShiftState = EACD_ShiftState::NotStarted;
	AACD_ItemBase* CurrentItem = nullptr;

	FVector SpawnPoint = FVector::ZeroVector;
	int32 CountRowsInTable = 0;
	int32 CurrentItemIndex = 0;

	// TArray<SACD_AnomalyData> ShiftItems; предметы текущей смены

	UPROPERTY(EditAnywhere) TObjectPtr<UDataTable> AnomalyData;
	UPROPERTY(EditAnywhere) TObjectPtr<UDataTable> ProfileData;
	UPROPERTY(EditAnywhere) int32 MaxCountItemsShift;

	void ShiftManagerChange(EACD_ShiftState NewState);

	void CreateShiftItems();
	void SpawnItem();
	void SpawnNextItemShift();

	void BuildProfileInspector();

};
