// Имена ключей Blackboard (ДЗ №8).
// Ключи в BB_AIBot создаются руками в редакторе, поэтому имена нужны константами:
// расхождение "PlayerActor" / "PlayerActor " молча ломает дерево, а не падает при сборке.

#pragma once

#include "CoreMinimal.h"

namespace BlackboardKeys
{
	/** Object, обязательно: сам бот. Создаётся Blackboard-ом автоматически, но нужен в Selector-узлах */
	inline const FName SelfActor = FName("SelfActor");

	/** Object (AActor*) — текущая цель. Пишется STUFindPlayerService, читается декораторами и Shoot-сервисом */
	inline const FName PlayerActor = FName("PlayerActor");

	/** Vector — точка, куда идти. Пишется STUPatrolTask / STUChaseTargetTask / STUFindCoverTask */
	inline const FName NextLocation = FName("NextLocation");

	/** Vector — откуда прилетел урон (UAISenseConfig_Damage). Здесь побывал враг последний раз */
	inline const FName LastDamageLocation = FName("LastDamageLocation");

	/** Bool — у бота есть оружие в руках (проверяет UAIWeaponComponent) */
	inline const FName HasWeapon = FName("HasWeapon");

	/** Object (APickupWeapon*) — найденное на карте оружие (STUFindWeaponTask → STUPickupWeaponTask) */
	inline const FName WeaponPickup = FName("WeaponPickup");

	/** Bool — бот идёт по маршруту (нужен, чтобы не сбрасывать индекс waypoint на каждом входе в ветку) */
	inline const FName IsPatrolling = FName("IsPatrolling");

	/** Bool — цель потеряна из виду, идём проверять последнюю известную точку */
	inline const FName IsInvestigating = FName("IsInvestigating");

	/** Object (ACoverPoint*) — занятое укрытие, чтобы не искать его каждый тик */
	inline const FName CoverPointActor = FName("CoverPointActor");
}
