#include "Actors/Interactive/Pickables/PickableItem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"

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

	// HW10: меши оружия (White_Pistol_Pickup, SM_AssaultRifle_Pickup) без простой коллизии (prims=0)
	// — свип/оверлап их не находил. Своя сфера взаимодействия решает это для всех пикапов.
	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(MeshComponent);
	InteractionSphere->InitSphereRadius(50.f);
	InteractionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionSphere->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	InteractionSphere->SetGenerateOverlapEvents(false);
}
