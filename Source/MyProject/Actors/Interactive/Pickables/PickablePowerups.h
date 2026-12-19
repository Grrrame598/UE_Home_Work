// ДЗ №10: подбираемый расходник на сцене (аптечка, адреналин).
// Аналог PickablePowerups из референса After_06_01: по DataTableID берёт строку
// из DT_InventoryItemList и кладёт предмет в инвентарь персонажу.

#pragma once

#include "CoreMinimal.h"
#include "Actors/Interactive/Pickables/PickableItem.h"
#include "PickablePowerups.generated.h"

UCLASS(Blueprintable)
class MYPROJECT_API APickablePowerups : public APickableItem
{
	GENERATED_BODY()

public:
	APickablePowerups();

	/** IInteractiveActor: подобрать расходник по E */
	virtual void Interact_Implementation(AMyPlayerCharacter* Caller) override;
};
