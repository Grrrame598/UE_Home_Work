#include "Inventory/Items/InventoryItemData.h"
#include "Engine/DataTable.h"

namespace
{
	// Путь к таблице предметов (создаётся скриптом/руками в редакторе).
	const TCHAR* InventoryItemTablePath = TEXT("/Game/GameCode/Core/Data/DataTables/DT_InventoryItemList.DT_InventoryItemList");
}

const UDataTable* FInventoryItemDataUtils::GetInventoryItemDataTable()
{
	return LoadObject<UDataTable>(nullptr, InventoryItemTablePath);
}

const FInventoryItemTableRow* FInventoryItemDataUtils::FindInventoryItemData(const FName& ItemId)
{
	const UDataTable* Table = GetInventoryItemDataTable();
	if (Table == nullptr)
	{
		return nullptr;
	}
	return Table->FindRow<FInventoryItemTableRow>(ItemId, TEXT("FindInventoryItemData"));
}
