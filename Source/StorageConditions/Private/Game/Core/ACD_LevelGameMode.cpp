// Ketuoso Games


#include "Game/Core/ACD_LevelGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Game/Managers/ACD_ShiftManager.h"
#include "Game/Managers/ACD_ToolManager.h"

void AACD_LevelGameMode::BeginPlay()
{
	Super::BeginPlay();

	AActor* FoundShiftManager = UGameplayStatics::GetActorOfClass(GetWorld(),AACD_ShiftManager::StaticClass());
	ShiftManager = Cast<AACD_ShiftManager>(FoundShiftManager);

	AActor* FoundToolManager = UGameplayStatics::GetActorOfClass(GetWorld(), AACD_ToolManager::StaticClass());
	ToolManager = Cast<AACD_ToolManager>(FoundToolManager);
	
}
