#include "Components/CharacterComponents/CharacterInventoryComponent.h"
#include "MyProject.h"
#include "Inventory/Items/InventoryItem.h"
#include "Characters/MyPlayerCharacter.h"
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
	ReleaseSlot(static_cast<int32>(ItemSlot - InventorySlots.GetData()));
	return true;
}

bool UCharacterInventoryComponent::ConsumeSlot(int32 Index)
{
	if (!InventorySlots.IsValidIndex(Index) || !InventorySlots[Index].Item.IsValid())
	{
		return false;
	}

	UInventoryItem* Item = InventorySlots[Index].Item.Get();
	AMyPlayerCharacter* Owner = Cast<AMyPlayerCharacter>(GetOwner());
	if (!Item->Consume(Owner))
	{
		return false;
	}

	// Расходник съедается целиком — слот освобождаем целиком (счётчик и ItemStorage синхронны)
	ReleaseSlot(Index);
	return true;
}

bool UCharacterInventoryComponent::MoveSlot(int32 FromIndex, int32 ToIndex)
{
	if (!InventorySlots.IsValidIndex(FromIndex) || !InventorySlots.IsValidIndex(ToIndex) || FromIndex == ToIndex)
	{
		return false;
	}
	if (!InventorySlots[FromIndex].Item.IsValid())
	{
		return false;
	}

	FInventorySlot& Source = InventorySlots[FromIndex];
	FInventorySlot& Target = InventorySlots[ToIndex];

	// Обмен содержимым (пустой/занятый — оба случая)
	const TWeakObjectPtr<UInventoryItem> SwappedItem = Target.Item;
	const int32 SwappedCount = Target.Count;

	Target.Item = Source.Item;
	Target.Count = Source.Count;
	Source.Item = SwappedItem;
	Source.Count = SwappedCount;

	Target.UpdateSlotState();
	Source.UpdateSlotState();
	return true;
}

void UCharacterInventoryComponent::ReleaseSlot(int32 Index)
{
	if (!InventorySlots.IsValidIndex(Index))
	{
		return;
	}

	FInventorySlot& Slot = InventorySlots[Index];
	RemoveFromStorage(Slot.Item.Get());
	Slot.ClearSlot();
	ItemsInInventory = FMath::Max(0, ItemsInInventory - 1);
}

void UCharacterInventoryComponent::RemoveFromStorage(UInventoryItem* Item)
{
	if (Item == nullptr)
	{
		return;
	}

	ItemStorage.RemoveSingleSwap(Item);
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

bool UCharacterInventoryComponent::FindDropLocation(FVector& OutLocation) const
{
	AActor* Owner = GetOwner();
	UWorld* World = Owner != nullptr ? Owner->GetWorld() : nullptr;
	if (World == nullptr)
	{
		return false;
	}

	const FVector Start = Owner->GetActorLocation() + FVector(0.f, 0.f, 50.f);
	const FVector Direction = Owner->GetActorForwardVector();
	const FVector End = Start + Direction * 120.f - FVector(0.f, 0.f, 300.f);

	// Канал Visibility + отсев по типу попадания: пол в проекте — StaticMeshActor с объектным типом
	// ECC_WorldDynamic (1), а НЕ WorldStatic (0), и пикапы тоже сидят в Visibility (InteractionSphere).
	// Проверка == ECC_WorldStatic / LineTraceSingleByObjectType отменяли ЛЮБОЙ выброс (лог: objType=1 comp=Floor_0).
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(InventoryDrop), false, Owner);
	const bool bHit = World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);

	// Критерий пола: верхняя грань + это не сам персонаж и не чужой APickableItem
	const AActor* HitActor = Hit.GetActor();
	const bool bFloor = bHit && !Hit.bStartPenetrating && Hit.ImpactNormal.Z >= 0.5f
		&& HitActor != nullptr && HitActor != Owner && !HitActor->IsA(APickableItem::StaticClass());
	if (!bFloor)
	{
		UE_LOG(LogMyProject, Warning,
			TEXT("[Inventory] Выброс отменён: нет пола под персонажем (hit=%d normal=%s objType=%d comp=%s)"),
			bHit ? 1 : 0, *Hit.ImpactNormal.ToString(),
			Hit.GetComponent() ? (int32)Hit.GetComponent()->GetCollisionObjectType() : -1,
			*GetNameSafe(HitActor));
		return false;
	}

	OutLocation = Hit.ImpactPoint + FVector(0.f, 0.f, 20.f);
	return true;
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

	FVector Location;
	if (!FindDropLocation(Location))
	{
		return false; // нет пола — предмет остаётся в инвентаре (слот не тронут)
	}

	const FRotator Rotation(0.f, Owner->GetActorRotation().Yaw, 0.f);
	FActorSpawnParameters SpawnParams;
	// не спавнить, если в точке уже тесно (раньше AlwaysSpawn клал предмет внутрь другого)
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;

	APickableItem* Pickable = World->SpawnActor<APickableItem>(Row->PickableActorClass, Location, Rotation, SpawnParams);
	if (Pickable == nullptr)
	{
		return false;
	}

	// Перенос состояния предмета (Count/патроны) в пикап
	Item->CopyStateToPickable(Pickable);

	// Единая точка: слот, ItemStorage и счётчик синхронны (было: слот уже пуст, счётчик не тронут)
	if (InventorySlots.IsValidIndex(SlotIndex) && InventorySlots[SlotIndex].Item.Get() == Item)
	{
		ReleaseSlot(SlotIndex);
	}
	else
	{
		// индекс слота потерян (drag чужой/неизвестен) — хотя бы снять сильную ссылку
		RemoveFromStorage(Item);
	}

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
