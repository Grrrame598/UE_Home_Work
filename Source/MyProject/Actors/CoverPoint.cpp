#include "Actors/CoverPoint.h"

#include "Components/BillboardComponent.h"

ACoverPoint::ACoverPoint()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	SpriteComponent = CreateDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	SpriteComponent->SetupAttachment(Root);
	SpriteComponent->SetHiddenInGame(true);

	// В игре укрытие не нужно ни для коллизий, ни для трасс — это чистый маркер
	SetActorEnableCollision(false);
}

bool ACoverPoint::Occupy(AActor* ByActor)
{
	if (bIsTaken)
	{
		return Occupant.Get() == ByActor;
	}

	bIsTaken = true;
	Occupant = ByActor;
	return true;
}

void ACoverPoint::Release(AActor* ByActor)
{
	// Освобождает только тот, кто занял: иначе бот, уходя, снимал бы чужую бронь
	if (Occupant.Get() != ByActor)
	{
		return;
	}

	bIsTaken = false;
	Occupant = nullptr;
}

FVector ACoverPoint::GetCoverLocation() const
{
	return GetActorLocation() - FVector(0.f, 0.f, VerticalOffset);
}
