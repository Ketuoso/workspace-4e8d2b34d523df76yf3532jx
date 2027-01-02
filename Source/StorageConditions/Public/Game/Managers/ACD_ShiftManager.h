#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/Data/ACD_GameData.h"
#include "Game/Interaction/ACD_InspectorObservationGenerator.h"
#include "ACD_ShiftManager.generated.h"

class AACD_ItemBase;
class AACD_PneumaticTube;
class AACD_StorageRack;
class UACD_SaveGame;
struct FACD_ItemSaveData;

UENUM(BlueprintType)
enum class EACD_ShiftState : uint8
{
	None, NotStarted, ItemProcessing, ItemTransition, ReadyToFinish, Finished
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FACD_OnShiftStateChanged, EACD_ShiftState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FACD_OnCurrentItemChanged, AACD_ItemBase*, NewItem);

UCLASS()
class STORAGECONDITIONS_API AACD_ShiftManager : public AActor
{
	GENERATED_BODY()

public:
	AACD_ShiftManager();
	UFUNCTION(BlueprintPure, Category = "Shift") EACD_ShiftState GetShiftState() const { return CurrentShiftState; }
	UFUNCTION(BlueprintPure, Category = "Shift") AACD_ItemBase* GetCurrentItem() const { return CurrentItem; }
	UFUNCTION(BlueprintPure, Category = "Data") UDataTable* GetAnomalyDefinitions() const { return AnomalyDefinitions; }
	UFUNCTION(BlueprintPure, Category = "Data") UDataTable* GetPropertyDefinitions() const { return PropertyDefinitions; }
	UFUNCTION(BlueprintPure, Category = "Shift") FVector GetSpawnPoint() const;
	UFUNCTION(BlueprintPure, Category = "Shift") FTransform GetItemSpawnTransform() const;
	UFUNCTION(BlueprintCallable, Category = "Shift") void StartShift();
	UFUNCTION(BlueprintCallable, Category = "Shift") void SubmitCurrentItem();
	UFUNCTION(BlueprintCallable, Category = "Storage") bool SubmitCurrentItemToStorage(AACD_StorageRack* Rack, int32 SlotIndex);
	UFUNCTION(BlueprintCallable, Category = "Shift") bool DestroyCurrentItem();
	UFUNCTION(BlueprintCallable, Category = "Shift") void FinishShift();
	// Закрывает экран итогов и сразу запускает следующую смену.
	UFUNCTION(BlueprintCallable, Category = "Shift") void ContinueAfterShift();
	UFUNCTION(BlueprintCallable, Category = "Shift") void RestartLevel();

	UFUNCTION(BlueprintPure, Category = "Shift|Summary") FACD_ShiftSummaryData GetLastShiftSummary() const { return LastShiftSummary; }
	UFUNCTION(BlueprintPure, Category = "Shift|Economy") int64 GetAccountBalance() const { return AccountBalance; }
	UFUNCTION(BlueprintPure, Category = "Shift") int32 GetShiftsPerCycle() const { return ShiftsPerCycle; }
	UFUNCTION(BlueprintPure, Category = "Shift") int32 GetCycleShiftNumber() const;

	bool CaptureSaveData(UACD_SaveGame& OutSave, FText& OutError) const;
	bool RestoreSaveData(const UACD_SaveGame& SaveData, FText& OutError);

	UPROPERTY(BlueprintAssignable, Category = "Shift") FACD_OnShiftStateChanged OnShiftStateChanged;
	UPROPERTY(BlueprintAssignable, Category = "Shift") FACD_OnCurrentItemChanged OnCurrentItemChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift", meta = (AllowPrivateAccess = "true")) EACD_ShiftState CurrentShiftState = EACD_ShiftState::NotStarted;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift", meta = (AllowPrivateAccess = "true")) TObjectPtr<AACD_ItemBase> CurrentItem = nullptr;
	UPROPERTY(VisibleAnywhere, Category = "Shift") int32 CurrentItemIndex = 0;
	UPROPERTY(Transient) TArray<FACD_AnomalyData> ShiftItems;
	UPROPERTY(EditAnywhere, Category = "References") TObjectPtr<AACD_PneumaticTube> DeliveryTube = nullptr;
	UPROPERTY(EditAnywhere, Category = "Data") TObjectPtr<UDataTable> AnomalyData = nullptr;
	UPROPERTY(EditAnywhere, Category = "Data") TObjectPtr<UDataTable> AnomalyDefinitions = nullptr;
	UPROPERTY(EditAnywhere, Category = "Data") TObjectPtr<UDataTable> PropertyDefinitions = nullptr;
	UPROPERTY(EditAnywhere, Category = "Data") TObjectPtr<UDataTable> DocumentTextSets = nullptr;
	UPROPERTY(EditAnywhere, Category = "Data") TObjectPtr<UDataTable> InspectorData = nullptr;
	UPROPERTY(EditDefaultsOnly, Category = "Spawn") TSubclassOf<AACD_ItemBase> ItemClass;
	UPROPERTY(EditAnywhere, Category = "Spawn|Fallback") FVector SpawnPoint = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, Category = "Spawn|Fallback") FRotator SpawnRotation = FRotator::ZeroRotator;
	UPROPERTY(EditAnywhere, Category = "Shift", meta = (ClampMin = "1")) int32 MaxItemsPerShift = 3;
	UPROPERTY(EditAnywhere, Category = "Shift", meta = (ClampMin = "1")) int32 ShiftsPerCycle = 5;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Economy", meta = (AllowPrivateAccess = "true")) int64 AccountBalance = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift|Summary", meta = (AllowPrivateAccess = "true")) FACD_ShiftSummaryData LastShiftSummary;
	UPROPERTY(EditAnywhere, Category = "Document") FString RegistrationPrefix = TEXT("ПК-07");
	UPROPERTY(EditAnywhere, Category = "Document", meta = (ClampMin = "0")) int32 NextRegistrationNumber = 418;
	UPROPERTY(EditAnywhere, Category = "Document", meta = (ClampMin = "1")) int32 CurrentShiftNumber = 1;
	UPROPERTY(EditAnywhere, Category = "Document") FText FormCode;
	UPROPERTY(EditAnywhere, Category = "Document") FText DestinationDepartment;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document") FText DefaultSeizureDate;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Document") FText DefaultInspectionDate;
	UPROPERTY(EditAnywhere, Category = "Document|Inspector Observations") FACD_InspectorObservationSettings InspectorObservationSettings;

	bool bPreserveCurrentItem = false;
	void SetShiftState(EACD_ShiftState NewState);
	bool CreateShiftItems();
	bool SpawnCurrentItem();
	void BeginCurrentItemDelivery();
	void AdvanceToNextItem();
	bool AssignRandomInspectorProfile();
	void BuildIncomingReportData();
	TArray<AACD_ItemBase*> GetStoredItems() const;
	int64 GetPropertyMonetaryValue(FGameplayTag PropertyTag) const;
	int64 GetAnomalyMonetaryValue(FGameplayTag AnomalyTag) const;
	FACD_ShiftSummaryData BuildShiftSummary() const;
	void ClearStorageAfterCycle();
	AACD_ItemBase* SpawnSavedItem(const FACD_ItemSaveData& ItemSave, const FTransform& SpawnTransform);
	UFUNCTION() void HandleArrivalCompleted();
	UFUNCTION() void HandleDepartureCompleted();
};
