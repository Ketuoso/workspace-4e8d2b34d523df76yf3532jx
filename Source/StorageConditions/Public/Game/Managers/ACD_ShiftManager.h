// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/Data/ACD_GameData.h"
#include "ACD_ShiftManager.generated.h"

class AACD_ItemBase;
class AACD_PneumaticTube;

UENUM(BlueprintType)
enum class EACD_ShiftState : uint8
{
	None,
	NotStarted,
	ItemProcessing,
	ItemTransition,
	ReadyToFinish,
	Finished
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
	FVector GetSpawnPoint() const;

	UFUNCTION(BlueprintPure, Category = "Shift")
	FTransform GetItemSpawnTransform() const;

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

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift", meta = (AllowPrivateAccess = "true"))
	EACD_ShiftState CurrentShiftState = EACD_ShiftState::NotStarted;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shift", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<AACD_ItemBase> CurrentItem = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "Shift")
	int32 CurrentItemIndex = 0;

	UPROPERTY(Transient)
	TArray<FACD_AnomalyData> ShiftItems;

	UPROPERTY(EditAnywhere, Category = "References")
	TObjectPtr<AACD_PneumaticTube> DeliveryTube = nullptr;

	UPROPERTY(EditAnywhere, Category = "Data")
	TObjectPtr<UDataTable> AnomalyData = nullptr;

	UPROPERTY(EditAnywhere, Category = "Data")
	TObjectPtr<UDataTable> InspectorData = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Spawn")
	TSubclassOf<AACD_ItemBase> ItemClass;

	UPROPERTY(EditAnywhere, Category = "Spawn|Fallback")
	FVector SpawnPoint = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "Spawn|Fallback")
	FRotator SpawnRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, Category = "Shift", meta = (ClampMin = "1"))
	int32 MaxItemsPerShift = 3;

	UPROPERTY(EditAnywhere, Category = "Document")
	FString RegistrationPrefix = TEXT("ПК-07");

	UPROPERTY(EditAnywhere, Category = "Document", meta = (ClampMin = "0"))
	int32 NextRegistrationNumber = 418;

	UPROPERTY(EditAnywhere, Category = "Document", meta = (ClampMin = "1"))
	int32 CurrentShiftNumber = 1;

	UPROPERTY(EditAnywhere, Category = "Document")
	FText FormCode;

	UPROPERTY(EditAnywhere, Category = "Document")
	FText DestinationDepartment;

	UPROPERTY(EditAnywhere, Category = "Document")
	FText DefaultSeizureDate;

	UPROPERTY(EditAnywhere, Category = "Document")
	FText DefaultInspectionDate;

	UPROPERTY(EditAnywhere, Category = "Document|Header")
	TArray<FText> IncorrectFormCodes;

	UPROPERTY(EditAnywhere, Category = "Document|Header")
	TArray<FText> IncorrectDestinationDepartments;

	UPROPERTY(EditAnywhere, Category = "Document|Anomaly")
	FText NoAnomalyActivity;

	UPROPERTY(EditAnywhere, Category = "Document|Anomaly")
	FText NoAnomalyBasis;

	UPROPERTY(EditAnywhere, Category = "Document|Anomaly")
	FText MissedAnomalyActivity;

	UPROPERTY(EditAnywhere, Category = "Document|Anomaly")
	FText MissedAnomalyBasis;

	UPROPERTY(EditAnywhere, Category = "Document|Anomaly")
	FText FalseAnomalyActivity;

	UPROPERTY(EditAnywhere, Category = "Document|Anomaly")
	FText DefaultAnomalyBasis;

	UPROPERTY(EditAnywhere, Category = "Document|Errors", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WrongFormChance = 0.08f;

	UPROPERTY(EditAnywhere, Category = "Document|Errors", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WrongDestinationChance = 0.08f;

	UPROPERTY(EditAnywhere, Category = "Document|Errors", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WrongConclusionChance = 0.20f;

	UPROPERTY(EditAnywhere, Category = "Document|Errors", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WrongSignatureChance = 0.12f;

	UPROPERTY(EditAnywhere, Category = "Document|Errors", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PartialCircumstancesChance = 0.30f;

	UPROPERTY(EditAnywhere, Category = "Document|Errors", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LocationOnlyCircumstancesChance = 0.15f;

	UPROPERTY(EditAnywhere, Category = "Document|Errors", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MissedAnomalyChance = 0.35f;

	UPROPERTY(EditAnywhere, Category = "Document|Errors", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FalseAnomalyChance = 0.10f;

	void SetShiftState(EACD_ShiftState NewState);
	bool CreateShiftItems();
	bool SpawnCurrentItem();
	void BeginCurrentItemDelivery();
	void AdvanceToNextItem();
	bool AssignRandomInspectorProfile();
	void BuildIncomingReportData();
	void ApplyDocumentVariations(FACD_IncomingReportData& ReportData);
	FText GetRandomTextVariant(const TArray<FText>& Variants, const FText& Fallback) const;
	FText GetRandomSignature(FName ExcludedInspectorID, const FText& Fallback) const;

	UFUNCTION()
	void HandleArrivalCompleted();

	UFUNCTION()
	void HandleDepartureCompleted();
};
