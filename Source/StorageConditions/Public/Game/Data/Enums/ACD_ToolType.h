// Ketuoso Games

#pragma once

#include "CoreMinimal.h"
#include "ACD_ToolType.generated.h"

UENUM(BlueprintType)
enum class EACD_ToolType : uint8
{
	None, // Обычный интерактивный объект без смены рабочего инструмента.
	Workbench, // Рабочий стол — базовый инструмент.
	Screen, // Компьютер — место для внесения данных об осмотре.
	IncomingReport, // Планшетка — просмотр документации.
	Lamp, // Лампа — место для осмотра предмета.
	Scales // Весы — место для взвешивания объекта.
};
