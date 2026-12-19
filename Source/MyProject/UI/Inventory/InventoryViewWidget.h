// ДЗ №10: окно инвентаря — сетка 4x4 из UInventorySlotWidget (лекция Recording 18).

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryViewWidget.generated.h"

struct FInventorySlot;
class UInventorySlotWidget;
class UGridPanel;

UCLASS()
class MYPROJECT_API UInventoryViewWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Построить слоты по массиву слотов компонента инвентаря */
	void InitializeViewWidget(TArray<FInventorySlot>& InventorySlots);

	/** ДЗ №10 шаг 5: пересобрать сетку после сортировки (Э5) */
	void RefreshView(TArray<FInventorySlot>& InventorySlots);

protected:
	/** В WBP_InventoryView GridPanel назвать ровно GridPanelItemSlots (BindWidget) */
	UPROPERTY(meta = (BindWidget))
	UGridPanel* GridPanelItemSlots;

	/** WBP_InventorySlot */
	UPROPERTY(EditDefaultsOnly, Category = "Inventory View Settings")
	TSubclassOf<UInventorySlotWidget> InventorySlotWidgetClass;

	/** Столбцов в сетке (4 → 4x4 при Capacity 16) */
	UPROPERTY(EditDefaultsOnly, Category = "Inventory View Settings")
	int32 ColumnCount = 4;

	/** Добавить один виджет слота в сетку и привязать к слоту массива */
	void AddItemSlotView(FInventorySlot& SlotToAdd);
};
