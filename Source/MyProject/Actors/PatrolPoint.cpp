#include "Actors/PatrolPoint.h"

#include "Components/BillboardComponent.h"

APatrolPoint::APatrolPoint()
{
	// Корень — чтобы точку можно было двигать целиком в редакторе
	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	SpriteComponent = CreateDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	SpriteComponent->SetupAttachment(SceneRoot);
	SpriteComponent->SetHiddenInGame(true);
	// Гасим коллизию: маркер не должен перехватывать трассы и оверлапы (например, поиск укрытий)
	SpriteComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
