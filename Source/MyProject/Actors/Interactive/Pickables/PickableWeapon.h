// ДЗ №10: подбираемое оружие на сцене (лекция Recording 22-23: оружие попадает
// в инвентарь, а не в руки сразу). По DataTableID берёт строку из DT_InventoryItemList
// и создаёт UWeaponInventoryItem с классом актора-оружия.

#pragma once

#include "CoreMinimal.h"
#include "Actors/Interactive/Pickables/PickableItem.h"
#include "PickableWeapon.generated.h"

UCLASS(Blueprintable)
class MYPROJECT_API APickableWeapon : public APickableItem
{
	GENERATED_BODY()

public:
	APickableWeapon();

	/** IInteractiveActor: подобрать оружие в инвентарь по E */
	virtual void Interact_Implementation(AMyPlayerCharacter* Caller) override;
};
