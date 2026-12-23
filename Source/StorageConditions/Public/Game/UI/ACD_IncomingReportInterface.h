// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Game/Data/ACD_GameData.h"
#include "ACD_IncomingReportInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UACD_IncomingReportInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class STORAGECONDITIONS_API IACD_IncomingReportInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:


	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Incoming Report")
	void SetInspectorProfile(const FACD_InspectorProfile& InspectorProfile);
};
