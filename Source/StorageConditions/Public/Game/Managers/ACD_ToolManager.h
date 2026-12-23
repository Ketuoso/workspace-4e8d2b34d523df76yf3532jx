// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ACD_ToolManager.generated.h"

class AACD_ToolBase;

UCLASS()
class STORAGECONDITIONS_API AACD_ToolManager : public AActor
{
	GENERATED_BODY()
	
public:

	AACD_ToolManager();

	UFUNCTION(BlueprintPure, Category = "Tools")
	AActor* GetToolByIndex(int32 ToolIndex) const;

	UFUNCTION(BlueprintPure, Category = "Tools")
	int32 GetToolIndex(const AActor* Tool) const;

	UFUNCTION(BlueprintPure, Category = "Tools")
	AActor* GetNextTool(int32 CurrentToolIndex) const;

	UFUNCTION(BlueprintPure, Category = "Tools")
	AActor* GetPreviousTool(int32 CurrentToolIndex) const;

private:

	// Первым указывать Workbench: контроллер использует его как базовый инструмент.
	UPROPERTY(EditAnywhere, Category = "Tools")
	TArray<TObjectPtr<AActor>> Tools;
};
