#include "Actors/Interactive/Pickables/PickableItem.h"
#include "Components/StaticMeshComponent.h"

APickableItem::APickableItem()
{
	PrimaryActorTick.bCanEverTick = false;

	// ДЗ №9-10: подбор/выброс — сетевая вещь, без репликации Destroy на сервере не доедет до клиентов
	bReplicates = true;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	SetRootComponent(MeshComponent);

	// Только видимость для Interaction-трассы, фигуру не блокируем (не мешаем персонажу проходить)
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	MeshComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	MeshComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	MeshComponent->SetGenerateOverlapEvents(false);
}
