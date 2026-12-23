
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Game/Data/Enums/ACD_ToolType.h"
#include "ACD_PlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
class AACD_ShiftManager;
class AACD_ToolManager;

class AACD_PlayerCharacter;

struct FInputActionValue;

/**
 * 
 */
UCLASS()
class STORAGECONDITIONS_API AACD_PlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:

	AACD_PlayerController();

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupInputComponent() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MouseMoveAction = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> NextToolAction = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> PreviousToolAction = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> InspectItemAction = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> InputMappingContext = nullptr;

private:

	UPROPERTY(BlueprintReadOnly, Category = "Interaction", meta = (AllowPrivateAccess = "true"))
	FText InteractionPrompt;

	UPROPERTY(BlueprintReadOnly, Category = "Tools", meta = (AllowPrivateAccess = "true"))
	EACD_ToolType CurrentToolType = EACD_ToolType::None;

	void InitializeDependencies();
	void Trace();
	void ClearFocusedActor();
	void RequestToolChange(AActor* NewTool);

	void MoveToTool();
	void MoveItemToInspectionPoint();
	void SetCursorAndInputMode(bool bShowCursor);

	bool CanUseTools() const;
	bool CanSwitchTool() const;

	void Interact();
	void HandleMouseMove(const FInputActionValue& InputActionValue);
	void SelectNextTool();
	void SelectPreviousTool();
	void StartItemInspection();
	void StopItemInspection();

	UPROPERTY(Transient)
	TObjectPtr<AActor> FocusedActor = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<AActor> CurrentTool = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<AActor> Workbench = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<AACD_ShiftManager> ShiftManager = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<AACD_ToolManager> ToolManager = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<AACD_PlayerCharacter> ControlledCharacter = nullptr;

	int32 CurrentToolIndex = 0;
	bool bIsInspectingItem = false;
};
