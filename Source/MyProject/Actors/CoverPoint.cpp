#include "Actors/CoverPoint.h"

#include "Components/BillboardComponent.h"
#include "Components/BoxComponent.h"

ACoverPoint::ACoverPoint()
{
	PrimaryActorTick.bCanEverTick = false;

	// Корень — бокс: поиск укрытий идёт через OverlapMultiByObjectType по ECC_WorldStatic,
	// а USceneComponent коллизии не имеет
	UBoxComponent* Root = CreateDefaultSubobject<UBoxComponent>(TEXT("Root"));
	SetRootComponent(Root);
	Root->SetBoxExtent(FVector(50.f, 50.f, 50.f));

	SpriteComponent = CreateDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	SpriteComponent->SetupAttachment(Root);
	SpriteComponent->SetHiddenInGame(true);

	// Поиск укрытий идёт через OverlapMultiByObjectType по ECC_WorldStatic,
	// поэтому корень обязан иметь коллизию (без блокировки — маркер не должен мешать ходьбе)
	Root->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Root->SetCollisionObjectType(ECC_WorldStatic);
	Root->SetCollisionResponseToAllChannels(ECR_Ignore);
	Root->SetGenerateOverlapEvents(false);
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
