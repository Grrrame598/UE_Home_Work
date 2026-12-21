#include "Components/CharacterComponents/CharacterInventoryComponent.h"
#include "MyProject.h"
#include "Inventory/Items/InventoryItem.h"
#include "Inventory/Items/InventoryItemData.h"
#include "Actors/Interactive/Pickables/PickableItem.h"
#include "UI/Inventory/InventoryViewWidget.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "Engine/EngineTypes.h"
#include "GameFramework/Character.h"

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
	ItemStorage.Add(ItemToAdd.Get());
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

// --- ДЗ №10 шаг 4 (СВОЁ): выброс предмета в мир ---

FVector UCharacterInventoryComponent::FindDropLocation() const
{
	AActor* Owner = GetOwner();
	if (Owner == nullptr)
	{
		return FVector::ZeroVector;
	}

	const FVector Start = Owner->GetActorLocation() + FVector(0.f, 0.f, 50.f);
	const FVector Direction = Owner->GetActorForwardVector();
	const FVector End = Start + Direction * 120.f - FVector(0.f, 0.f, 300.f);

	FHitResult Hit;
	FCollisionQueryParams Params(FName("InventoryDrop"), false, Owner);
	if (Owner->GetWorld() != nullptr &&
		Owner->GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		return Hit.ImpactPoint + FVector(0.f, 0.f, 20.f);
	}
	// не попали в пол — бросаем у ног
	return Owner->GetActorLocation() + Direction * 80.f;
}

bool UCharacterInventoryComponent::DropItem(UInventoryItem* Item, int32 SlotIndex)
{
	// Предмет берём из payload drag-операции: слот очищается ещé в NativeOnDragDetected,
	// поэтому к моменту отмены drag в слоте уже пусто (было: «ИСХОД — слот ПУСТ»).
	if (Item == nullptr)
	{
		return false;
	}

	const FInventoryItemTableRow* Row = FInventoryItemDataUtils::FindInventoryItemData(Item->GetDataTableID());
	if (Row == nullptr || !Row->PickableActorClass)
	{
		return false;
	}

	AActor* Owner = GetOwner();
	UWorld* World = Owner != nullptr ? Owner->GetWorld() : nullptr;
	if (World == nullptr)
	{
		return false;
	}

	const FVector Location = FindDropLocation();
	const FRotator Rotation(0.f, Owner->GetActorRotation().Yaw, 0.f);
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	APickableItem* Pickable = World->SpawnActor<APickableItem>(Row->PickableActorClass, Location, Rotation, SpawnParams);
	if (Pickable == nullptr)
	{
		return false;
	}

	// Перенос состояния предмета (Count/патроны) в пикап
	Item->CopyStateToPickable(Pickable);

	// Слот на старте drag уже очищен; если предмет всё ещé лежит в слоте — чистим
	if (InventorySlots.IsValidIndex(SlotIndex) && InventorySlots[SlotIndex].Item.Get() == Item)
	{
		InventorySlots[SlotIndex].ClearSlot();
	}
	ItemsInInventory = FMath::Max(0, ItemsInInventory - 1);

	if (IsValid(InventoryViewWidget))
	{
		InventoryViewWidget->RefreshView(InventorySlots);
	}
	return true;
}

// --- ДЗ №10 шаг 5 (СВОЁ): сортировка ---

void UCharacterInventoryComponent::SortInventory()
{
	// SortCategory по возрастанию (0 — оружие, 1 — расходники),
	// внутри категории — по Value по убыванию (ценность).
	// Пустые слоты — в конец.
	auto RowOf = [](const FInventorySlot& Slot) -> const FInventoryItemTableRow*
	{
		return Slot.Item.IsValid() ? FInventoryItemDataUtils::FindInventoryItemData(Slot.Item->GetDataTableID()) : nullptr;
	};

	InventorySlots.StableSort([&RowOf](const FInventorySlot& A, const FInventorySlot& B)
	{
		const FInventoryItemTableRow* RowA = RowOf(A);
		const FInventoryItemTableRow* RowB = RowOf(B);

		const bool bEmptyA = RowA == nullptr;
		const bool bEmptyB = RowB == nullptr;
		if (bEmptyA != bEmptyB)
		{
			return bEmptyA ? false : true; // пустые — в конец
		}
		if (bEmptyA && bEmptyB)
		{
			return false;
		}
		if (RowA->SortCategory != RowB->SortCategory)
		{
			return RowA->SortCategory < RowB->SortCategory;
		}
		return RowA->Value > RowB->Value;
	});

	if (IsValid(InventoryViewWidget))
	{
		InventoryViewWidget->RefreshView(InventorySlots);
	}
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
	InventoryViewWidget->SetOwningInventoryComponent(this);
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
