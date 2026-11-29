// Точка патрульного маршрута (ДЗ №8). Пустой маркер: логику обхода держит UAIPatrollingComponent.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PatrolPoint.generated.h"

class UBillboardComponent;

UCLASS()
class MYPROJECT_API APatrolPoint : public AActor
{
	GENERATED_BODY()

public:
	APatrolPoint();

protected:
	/**
	 * Визуализация точки в редакторе. Billboard не нужен в игре (Hidden in Game),
	 * но без него точки на карте не видно и расставлять маршрут неудобно.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Patrol")
	UBillboardComponent* SpriteComponent;
};
