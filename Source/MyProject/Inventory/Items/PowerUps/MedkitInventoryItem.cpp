#include "Inventory/Items/PowerUps/MedkitInventoryItem.h"
#include "Characters/MyPlayerCharacter.h"
#include "Components/CharacterComponents/CharacterAttributesComponent.h"

UMedkitInventoryItem::UMedkitInventoryItem()
{
	bIsConsumable = true;
}

bool UMedkitInventoryItem::Consume_Implementation(AMyPlayerCharacter* ConsumeTarget)
{
	if (ConsumeTarget == nullptr)
	{
		return false;
	}

	// ДЗ №10: аптечку лечим через атрибуты персонажа (лекция Recording 19).
	if (UCharacterAttributesComponent* Attributes = ConsumeTarget->GetCharacterAttributesComponent())
	{
		Attributes->RestoreHealth(HealthToRestore);
	}
	return true;
}
