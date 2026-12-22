// Ketuoso Games


#include "Game/Managers/ACD_ToolManager.h"


AACD_ToolManager::AACD_ToolManager()
{

	PrimaryActorTick.bCanEverTick = false;

}

AActor* AACD_ToolManager::GetNextTool(int32 IndexTool)
{
	IndexTool += 1;
	if (IndexTool > Tools.Num() - 1) return Tools[0];
	return Tools[IndexTool];
}

AActor* AACD_ToolManager::GetPreviuosTool(int32 IndexTool)
{
	IndexTool -= 1;
	if (IndexTool < 0) return Tools.Last();
	return Tools[IndexTool];
}


void AACD_ToolManager::BeginPlay()
{
	Super::BeginPlay();
	
}


