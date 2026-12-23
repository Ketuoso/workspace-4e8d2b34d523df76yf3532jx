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

	UFUNCTION(BlueprintPure, Category = "Managers")
	AACD_ShiftManager* GetShiftManager();

	UFUNCTION(BlueprintPure, Category = "Managers")
	AACD_ToolManager* GetToolManager();

protected:

	void BeginPlay() override;

private:

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Managers", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<AACD_ShiftManager> ShiftManager = nullptr;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Managers", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<AACD_ToolManager> ToolManager = nullptr;

};
