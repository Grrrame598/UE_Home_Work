#include "Actors/Interactive/Pickables/PickablePowerups.h"
#include "Components/StaticMeshComponent.h"
#include "Inventory/Items/InventoryItem.h"
#include "Inventory/Items/InventoryItemData.h"
#include "Characters/MyPlayerCharacter.h"

APickablePowerups::APickablePowerups()
{
	// Меш на земле — тот же корневой MeshComponent из APickableItem (BP задаёт SM_Medkit/SM_Adrenaline).
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void APickablePowerups::Interact_Implementation(AMyPlayerCharacter* Caller)
{
	if (Caller == nullptr)
	{
		return;
	}

	const FInventoryItemTableRow* ItemData = FInventoryItemDataUtils::FindInventoryItemData(DataTableID);
	if (ItemData == nullptr || ItemData->InventoryItemClass == nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("[PickablePowerups] Нет строки '%s' в DT_InventoryItemList"), *DataTableID.ToString());
		return;
	}

	UInventoryItem* Item = NewObject<UInventoryItem>(Caller, ItemData->InventoryItemClass);
	Item->Initialize(DataTableID, ItemData->InventoryItemDescription);
	Item->InitFromPickable(this);

	if (Caller->PickUpItem(Item))
	{
		Destroy();
	}
}
