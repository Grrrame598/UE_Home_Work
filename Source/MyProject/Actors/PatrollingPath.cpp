#include "Actors/PatrollingPath.h"

#include "Actors/PatrolPoint.h"
#include "Types/MyProjectTypes.h"

APatrollingPath::APatrollingPath()
{
	// Корень нужен, чтобы маршрут (вместе с точками-инстансами) двигался за актёром на карте
	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);
}
