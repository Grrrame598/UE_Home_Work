// Общие типы и константы для системы оружия (ДЗ №5 «Пистолет»).

#pragma once

#include "CoreMinimal.h"
#include "MyProjectTypes.generated.h"

/**
 * Канал трассировки для пуль.
 * Создаётся в Project Settings -> Collision -> Trace Channels: "Bullet".
 * Project Settings пишет его в DefaultEngine.ini как ECC_GameTraceChannel1.
 */
#define ECC_Bullet ECC_GameTraceChannel1

/** Сокет на скелете персонажа, к которому крепится оружие (правая кисть) */
const FName SocketCharacterWeapon = FName("CharacterWeaponSocket");

/** Сокет у бедра: сюда вешается пистолет в кабуре (кость thigh_r) */
const FName SocketCharacterSideArm = FName("CharacterSideArmSocket");

/** Сокет на спине: сюда вешается винтовка за спиной (кость spine_03) */
const FName SocketCharacterBack = FName("CharacterBackSocket");

/** Имя параметра Niagara, куда передаём конец трассы пули */
const FName FXParamTraceEnd = FName("TraceEnd");

/** Тип экипируемого предмета. По нему AnimBP выбирает позу персонажа */
UENUM(BlueprintType)
enum class EEquipableItemType : uint8
{
	None,
	Pistol,
	/** Автомат: есть подствольник с альтернативным выстрелом снарядом */
	Rifle
};

/** Откуда производится выстрел (рекомендация из задания: два типа выстрелов) */
UENUM(BlueprintType)
enum class EShotOrigin : uint8
{
	/** Из камеры игрока — стреляем туда, куда смотрит прицел */
	Camera,
	/** Из дула оружия — стреляем по направлению ствола */
	Muzzle
};

/**
 * Команды (свой-чужой) для UAIPerceptionComponent::DetectionByAffiliation.
 * Курс использует ту же схему: IGenericTeamAgentInterface на персонажах,
 * а Sight-конфиг фильтрует по вражде, а не по типу актора.
 */
UENUM()
enum class ETeamID : uint8
{
	NoTeam = 0,
	Player = 1,
	/** Бот ДЗ-8. Второе значение понадобится, если появится второй отряд */
	Enemy = 2
};

/** Как бот обходит патрульный маршрут (свойство APatrollingPath) */
UENUM()
enum class EPatrollingType : uint8
{
	/** По кругу: после последней точки идём в первую (поведение из лекции) */
	Circle,
	/** Маятник: доходим до конца и идём обратно, меняя направление */
	PingPong
};