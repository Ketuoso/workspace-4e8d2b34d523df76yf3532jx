// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "ACD_ToolType.generated.h"

UENUM(BlueprintType)
enum class EACD_ToolType : uint8
{
	None,
	Workbench,
	Screen,
	Lamp,
	Scales
};
