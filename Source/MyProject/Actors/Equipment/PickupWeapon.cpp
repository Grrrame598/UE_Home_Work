#include "Actors/Equipment/PickupWeapon.h"

#include "Components/StaticMeshComponent.h"

APickupWeapon::APickupWeapon()
{
	PrimaryActorTick.bCanEverTick = false;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	SetRootComponent(MeshComponent);

	// Пикап не должен мешать боту идти: только запросы, без блокировки капсулы
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	MeshComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	MeshComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	MeshComponent->SetGenerateOverlapEvents(false);
}

void APickupWeapon::BeginPlay()
{
	Super::BeginPlay();

	bPickedUp = false;
}

void APickupWeapon::MarkPickedUp()
{
	bPickedUp = true;
	Destroy();
}
