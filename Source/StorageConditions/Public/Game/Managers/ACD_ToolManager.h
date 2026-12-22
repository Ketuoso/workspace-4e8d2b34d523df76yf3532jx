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

	AActor* GetToolByIndex(int32 IndexTool) { return Tools[IndexTool]; }
	int32 GetIndexByTool(AActor* InTool) { return Tools.Find(InTool); }
	AActor* GetNextTool(int32 IndexTool);
	AActor* GetPreviuosTool(int32 IndexTool);

protected:

	virtual void BeginPlay() override;

private:

	UPROPERTY(EditAnywhere) TArray<AActor*> Tools;
};
