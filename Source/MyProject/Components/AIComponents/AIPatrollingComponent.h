// Компонент патрулирования: хранит маршрут и помнит, куда идти дальше (ДЗ №8).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AIPatrollingComponent.generated.h"

class APatrollingPath;
class APatrolPoint;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UAIPatrollingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAIPatrollingComponent();

	/** Есть ли у бота заданный маршрут с непустым списком точек */
	UFUNCTION(BlueprintCallable, Category = "Patrol")
	bool CanPatrol() const;

	/**
	 * Первая точка для старта: ближайшая к текущему положению владельца.
	 * Нужна при спавне — иначе бот всегда бежит к нулевой точке через половину карты.
	 */
	UFUNCTION(BlueprintCallable, Category = "Patrol")
	FVector SelectClosestWaypoint();

	/** Следующая точка по порядку с учётом режима Circle/PingPong */
	UFUNCTION(BlueprintCallable, Category = "Patrol")
	FVector SelectNextWaypoint();

protected:
	/**
	 * Маршрут патрулирования (ставится на BP-персонаже в редакторе).
	 * EditDefaultsOnly: маршрут выставляется в defaults BP_AIBot, а не на инстансе карты.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Patrol")
	TObjectPtr<APatrollingPath> PatrollingPath;

	/** Индекс точки, к которой идём сейчас */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Patrol")
	int32 CurrentWaypointIndex = 0;

	/** Направление обхода для PingPong: +1 вперёд, -1 назад. Для Circle всегда +1 */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Patrol")
	int32 PingPongDirection = 1;

private:
	/** Общая точка выхода для SelectNextWaypoint: трансформ точки по индексу в мировых координатах */
	FVector GetWaypointLocation(int32 Index) const;
};
