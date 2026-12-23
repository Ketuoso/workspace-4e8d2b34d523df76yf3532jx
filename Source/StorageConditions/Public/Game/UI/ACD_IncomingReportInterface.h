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

class STORAGECONDITIONS_API IACD_IncomingReportInterface
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Incoming Report")
	void SetIncomingReportData(const FACD_IncomingReportData& ReportData);
};
