// ДЗ №10: строка DataTable предметов + хелпер поиска (по лекции Recording 13).
// Таблица DT_InventoryItemList (Engine/DataTable, RowStruct = FInventoryItemTableRow).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Inventory/Items/InventoryItem.h"
#include "InventoryItemData.generated.h"

class APickableItem;

/**
 * Строка DataTable: какой актор спавнить на земле, какой объект класть в инвентарь
 * и как он называется/выглядит.
 */
USTRUCT(BlueprintType)
struct FInventoryItemTableRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Актор-пикап, который лежит на сцене (BP_PickableMedkit и т.п.) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	TSubclassOf<APickableItem> PickableActorClass;

	/** Класс инвентарного объекта (UMedkitInventoryItem, UWeaponInventoryItem...) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	TSubclassOf<UInventoryItem> InventoryItemClass;

	/** Имя и иконка для UI */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FInventoryItemDescription InventoryItemDescription;

	/** Ценность — по ней сортируется инвентарь (ДЗ №10 шаг 5) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 Value = 0;

	/** Порядок/категория для сортировки: 0 — оружие, 1 — расходники и т.п. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	int32 SortCategory = 0;
};

/** Утилиты поиска строки в DataTable предметов */
class MYPROJECT_API FInventoryItemDataUtils
{
public:
	/** Найти строку по DataTableID; nullptr, если таблицы/строки нет */
	static const FInventoryItemTableRow* FindInventoryItemData(const FName& ItemId);

	/** Имя ассета DataTable по умолчанию — /Game/GameCode/Core/Data/DataTables/DT_InventoryItemList */
	static const UDataTable* GetInventoryItemDataTable();
};
