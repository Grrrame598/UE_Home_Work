#include "Components/AIComponents/AIWeaponComponent.h"

#include "Actors/Equipment/BaseWeapon.h"
#include "Actors/Equipment/PickupWeapon.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Types/MyProjectTypes.h"
#include "Net/UnrealNetwork.h"

UAIWeaponComponent::UAIWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UAIWeaponComponent::BeginPlay()
{
	Super::BeginPlay();

	// ДЗ №9: на клиентских копиях оружие бота приезжает репликой — спавнить только на авторитете
	if (GetOwner() && !GetOwner()->HasAuthority())
	{
		return;
	}

	if (bEquipOnStart)
	{
		Equip();
	}
}

void UAIWeaponComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UAIWeaponComponent, CurrentWeapon);
}

void UAIWeaponComponent::OnRep_CurrentWeapon()
{
	// Аналог UCharacterEquipmentComponent::ApplySlot — чужая пешка/клиент: только визуал
	ACharacter* Character = Cast<ACharacter>(GetOwner());

	if (!IsValid(CurrentWeapon) || !IsValid(Character) || !IsValid(Character->GetMesh()))
	{
		return;
	}

	CurrentWeapon->OnEquipped(Character->GetMesh(), SocketCharacterWeapon);
}

void UAIWeaponComponent::Equip()
{
	EquipInternal(WeaponClass);
}

bool UAIWeaponComponent::PickupWeapon(APickupWeapon* Pickup)
{
	if (!IsValid(Pickup) || !Pickup->IsAvailable())
	{
		return false;
	}

	const TSubclassOf<ABaseWeapon> PickupClass = IsValid(Pickup->GetWeaponClass()) ? Pickup->GetWeaponClass() : WeaponClass;

	if (!HasWeapon())
	{
		EquipInternal(PickupClass);
	}

	if (!HasWeapon())
	{
		return false;
	}

	Pickup->MarkPickedUp();
	return true;
}

void UAIWeaponComponent::EquipInternal(TSubclassOf<ABaseWeapon> InWeaponClass)
{
	if (IsValid(CurrentWeapon) || !IsValid(InWeaponClass))
	{
		return;
	}

	ACharacter* Character = Cast<ACharacter>(GetOwner());

	if (!IsValid(Character) || !IsValid(Character->GetMesh()))
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = Character;
	SpawnParams.Instigator = Character;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	CurrentWeapon = GetWorld()->SpawnActor<ABaseWeapon>(InWeaponClass, Character->GetActorTransform(), SpawnParams);

	if (!IsValid(CurrentWeapon))
	{
		return;
	}

	// То же, что делает UCharacterEquipmentComponent::EquipItem — одинаковое поведение для игрока и бота
	CurrentWeapon->OnEquipped(Character->GetMesh(), SocketCharacterWeapon);
}

void UAIWeaponComponent::Fire()
{
	if (!IsValid(CurrentWeapon))
	{
		return;
	}

	// Никаких правок MakeShot/Shot под AI: контроллер владельца уже торчит в оружии,
	// поэтому трасса пойдёт из дула по направлению ствола
	CurrentWeapon->Shot();
}
