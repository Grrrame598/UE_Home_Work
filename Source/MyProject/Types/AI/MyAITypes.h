// Типы AI-модуля (ДЗ №8 «Behavior Tree / AI-бот»).
// Отдельный файл, чтобы AITypes можно было включать в узлы BT без затягивания тяжёлых заголовков.

#pragma once

#include "CoreMinimal.h"
#include "AITypes.generated.h"

/**
 * Команды (свой-чужой) для UAIPerceptionComponent::DetectionByAffiliation.
 * Курс использует ту же схему: IGenericTeamAgentInterface на персонажах,
 * а Sight-конфиг фильтрует по вражде, а не по типу актора.
 */
UENUM(BlueprintType)
enum class ETeamID : uint8
{
	NoTeam = 0,
	Player = 1,
	/** Бот ДЗ-8. Второе значение понадобится, если появится второй отряд */
	Enemy = 2
};

/** Как бот обходит патрульный маршрут (свойство APatrollingPath) */
UENUM(BlueprintType)
enum class EPatrollingType : uint8
{
	/** По кругу: после последней точки идём в первую (поведение из лекции) */
	Circle,
	/** Маятник: доходим до конца и идём обратно, меняя направление */
	PingPong
};
