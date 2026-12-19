#include "Actors/Interactive/Pickables/PickableWeapon.h"
#include "Components/StaticMeshComponent.h"
#include "Inventory/Items/InventoryItemData.h"
#include "Inventory/Items/WeaponInventoryItem.h"
#include "Characters/MyPlayerCharacter.h"

APickableWeapon::APickableWeapon()
{
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void APickableWeapon::Interact_Implementation(AMyPlayerCharacter* Caller)
{
	if (Caller == nullptr)
	{
		return;
	}

	const FInventoryItemTableRow* ItemData = FInventoryItemDataUtils::FindInventoryItemData(DataTableID);
	if (ItemData == nullptr || ItemData->InventoryItemClass == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("[PickableWeapon] Нет строки '%s' в DT_InventoryItemList"), *DataTableID.ToString());
		return;
	}

	UWeaponInventoryItem* Weapon = NewObject<UWeaponInventoryItem>(Caller, ItemData->InventoryItemClass);
	Weapon->Initialize(DataTableID, ItemData->InventoryItemDescription);
	Weapon->InitFromPickable(this);

	if (Caller->PickUpItem(Weapon))
	{
		Destroy();
	}
}
