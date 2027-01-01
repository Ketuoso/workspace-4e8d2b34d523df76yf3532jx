// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Game/Data/ACD_GameData.h"
#include "Game/UI/ACD_ItemEntryPickerWidget.h"
#include "ACD_ScreenWidget.generated.h"

class AACD_ItemBase;
class AACD_PlayerController;
class AACD_StorageRack;
class UButton;
class UComboBoxString;
class UEditableTextBox;
class UTextBlock;
class UVerticalBox;

UCLASS()
class STORAGECONDITIONS_API UACD_ScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// Сохраняет совместимость с прежней кнопкой подтверждения через PlayerController.
	UFUNCTION(BlueprintCallable, Category = "Report")
	void SubmitCurrentDecision();

private:
	UPROPERTY(Transient) TObjectPtr<AACD_PlayerController> PC = nullptr;
	UPROPERTY(Transient) TObjectPtr<AACD_ItemBase> Item = nullptr;
	UPROPERTY(Transient) TObjectPtr<UEditableTextBox> MassInput = nullptr;
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> PropertiesList = nullptr;
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> AnomaliesList = nullptr;
	UPROPERTY(Transient) TObjectPtr<UButton> AddPropertyButton = nullptr;
	UPROPERTY(Transient) TObjectPtr<UButton> AddAnomalyButton = nullptr;
	UPROPERTY(Transient) TObjectPtr<UComboBoxString> RackCombo = nullptr;
	UPROPERTY(Transient) TObjectPtr<UComboBoxString> SlotCombo = nullptr;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> RackLabel = nullptr;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> SlotLabel = nullptr;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> DestinationHint = nullptr;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> StatusText = nullptr;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> SubmitButtonText = nullptr;
	UPROPERTY(Transient) TObjectPtr<UACD_ItemEntryPickerWidget> ActivePicker = nullptr;
	UPROPERTY(Transient) TArray<TObjectPtr<AACD_StorageRack>> Racks;
	UPROPERTY() FACD_PlayerReportData Draft;

	TArray<int32> VisibleSlotIndices;

	void BuildLayout();
	void LoadDocumentAndDraft();
	void RefreshTagLists();
	void RefreshDestinationUI();
	void RefreshRacks();
	void RefreshSlots();
	void SaveDraft();
	void OpenPicker(bool bAnomalies);
	TArray<FACD_PickerEntry> CollectPropertyEntries();
	TArray<FACD_PickerEntry> CollectAnomalyEntries();
	FText GetPropertyName(FGameplayTag Tag) const;
	FText GetAnomalyName(FGameplayTag Tag) const;
	void SetStatus(const FText& Message, bool bError = false);

	UFUNCTION() void AddProperty();
	UFUNCTION() void AddAnomaly();
	UFUNCTION() void SelectStorage();
	UFUNCTION() void SelectDestroy();
	UFUNCTION() void CancelReport();
	UFUNCTION() void HandleMassChanged(const FText& NewText);
	UFUNCTION() void HandleRackChanged(FString SelectedItem, ESelectInfo::Type SelectionType);
	UFUNCTION() void HandleSlotChanged(FString SelectedItem, ESelectInfo::Type SelectionType);
};
