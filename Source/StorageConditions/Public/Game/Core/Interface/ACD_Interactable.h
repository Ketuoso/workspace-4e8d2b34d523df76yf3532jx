
#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ACD_Interactable.generated.h"

class AACD_PlayerController;

class UACD_ToolType;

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

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable) void Interact(AACD_PlayerController* Interactor);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable) bool CanInteract(AACD_PlayerController* Interactor);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable) FText GetInteractionText(AACD_PlayerController* Interactor);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable) void GetInspectorPoint(FVector& OutTargetLocation, FRotator& OutTargetRotation);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable) void GetInspectionPoint(FVector& OutTargetLocation, FRotator& OutTargetRotation);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable) void MoveItemToLocation(FVector TargetLocation, FRotator TargetRotation);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable) void Activated(AACD_PlayerController* Interactor);
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable) void Deactivated(AACD_PlayerController* Interactor);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable) EACD_ToolType GetToolType();
};
