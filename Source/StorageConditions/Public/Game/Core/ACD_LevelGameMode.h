// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ACD_LevelGameMode.generated.h"

class AACD_ShiftManager;
class AACD_ToolManager;

/**
 * 
 */
UCLASS()
class STORAGECONDITIONS_API AACD_LevelGameMode : public AGameModeBase
{
	GENERATED_BODY()
	
public:

	AACD_ShiftManager* GetShiftManager() { return ShiftManager; }
	AACD_ToolManager* GetToolManager() { return ToolManager; }

protected:

	void BeginPlay() override;

private:

	UPROPERTY(EditAnywhere) TObjectPtr<AACD_ShiftManager> ShiftManager;
	UPROPERTY(EditAnywhere) TObjectPtr<AACD_ToolManager> ToolManager;

};
