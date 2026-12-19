#include "Components/CharacterComponents/CharacterInventoryComponent.h"
#include "Inventory/Items/InventoryItem.h"
#include "UI/Inventory/InventoryViewWidget.h"

void UCharacterInventoryComponent::OpenViewInventory(APlayerController* PlayerController)
{
	if (!IsValid(InventoryViewWidget))
	{
		CreateViewWidget(PlayerController);
	}

	if (IsValid(InventoryViewWidget) && !InventoryViewWidget->IsVisible())
	{
		InventoryViewWidget->AddToViewport();
	}
}

void UCharacterInventoryComponent::CloseViewInventory()
{
	if (IsValid(InventoryViewWidget) && InventoryViewWidget->IsVisible())
	{
		InventoryViewWidget->RemoveFromParent();
	}
}

bool UCharacterInventoryComponent::IsViewVisible() const
{
	return IsValid(InventoryViewWidget) && InventoryViewWidget->IsVisible();
}

void UCharacterInventoryComponent::ToggleViewInventory(APlayerController* PlayerController)
{
	if (IsViewVisible())
	{
		CloseViewInventory();
	}
	else
	{
		OpenViewInventory(PlayerController);
	}
}

bool UCharacterInventoryComponent::HasFreeSlot() const
{
	return ItemsInInventory < Capacity;
}

bool UCharacterInventoryComponent::AddItem(TWeakObjectPtr<UInventoryItem> ItemToAdd, int32 Count)
{
	if (!ItemToAdd.IsValid() || Count <= 0)
	{
		return false;
	}

	FInventorySlot* FreeSlot = FindFreeSlot();
	if (FreeSlot == nullptr)
	{
		return false;
	}

	FreeSlot->Item = ItemToAdd;
	FreeSlot->Count = Count;
	ItemsInInventory++;
	FreeSlot->UpdateSlotState();
	return true;
}

bool UCharacterInventoryComponent::RemoveItem(FName ItemID)
{
	FInventorySlot* ItemSlot = FindItemSlot(ItemID);
	if (ItemSlot == nullptr)
	{
		return false;
	}
	// ДЗ №10: слот НЕ удаляем из массива (в референсе RemoveAll — «схлопывает» сетку).
	// Чистим слот и уменьшаем счётчик — индексы слотов/view стабильны.
	ItemSlot->ClearSlot();
	ItemsInInventory--;
	return true;
}

TArray<FInventorySlot> UCharacterInventoryComponent::GetAllItemsCopy() const
{
	return InventorySlots;
}

TArray<FText> UCharacterInventoryComponent::GetAllItemsNames() const
{
	TArray<FText> Result;
	for (const FInventorySlot& Slot : InventorySlots)
	{
		if (Slot.Item.IsValid())
		{
			Result.Add(Slot.Item->GetDescription().Name);
		}
	}
	return Result;
}

const FInventorySlot* UCharacterInventoryComponent::GetSlot(int32 Index) const
{
	return InventorySlots.IsValidIndex(Index) ? &InventorySlots[Index] : nullptr;
}

void UCharacterInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	InventorySlots.AddDefaulted(Capacity);
}

void UCharacterInventoryComponent::CreateViewWidget(APlayerController* PlayerController)
{
	if (IsValid(InventoryViewWidget))
	{
		return;
	}
	if (!IsValid(PlayerController) || !IsValid(InventoryViewWidgetClass))
	{
		return;
	}

	InventoryViewWidget = CreateWidget<UInventoryViewWidget>(PlayerController, InventoryViewWidgetClass);
	InventoryViewWidget->InitializeViewWidget(InventorySlots);
}

FInventorySlot* UCharacterInventoryComponent::FindItemSlot(FName ItemID)
{
	return InventorySlots.FindByPredicate([ItemID](const FInventorySlot& Slot)
	{
		return Slot.Item.IsValid() && Slot.Item->GetDataTableID() == ItemID;
	});
}

FInventorySlot* UCharacterInventoryComponent::FindFreeSlot()
{
	return InventorySlots.FindByPredicate([](const FInventorySlot& Slot) { return !Slot.Item.IsValid(); });
}

void FInventorySlot::BindOnInventorySlotUpdate(const FInventorySlotUpdate& Callback) const
{
	OnInventorySlotUpdate = Callback;
}

void FInventorySlot::UnbindOnInventorySlotUpdate()
{
	OnInventorySlotUpdate.Unbind();
}

void FInventorySlot::UpdateSlotState()
{
	OnInventorySlotUpdate.ExecuteIfBound();
}

void FInventorySlot::ClearSlot()
{
	Item = nullptr;
	Count = 0;
	UpdateSlotState();
}
