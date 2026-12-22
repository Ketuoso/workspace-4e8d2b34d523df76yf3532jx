#pragma once

#include "CoreMinimal.h"
#include "ACD_ToolType.generated.h"

UENUM(BlueprintType)
enum class EACD_ToolType : uint8
{
	None, // Взаимодействие с обычный обьектом, можно не назначать
	Workbanch, // Рабочий стол - Базовый инструмент
	Screen, // Компьютер - место для внесения данных об осмотре.
	IncomingReport, // Планшетка - Просмотр документации
	Lamp, // Лампа - место для осмотра предмета
	Scales // Весы - место для взвешивания обьекта
};