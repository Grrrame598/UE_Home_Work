#include "UI/Inventory/InventoryViewWidget.h"
#include "MyProject.h"
#include "UI/Inventory/InventorySlotWidget.h"
#include "Components/CharacterComponents/CharacterInventoryComponent.h"
#include "Components/GridPanel.h"
#include "Components/Button.h"
#include "Blueprint/DragDropOperation.h"
#include "Inventory/Items/InventoryItem.h"
#include "Framework/Application/SlateApplication.h"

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

bool UInventoryViewWidget::IsCursorInsideWindow() const
{
	// Геометрия user-widget'а = весь вьюпорт (AddToViewport), поэтому берём СЕТКУ слотов —
	// именно она видимое «окно» инвентаря (лог: outside=0 для броска за сетку).
	if (GridPanelItemSlots == nullptr)
	{
		return true;
	}

	const FGeometry& GridGeometry = GridPanelItemSlots->GetCachedGeometry();
	const FVector2D CursorLocal = GridGeometry.AbsoluteToLocal(FSlateApplication::Get().GetCursorPos());
	const FVector2D GridSize = GridGeometry.GetLocalSize();
	return CursorLocal.X >= 0.f && CursorLocal.Y >= 0.f && CursorLocal.X <= GridSize.X && CursorLocal.Y <= GridSize.Y;
}

bool UInventoryViewWidget::IsScreenPosOverSlots(const FVector2D& ScreenPos) const
{
	if (GridPanelItemSlots == nullptr)
	{
		return false;
	}

	// Точка броска над слотом/кнопкой — значит это НЕ выброс, а перенос/отмена внутри окна
	for (UWidget* Child : GridPanelItemSlots->GetAllChildren())
	{
		if (Child != nullptr && Child->GetCachedGeometry().IsUnderLocation(ScreenPos))
		{
			return true;
		}
	}
	return false;
}

void UInventoryViewWidget::OnSortButtonClicked()
{
	if (UCharacterInventoryComponent* Component = OwningInventoryComponent.Get())
	{
		Component->SortInventory();
	}
}

bool UInventoryViewWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	if (InOperation == nullptr)
	{
		return false;
	}

	UInventoryItem* DroppedItem = Cast<UInventoryItem>(InOperation->Payload);
	UCharacterInventoryComponent* Component = OwningInventoryComponent.Get();
	if (DroppedItem == nullptr || Component == nullptr)
	{
		return false;
	}

	const int32 SourceIndex = InOperation->Tag.IsEmpty() ? INDEX_NONE : FCString::Atoi(*InOperation->Tag);
	if (SourceIndex == INDEX_NONE)
	{
		return false;
	}

	// Слоты drop не поглотили → сюда приходит только бросок мимо сетки = выброс
	return Component->DropItem(DroppedItem, SourceIndex);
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
