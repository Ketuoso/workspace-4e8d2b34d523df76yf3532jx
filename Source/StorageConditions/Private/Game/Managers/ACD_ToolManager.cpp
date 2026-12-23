// Ketuoso Games


#include "Game/Managers/ACD_ToolManager.h"


AACD_ToolManager::AACD_ToolManager()
{
	PrimaryActorTick.bCanEverTick = false;
}

AActor* AACD_ToolManager::GetToolByIndex(int32 ToolIndex) const
{
	return Tools.IsValidIndex(ToolIndex) ? Tools[ToolIndex].Get() : nullptr;
}

int32 AACD_ToolManager::GetToolIndex(const AActor* Tool) const
{
	for (int32 Index = 0; Index < Tools.Num(); ++Index)
	{
		if (Tools[Index].Get() == Tool)
		{
			return Index;
		}
	}

	return INDEX_NONE;
}

AActor* AACD_ToolManager::GetNextTool(int32 CurrentToolIndex) const
{
	if (Tools.IsEmpty())
	{
		return nullptr;
	}

	const int32 NextIndex = Tools.IsValidIndex(CurrentToolIndex)
		? (CurrentToolIndex + 1) % Tools.Num()
		: 0;

	return Tools[NextIndex];
}

AActor* AACD_ToolManager::GetPreviousTool(int32 CurrentToolIndex) const
{
	if (Tools.IsEmpty())
	{
		return nullptr;
	}

	const int32 PreviousIndex = Tools.IsValidIndex(CurrentToolIndex)
		? (CurrentToolIndex - 1 + Tools.Num()) % Tools.Num()
		: Tools.Num() - 1;

	return Tools[PreviousIndex];
}


