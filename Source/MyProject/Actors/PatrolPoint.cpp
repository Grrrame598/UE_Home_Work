#include "Actors/PatrolPoint.h"

APatrolPoint::APatrolPoint()
{
	// Корень — точку можно двигать целиком в редакторе
	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);
}
