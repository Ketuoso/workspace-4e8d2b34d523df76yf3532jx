
#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Game/Data/Enums/ACD_ToolType.h"
#include "ACD_Interactable.generated.h"

class AACD_PlayerController;

UINTERFACE(MinimalAPI)
class UACD_Interactable : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class STORAGECONDITIONS_API IACD_Interactable
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void Interact(AACD_PlayerController* Interactor);
	virtual void Interact_Implementation(AACD_PlayerController* Interactor);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	bool CanInteract(AACD_PlayerController* Interactor);
	virtual bool CanInteract_Implementation(AACD_PlayerController* Interactor);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	FText GetInteractionText(AACD_PlayerController* Interactor);
	virtual FText GetInteractionText_Implementation(AACD_PlayerController* Interactor);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void GetInspectorPoint(FVector& OutTargetLocation, FRotator& OutTargetRotation);
	virtual void GetInspectorPoint_Implementation(FVector& OutTargetLocation, FRotator& OutTargetRotation);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void GetInspectionPoint(FVector& OutTargetLocation, FRotator& OutTargetRotation);
	virtual void GetInspectionPoint_Implementation(FVector& OutTargetLocation, FRotator& OutTargetRotation);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void MoveItemToLocation(FVector TargetLocation, FRotator TargetRotation);
	virtual void MoveItemToLocation_Implementation(FVector TargetLocation, FRotator TargetRotation);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void Activated(AACD_PlayerController* Interactor);
	virtual void Activated_Implementation(AACD_PlayerController* Interactor);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void Deactivated(AACD_PlayerController* Interactor);
	virtual void Deactivated_Implementation(AACD_PlayerController* Interactor);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	EACD_ToolType GetToolType();
	virtual EACD_ToolType GetToolType_Implementation();
};
