#include "Inventory/Items/PowerUps/AdrenalineInventoryItem.h"
#include "Characters/MyPlayerCharacter.h"
#include "Components/CharacterComponents/CharacterAttributesComponent.h"

UAdrenalineInventoryItem::UAdrenalineInventoryItem()
{
	bIsConsumable = true;
}

bool UAdrenalineInventoryItem::Consume_Implementation(AMyPlayerCharacter* ConsumeTarget)
{
	if (ConsumeTarget == nullptr)
	{
		return false;
	}

	// ДЗ №10: адреналин восстанавливает стамину (лекция Recording 19).
	if (UCharacterAttributesComponent* Attributes = ConsumeTarget->GetCharacterAttributesComponent())
	{
		Attributes->RestoreStamina(StaminaToRestore);
	}
	return true;
}
