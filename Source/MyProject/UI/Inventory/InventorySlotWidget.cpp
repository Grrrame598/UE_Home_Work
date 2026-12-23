#include "UI/Inventory/InventorySlotWidget.h"
#include "MyProject.h"
#include "Components/CharacterComponents/CharacterInventoryComponent.h"
#include "Inventory/Items/InventoryItem.h"
#include "Characters/MyPlayerCharacter.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/DragDropOperation.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "UI/Inventory/InventoryViewWidget.h"
#include "Framework/Application/SlateApplication.h"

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

	// ПКМ — использовать предмет: Consume через компонент,
	// чтобы ItemsInInventory и ItemStorage были синхронны
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		if (UCharacterInventoryComponent* Component = OwningInventoryComponent.Get())
		{
			Component->ConsumeSlot(SlotIndex);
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
	// Индекс исходного слота: по нему возвращаем/обмениваем предмет при drop
	DragOperation->Tag = FString::FromInt(SlotIndex);
	OutOperation = DragOperation;

	// Слот НЕ чистим: иначе подбор в эту ячейку по ходу drag потеряет предмет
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

	UCharacterInventoryComponent* Component = OwningInventoryComponent.Get();
	if (Component == nullptr || SlotIndex == INDEX_NONE)
	{
		return false;
	}

	const int32 SourceIndex = InOperation->Tag.IsEmpty() ? INDEX_NONE : FCString::Atoi(*InOperation->Tag);
	if (SourceIndex == INDEX_NONE)
	{
		return false;
	}

	// Дроп на свой же слот — «вернуть на место», а не выброс (MoveSlot вернул бы false → всплыло бы в окно)
	if (SourceIndex == SlotIndex)
	{
		return true;
	}

	// Перенос/обмен через компонент: слот при drag НЕ чистим (предмет до сих пор в нём)
	return Component->MoveSlot(SourceIndex, SlotIndex);
}

void UInventorySlotWidget::NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	// Причина вызова OnDragCancelled: drop никто не принял (bDropWasHandled=false).
	// Это либо отмена внутри окна (отпустили над заголовком/сеткой), либо бросок ЗА
	// пределы окна (там под курсором нет виджетов UMG → drop некому принять).
	if (LinkedSlot == nullptr || InOperation == nullptr)
	{
		return;
	}

	UInventoryItem* PayloadItem = Cast<UInventoryItem>(InOperation->Payload);
	UCharacterInventoryComponent* Component = OwningInventoryComponent.Get();
	if (PayloadItem == nullptr || Component == nullptr || SlotIndex == INDEX_NONE)
	{
		return;
	}

	// Различаем по геометрии окна: курсор вне окна — ОСОЗНАННЫЙ выброс,
	// курсор в окне — обычная отмена, предмет просто остаётся в слоте.
	const bool bOutside = IsCursorOutsideView();
	if (!bOutside)
	{
		return;
	}

	Component->DropItem(PayloadItem, SlotIndex);
}

bool UInventorySlotWidget::IsCursorOutsideView() const
{
	const UCharacterInventoryComponent* Component = OwningInventoryComponent.Get();
	const UInventoryViewWidget* View = Component != nullptr ? Component->GetViewWidget() : nullptr;
	if (View == nullptr)
	{
		return false;
	}

	return !View->IsScreenPosOverSlots(FSlateApplication::Get().GetCursorPos());
}
