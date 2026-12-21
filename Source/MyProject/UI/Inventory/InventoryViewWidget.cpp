#include "UI/Inventory/InventoryViewWidget.h"
#include "MyProject.h"
#include "UI/Inventory/InventorySlotWidget.h"
#include "Components/CharacterComponents/CharacterInventoryComponent.h"
#include "Components/GridPanel.h"
#include "Components/Button.h"

void UInventoryViewWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (SortButton != nullptr)
	{
		SortButton->OnClicked.AddUniqueDynamic(this, &UInventoryViewWidget::OnSortButtonClicked);
	}
}

FReply UInventoryViewWidget::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UInventoryViewWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Клик по окну инвентаря (в т.ч. мимо слотов) НЕ должен уходить в игру (иначе ПКМ = AltFire → граната)
	return FReply::Handled();
}

void UInventoryViewWidget::OnSortButtonClicked()
{
	if (UCharacterInventoryComponent* Component = OwningInventoryComponent.Get())
	{
		Component->SortInventory();
	}
}

void UInventoryViewWidget::InitializeViewWidget(TArray<FInventorySlot>& InventorySlots)
{
	if (GridPanelItemSlots == nullptr)
	{
		return;
	}
	// SortButton лежит в том же GridPanel (см. WBP) — на время пересборки убираем,
	// чтобы он не занял ячейку слота, и возвращаем в конец сетки.
	if (SortButton != nullptr && GridPanelItemSlots->HasChild(SortButton))
	{
		GridPanelItemSlots->RemoveChild(SortButton);
	}

	for (int32 Index = 0; Index < InventorySlots.Num(); ++Index)
	{
		AddItemSlotView(InventorySlots[Index], Index);
	}

	PlaceSortButtonAtEnd();
}

void UInventoryViewWidget::RefreshView(TArray<FInventorySlot>& InventorySlots)
{
	if (GridPanelItemSlots == nullptr)
	{
		return;
	}
	// Пересборка: старые виджеты привязаны к тем же слотам массива, но после сортировки
	// (перестановка элементов) порядок привязок устаревает — пересоздаём заново.
	// Кнопку сортировки из сетки убираем, чтобы ClearChildren её не удалил.
	if (SortButton != nullptr && GridPanelItemSlots->HasChild(SortButton))
	{
		GridPanelItemSlots->RemoveChild(SortButton);
	}
	GridPanelItemSlots->ClearChildren();
	InitializeViewWidget(InventorySlots);
}

void UInventoryViewWidget::PlaceSortButtonAtEnd()
{
	if (SortButton == nullptr || GridPanelItemSlots == nullptr || ColumnCount <= 0)
	{
		return;
	}
	if (GridPanelItemSlots->HasChild(SortButton))
	{
		return;
	}
	const int32 SlotCount = GridPanelItemSlots->GetChildrenCount();
	GridPanelItemSlots->AddChildToGrid(SortButton, SlotCount / ColumnCount, SlotCount % ColumnCount);
}

void UInventoryViewWidget::AddItemSlotView(FInventorySlot& SlotToAdd, int32 SlotIndex)
{
	checkf(InventorySlotWidgetClass != nullptr, TEXT("UInventoryViewWidget: InventorySlotWidgetClass не задан (WBP_InventorySlot)"));
	if (GridPanelItemSlots == nullptr)
	{
		return;
	}

	UInventorySlotWidget* SlotWidget = CreateWidget<UInventorySlotWidget>(this, InventorySlotWidgetClass);
	if (SlotWidget != nullptr)
	{
		SlotWidget->SetOwningInventoryComponent(OwningInventoryComponent.Get());
		SlotWidget->SetSlotIndex(SlotIndex);
		SlotWidget->InitializeItemSlot(SlotToAdd);

		const int32 CurrentSlotCount = GridPanelItemSlots->GetChildrenCount();
		const int32 CurrentSlotRow = CurrentSlotCount / ColumnCount;
		const int32 CurrentSlotColumn = CurrentSlotCount % ColumnCount;
		GridPanelItemSlots->AddChildToGrid(SlotWidget, CurrentSlotRow, CurrentSlotColumn);

		SlotWidget->UpdateView();
	}
}
