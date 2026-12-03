// Точка маршрута патрулирования (ДЗ №8). Пустой маркер: логику обхода держит UAIPatrollingComponent.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PatrolPoint.generated.h"

UCLASS(Blueprintable)
class MYPROJECT_API APatrolPoint : public AActor
{
	GENERATED_BODY()

public:
	APatrolPoint();
};
