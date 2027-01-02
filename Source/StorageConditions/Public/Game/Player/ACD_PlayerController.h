#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Game/Data/Enums/ACD_ToolType.h"
#include "ACD_PlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
class AACD_PlayerHUD;
class AACD_ShiftManager;
class AACD_ToolManager;
class AACD_PlayerCharacter;
class AACD_ItemBase;
class AACD_StorageRack;
struct FInputActionValue;
class AACD_IncomingReport;
class UACD_ShiftSummaryWidget;
class UACD_GameMenuWidget;
enum class EACD_GameMenuMode : uint8;

UCLASS()
class STORAGECONDITIONS_API AACD_PlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:
	AACD_PlayerController();

	UFUNCTION(BlueprintCallable, Category = "Tools") void ExitCurrentTool();
	UFUNCTION(BlueprintCallable, Category = "Shift") void ConfirmCurrentItemSubmission();
	UFUNCTION(BlueprintCallable, Category = "UI") void CloseIncomingReport();

	AACD_ShiftManager* GetShiftManager() const { return ShiftManager; }
	AACD_ItemBase* GetCurrentItem() const;
	void GetStorageRacks(TArray<TObjectPtr<AACD_StorageRack>>& OutRacks) const;
	bool SubmitCurrentItemToStorage(AACD_StorageRack* Rack, int32 SlotIndex);
	bool DestroyCurrentItem();
	void ContinueAfterShift();

	void NotifyIncomingReportOpened(AACD_IncomingReport* Report);
	void NotifyIncomingReportClosed(AACD_IncomingReport* Report);

	bool StartNewGameFromMenu(FText& OutError);
	bool LoadGameFromMenu(FText& OutError);
	bool SaveProgressToSlot(FText& OutMessage);
	void ClosePauseMenu();
	void ReturnToMainMenu();
	void HandleMapLoadFailed(const FText& Error);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupInputComponent() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> MoveAction = nullptr;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> MouseMoveAction = nullptr;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> InteractAction = nullptr;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> NextToolAction = nullptr;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> PreviousToolAction = nullptr;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputAction> InspectItemAction = nullptr;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input") TObjectPtr<UInputMappingContext> InputMappingContext = nullptr;
	UPROPERTY(EditDefaultsOnly, Category = "Interaction") float InteractionDistance = 300.0f;

private:
	UPROPERTY(BlueprintReadOnly, Category = "Interaction", meta = (AllowPrivateAccess = "true")) FText InteractionPrompt;
	UPROPERTY(BlueprintReadOnly, Category = "Tools", meta = (AllowPrivateAccess = "true")) EACD_ToolType CurrentToolType = EACD_ToolType::None;
	void InitializeDependencies();
	void Trace();
	void ClearFocusedActor();
	void RequestToolChange(AActor* NewTool, bool bExitAtCurrentTool = false);
	void MoveToTool();
	void MoveItemToInspectionPoint();
	void ReturnItemToCapsule();
	void SetCursorAndInputMode(bool bShowCursor);
	AACD_PlayerHUD* GetPlayerHUD() const;
	void UpdateCurrentToolPrompt();
	void UpdateHUDToolNavigation();
	FText GetToolName(const AActor* Tool) const;
	bool CanUseTools() const;
	bool CanSwitchTool() const;
	bool CanMoveFreely() const;
	void Interact();
	void HandleMove(const FInputActionValue& InputActionValue);
	void HandleMouseMove(const FInputActionValue& InputActionValue);
	void SelectNextTool();
	void SelectPreviousTool();
	void StartItemInspection();
	void StopItemInspection();
	void ShowShiftSummary();
	void HideShiftSummary();
	void ShowGameMenu(EACD_GameMenuMode Mode);
	void CloseActiveGameMenu();
	void ShowMainMenuScreen(bool bShowSplash, const FText& Error = FText::GetEmpty());
	void RestoreGameplayInputMode();
	bool RestoreProgressFromSlot(FText& OutError);
	void HandleEscapePressed();
	UFUNCTION() void HandleShiftStateChanged(EACD_ShiftState NewState);

	UPROPERTY(Transient) TObjectPtr<AActor> FocusedActor = nullptr;
	UPROPERTY(Transient) TObjectPtr<AActor> CurrentTool = nullptr;
	UPROPERTY(Transient) TObjectPtr<AActor> Workbench = nullptr;
	UPROPERTY(Transient) TObjectPtr<AACD_ShiftManager> ShiftManager = nullptr;
	UPROPERTY(Transient) TObjectPtr<AACD_ToolManager> ToolManager = nullptr;
	UPROPERTY(Transient) TObjectPtr<AACD_PlayerCharacter> ControlledCharacter = nullptr;
	UPROPERTY(Transient) TObjectPtr<AACD_IncomingReport> ActiveIncomingReport = nullptr;
	UPROPERTY(Transient) TObjectPtr<UACD_ShiftSummaryWidget> ActiveShiftSummary = nullptr;
	UPROPERTY(Transient) TObjectPtr<UACD_GameMenuWidget> ActiveGameMenu = nullptr;
	int32 CurrentToolIndex = INDEX_NONE;
	bool bIsInspectingItem = false;
	bool bInMainMenu = false;
};
