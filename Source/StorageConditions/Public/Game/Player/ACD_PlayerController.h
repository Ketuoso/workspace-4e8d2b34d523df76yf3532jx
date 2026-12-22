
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

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Input") TObjectPtr<UInputAction> ACD_MouseMove;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Input") TObjectPtr<UInputAction> ACD_Interact;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Input") TObjectPtr<UInputAction> ACD_NextTool;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Input") TObjectPtr<UInputAction> ACD_PreviousTool;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Input") TObjectPtr<UInputAction> ACD_LMB;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Input") TObjectPtr<UInputMappingContext> ACD_InputContext;

private:

	UPROPERTY() EACD_ToolType CurrentToolType = EACD_ToolType::None;
	EACD_ToolType LastToolType = EACD_ToolType::None;

	void Inizialization();

	void Trace();
	void RequestToolChange(EACD_ToolType NewToolType);

	void ActivatedTool(AActor* TargetTool);
	void DeactivatedTool(AActor* TargetTool);

	void MoveToTool();
	void MoveItemToInspectionPoint();

	void ShowMouseAndInputMode(bool NewVAlue);
	bool CanSwitchTool();

	void Interact();
	void MoveMouse(const FInputActionValue& InputActionValue);
	void NextTool();
	void PreviousTool();
	void StartLMB();
	void CompletedLMB();

	AActor* CurrentTraceActor = nullptr;
	AActor* LastTraceActor = nullptr;
	AActor* CurrentInteractActor = nullptr;
	AActor* Workbanch = nullptr; // указать при инициализации
	AActor* CurrentItem = nullptr;
	AACD_ShiftManager* ShiftManager = nullptr; // указать при инициализации
	AACD_ToolManager* ToolManager = nullptr; // указать при инициализации
	AACD_PlayerCharacter* OwnerCharacter = nullptr;

	int32 IndexCurrentTool = 0;
	bool Inspecting = false;
};
