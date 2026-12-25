// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ACD_ScalesWidgetInterface.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UACD_ScalesWidgetInterface : public UInterface
{
	GENERATED_BODY()
};

class STORAGECONDITIONS_API IACD_ScalesWidgetInterface
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Scales")
	void SetScalesStatus(const FText& StatusText);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Scales")
	void SetScalesWeight(float MassGrams, const FText& MassText);
};
