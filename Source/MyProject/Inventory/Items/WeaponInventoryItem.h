// ДЗ №10: инвентарный предмет «оружие». Хранит класс актора-оружия, который
// экипируется, когда предмет используется (лекция Recording 22-23).

#pragma once

#include "CoreMinimal.h"
#include "Inventory/Items/InventoryItem.h"
#include "WeaponInventoryItem.generated.h"

class AEquipableItem;

UCLASS()
class MYPROJECT_API UWeaponInventoryItem : public UInventoryItem
{
	GENERATED_BODY()

public:
	UWeaponInventoryItem();

	/** Класс актора-оружия, который надевается на персонажа */
	UFUNCTION(BlueprintPure, Category = "Weapon")
	TSubclassOf<AEquipableItem> GetEquipWeaponClass() const { return EquipWeaponClass; }

	void SetEquipWeaponClass(TSubclassOf<AEquipableItem> WeaponClass) { EquipWeaponClass = WeaponClass; }

protected:
	/** Класс актора-оружия (BP_Pistol, BP_Rifle и т.п.) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TSubclassOf<AEquipableItem> EquipWeaponClass;
};
