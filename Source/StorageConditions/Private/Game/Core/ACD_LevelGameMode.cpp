// Ketuoso Games


#include "Game/Core/ACD_LevelGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Game/Managers/ACD_ShiftManager.h"
#include "Game/Managers/ACD_ToolManager.h"

void AACD_LevelGameMode::BeginPlay()
{
	Super::BeginPlay();

	GetShiftManager();
	GetToolManager();
}

AACD_ShiftManager* AACD_LevelGameMode::GetShiftManager()
{
	if (!ShiftManager)
	{
		ShiftManager = Cast<AACD_ShiftManager>(UGameplayStatics::GetActorOfClass(GetWorld(), AACD_ShiftManager::StaticClass()));
	}

	return ShiftManager;
}

AACD_ToolManager* AACD_LevelGameMode::GetToolManager()
{
	if (!ToolManager)
	{
		ToolManager = Cast<AACD_ToolManager>(UGameplayStatics::GetActorOfClass(GetWorld(), AACD_ToolManager::StaticClass()));
	}

	return ToolManager;
}
