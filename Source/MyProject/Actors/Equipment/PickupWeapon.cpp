#include "Actors/Equipment/PickupWeapon.h"

#include "Components/StaticMeshComponent.h"
#include "Net/UnrealNetwork.h"

APickupWeapon::APickupWeapon()
{
	PrimaryActorTick.bCanEverTick = false;

	// ДЗ №9: без этого Destroy() на сервере не доезжает до клиентов — пикап остаётся лежать
	bReplicates = true;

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

void APickupWeapon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(APickupWeapon, bPickedUp);
}

void APickupWeapon::MarkPickedUp()
{
	if (!HasAuthority())
	{
		return;
	}

	bPickedUp = true;
	// ДЗ №9: Destroy на сервере доезжает до клиентов репликацией (актор был bReplicates=false)
	Destroy();
}
