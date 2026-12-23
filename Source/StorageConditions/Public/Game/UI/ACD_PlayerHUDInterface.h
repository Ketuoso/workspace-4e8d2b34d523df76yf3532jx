// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ACD_PlayerHUDInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UACD_PlayerHUDInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class STORAGECONDITIONS_API IACD_PlayerHUDInterface
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "HUD")
	void SetInteractionText(const FText& NewInteractionText);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "HUD")
	void SetToolNavigation(
		const FText& PreviousToolName,
		const FText& CurrentToolName,
		const FText& NextToolName,
		bool bCanNavigate);
};
