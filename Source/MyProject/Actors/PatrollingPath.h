// Маршрут патрулирования: упорядоченный список точек + режим обхода (ДЗ №8).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Types/MyProjectTypes.h"
#include "PatrollingPath.generated.h"

class APatrolPoint;

UCLASS()
class MYPROJECT_API APatrollingPath : public AActor
{
	GENERATED_BODY()

public:
	APatrollingPath();

	/**
	 * Точки маршрута. Константная ссылка — индекс и направление обхода хранит компонент,
	 * сам ассет на карте менять нельзя.
	 * Instanced: точки создаются прямо внутри маршрута (как компоненты), а не расставляются отдельно на карте.
	 */
	const TArray<APatrolPoint*>& GetPatrolPoints() const { return PatrolPoints; }

	EPatrollingType GetPatrollingType() const { return PatrollingType; }

	/** Точки маршрута — отдельные акторы на карте, расставляются вручную */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Patrol")
	TArray<TObjectPtr<APatrolPoint>> PatrolPoints;

	/** Circle — по кругу, PingPong — маятник (направление меняется на концах маршрута) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Patrol")
	EPatrollingType PatrollingType = EPatrollingType::Circle;
};
