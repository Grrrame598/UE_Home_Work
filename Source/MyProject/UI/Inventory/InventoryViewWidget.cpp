#include "UI/Inventory/InventoryViewWidget.h"
#include "UI/Inventory/InventorySlotWidget.h"
#include "Components/CharacterComponents/CharacterInventoryComponent.h"
#include "Components/GridPanel.h"

void UInventoryViewWidget::InitializeViewWidget(TArray<FInventorySlot>& InventorySlots)
{
	for (FInventorySlot& Item : InventorySlots)
	{
		AddItemSlotView(Item);
	}
}

void UInventoryViewWidget::RefreshView(TArray<FInventorySlot>& InventorySlots)
{
	if (GridPanelItemSlots == nullptr)
	{
		return;
	}
	// Пересборка: старые виджеты привязаны к тем же слотам массива, но после сортировки
	// (перестановка элементов) порядок привязок устаревает — пересоздаём заново.
	GridPanelItemSlots->ClearChildren();
	InitializeViewWidget(InventorySlots);
}

void UInventoryViewWidget::AddItemSlotView(FInventorySlot& SlotToAdd)
{
	checkf(InventorySlotWidgetClass != nullptr, TEXT("UInventoryViewWidget: InventorySlotWidgetClass не задан (WBP_InventorySlot)"));
	if (GridPanelItemSlots == nullptr)
	{
		return;
	}

	UInventorySlotWidget* SlotWidget = CreateWidget<UInventorySlotWidget>(this, InventorySlotWidgetClass);
	if (SlotWidget != nullptr)
	{
		SlotWidget->InitializeItemSlot(SlotToAdd);

		const int32 CurrentSlotCount = GridPanelItemSlots->GetChildrenCount();
		const int32 CurrentSlotRow = CurrentSlotCount / ColumnCount;
		const int32 CurrentSlotColumn = CurrentSlotCount % ColumnCount;
		GridPanelItemSlots->AddChildToGrid(SlotWidget, CurrentSlotRow, CurrentSlotColumn);

		SlotWidget->UpdateView();
	}
}
