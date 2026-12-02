


#include "Core/Character/FR_CharacterHunter.h"
#include "Core/Controller/FR_AIHunterController.h"

AFR_CharacterHunter::AFR_CharacterHunter()
{
	AIControllerClass = AFR_AIHunterController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}
