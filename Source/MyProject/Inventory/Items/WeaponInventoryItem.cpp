#include "Inventory/Items/WeaponInventoryItem.h"

UWeaponInventoryItem::UWeaponInventoryItem()
{
	// Оружие не расходуется по ПКМ — экипируется отдельно (Э1/Э3).
	bIsConsumable = false;
}
