#include "Inventory/Items/InventoryItem.h"
#include "Actors/Interactive/Pickables/PickableItem.h"

void UInventoryItem::Initialize(const FName& ItemId, const FInventoryItemDescription& DescriptionIn)
{
	DataTableID = ItemId;
	Description = DescriptionIn;
	bInitialized = true;
}

bool UInventoryItem::Consume_Implementation(AMyPlayerCharacter* ConsumeTarget)
{
	// База — нерасходуемый предмет: потребить нельзя. Наследники (Medkit/Adrenaline) переопределяют.
	return false;
}

void UInventoryItem::CopyStateToPickable_Implementation(APickableItem* Pickable)
{
	if (Pickable == nullptr)
	{
		return;
	}
	// По умолчанию переносим только количество штук — на данный момент это единственное внутреннее
	// поле. Оружие (WeaponInventoryItem) переопределяет метод и добавляет патроны в магазине.
	Pickable->SetPickableCount(Count);
}

void UInventoryItem::InitFromPickable_Implementation(APickableItem* Pickable)
{
	if (Pickable == nullptr)
	{
		return;
	}
	Count = Pickable->GetPickableCount();
}
