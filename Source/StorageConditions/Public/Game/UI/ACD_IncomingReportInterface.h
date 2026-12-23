// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Game/Data/ACD_GameData.h"
#include "ACD_IncomingReportInterface.generated.h"

UINTERFACE(MinimalAPI)
class UACD_IncomingReportInterface : public UInterface
{
	GENERATED_BODY()
};

// Реализуется непосредственно в WBP_IncomingReport.
class STORAGECONDITIONS_API IACD_IncomingReportInterface
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Incoming Report")
	void SetInspectorProfile(const FACD_InspectorProfile& InspectorProfile);
};
