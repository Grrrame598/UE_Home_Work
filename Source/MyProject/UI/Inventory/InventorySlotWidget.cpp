#include "UI/Inventory/InventorySlotWidget.h"
#include "MyProject.h"
#include "Components/CharacterComponents/CharacterInventoryComponent.h"
#include "Inventory/Items/InventoryItem.h"
#include "Characters/MyPlayerCharacter.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/DragDropOperation.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"

void UInventorySlotWidget::InitializeItemSlot(FInventorySlot& InventorySlot)
{
	LinkedSlot = &InventorySlot;

	FInventorySlot::FInventorySlotUpdate OnInventorySlotUpdate;
	OnInventorySlotUpdate.BindUObject(this, &UInventorySlotWidget::UpdateView);
	LinkedSlot->BindOnInventorySlotUpdate(OnInventorySlotUpdate);
}

void UInventorySlotWidget::UpdateView()
{
	if (LinkedSlot == nullptr || !LinkedSlot->Item.IsValid())
	{
		SetItemIcon(nullptr);
		return;
	}

	// Иконка в FInventoryItemDescription — TSoftObjectPtr, грузим синхронно (локальный ассет)
	SetItemIcon(LinkedSlot->Item->GetDescription().Icon.LoadSynchronous());
}

void UInventorySlotWidget::SetItemIcon(UTexture2D* Icon)
{
	if (ImageItemIcon)
	{
		ImageItemIcon->SetBrushFromTexture(Icon);
	}
}

FReply UInventorySlotWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (LinkedSlot == nullptr || !LinkedSlot->Item.IsValid())
	{
		return FReply::Handled();
	}

	// ПКМ — использовать предмет (аптечка/адреналин): Consume → очистить слот
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		TWeakObjectPtr<UInventoryItem> LinkedSlotItem = LinkedSlot->Item;
		AMyPlayerCharacter* ItemOwner = Cast<AMyPlayerCharacter>(LinkedSlotItem->GetOuter());
		if (LinkedSlotItem->Consume(ItemOwner))
		{
			LinkedSlot->ClearSlot();
		}
		return FReply::Handled();
	}

	// ЛКМ — начать drag (detect ниже, в NativeOnDragDetected)
	FEventReply Reply = UWidgetBlueprintLibrary::DetectDragIfPressed(InMouseEvent, this, EKeys::LeftMouseButton);
	return Reply.NativeReply;
}

void UInventorySlotWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	if (LinkedSlot == nullptr || !LinkedSlot->Item.IsValid())
	{
		return;
	}

	UDragDropOperation* DragOperation = Cast<UDragDropOperation>(UWidgetBlueprintLibrary::CreateDragDropOperation(UDragDropOperation::StaticClass()));
	if (DragOperation == nullptr)
	{
		return;
	}

	// Визуал перетаскивания — копия виджета слота с иконкой предмета
	UInventorySlotWidget* DragWidget = CreateWidget<UInventorySlotWidget>(GetOwningPlayer(), GetClass());
	if (DragWidget != nullptr)
	{
		DragWidget->SetItemIcon(LinkedSlot->Item->GetDescription().Icon.LoadSynchronous());
		DragOperation->DefaultDragVisual = DragWidget;
	}
	DragOperation->Pivot = EDragPivot::MouseDown;
	DragOperation->Payload = LinkedSlot->Item.Get();
	OutOperation = DragOperation;

	// Слот освобождаем; если drop не удался — NativeOnDragCancelled вернёт предмет
	LinkedSlot->ClearSlot();
}

bool UInventorySlotWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	if (LinkedSlot == nullptr || InOperation == nullptr)
	{
		return false;
	}

	UInventoryItem* DroppedItem = Cast<UInventoryItem>(InOperation->Payload);
	if (DroppedItem == nullptr)
	{
		return false;
	}

	// Перенос в пустой слот (перестановкой/обменом займётся Э5-сортировка)
	if (!LinkedSlot->Item.IsValid())
	{
		LinkedSlot->Item = TWeakObjectPtr<UInventoryItem>(DroppedItem);
		LinkedSlot->Count = FMath::Max(1, LinkedSlot->Count);
		LinkedSlot->UpdateSlotState();
		return true;
	}

	return false;
}

void UInventorySlotWidget::NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	if (LinkedSlot == nullptr || InOperation == nullptr)
	{
		return;
	}

	if (LinkedSlot->Item.IsValid())
	{
		return;
	}

	// ДЗ №10 шаг 4 (СВОЁ): бросок МИМО слотов = выброс предмета в мир.
	// Компонент спорниг пикап по LineTrace и чистит слот; если не удалось — возвращаем предмет обратно.
	UCharacterInventoryComponent* Component = OwningInventoryComponent.Get();
	UInventoryItem* PayloadItem = Cast<UInventoryItem>(InOperation->Payload);
	if (Component != nullptr && SlotIndex != INDEX_NONE && Component->DropItem(PayloadItem, SlotIndex))
	{
		return;
	}

	LinkedSlot->Item = TWeakObjectPtr<UInventoryItem>(Cast<UInventoryItem>(InOperation->Payload));
	LinkedSlot->Count = FMath::Max(1, LinkedSlot->Count);
	LinkedSlot->UpdateSlotState();
}
