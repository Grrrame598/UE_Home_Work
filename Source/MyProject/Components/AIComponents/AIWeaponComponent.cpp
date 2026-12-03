#include "Components/AIComponents/AIWeaponComponent.h"

#include "Actors/Equipment/BaseWeapon.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Types/MyProjectTypes.h"

UAIWeaponComponent::UAIWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UAIWeaponComponent::BeginPlay()
{
	Super::BeginPlay();

	if (bEquipOnStart)
	{
		Equip();
	}
}

void UAIWeaponComponent::Equip()
{
	if (IsValid(CurrentWeapon) || !IsValid(WeaponClass))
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

	CurrentWeapon = GetWorld()->SpawnActor<ABaseWeapon>(WeaponClass, Character->GetActorTransform(), SpawnParams);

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
