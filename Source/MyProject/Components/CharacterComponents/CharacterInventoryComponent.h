// ДЗ №10: компонент инвентаря персонажа (лекция Recording 13-19).
// Слоты: Item + Count, делегат обновления слота, Capacity = 16 (4x4 сетка).
// Опционально создаёт виджет инвентаря (Э2: UInventoryViewWidget) по Toggle UI.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CharacterInventoryComponent.generated.h"

class UInventoryItem;
class UInventoryViewWidget;
class APlayerController;

/** Один слот инвентаря: предмет + количество, с делегатом обновления для виджета */
USTRUCT(BlueprintType)
struct FInventorySlot
{
	GENERATED_BODY()

public:
	DECLARE_DELEGATE(FInventorySlotUpdate)

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TWeakObjectPtr<UInventoryItem> Item;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Count = 0;

	void BindOnInventorySlotUpdate(const FInventorySlotUpdate& Callback) const;
	void UnbindOnInventorySlotUpdate();
	void UpdateSlotState();
	void ClearSlot();

private:
	mutable FInventorySlotUpdate OnInventorySlotUpdate;
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UCharacterInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Открыть/закрыть виджет инвентаря (клавиша I, лекция Recording 19) */
	void OpenViewInventory(APlayerController* PlayerController);
	void CloseViewInventory();
	bool IsViewVisible() const;
	/** Виджет инвентаря (для фокуса ввода — иначе I не закрывает окно) */
	UInventoryViewWidget* GetViewWidget() const { return InventoryViewWidget; }
	void ToggleViewInventory(APlayerController* PlayerController);

	int32 GetCapacity() const { return Capacity; }
	bool HasFreeSlot() const;

	/** Добавить предмет в первый свободный слот. Count — сколько штук положить */
	bool AddItem(TWeakObjectPtr<UInventoryItem> ItemToAdd, int32 Count = 1);

	/** Убрать предмет по DataTableID (расход, выброс — Э4/Э5) */
	bool RemoveItem(FName ItemID);

	/** Копия всех слотов (виджет, сортировка) */
	TArray<FInventorySlot> GetAllItemsCopy() const;
	TArray<FText> GetAllItemsNames() const;

	/** Слот по индексу (drag&drop, сортировка — Э4/Э5) */
	const FInventorySlot* GetSlot(int32 Index) const;

	/** ДЗ №10 фитбэк: использовать слот по индексу (ПКМ) — Consume + корректный счётчик/хранение */
	bool ConsumeSlot(int32 Index);

	/** ДЗ №10 фитбэк: перенести предмет из слота From в слот To (drag). Пустой/занятый — обмен */
	bool MoveSlot(int32 FromIndex, int32 ToIndex);

	/** ДЗ №10 шаг 4 (СВОЁ): выбросить предмет (из payload drag) — спавн пикапа впереди по земле */
	bool DropItem(UInventoryItem* Item, int32 SlotIndex = INDEX_NONE);

	/** ДЗ №10 шаг 5 (СВОЁ): сортировка по SortCategory, внутри — Value по убыванию */
	void SortInventory();

protected:
	UPROPERTY(EditAnywhere, Category = "Items")
	TArray<FInventorySlot> InventorySlots;

	/** Класс виджета инвентаря (WBP_InventoryView, назначается в BP/Э7) */
	UPROPERTY(EditAnywhere, Category = "View settings")
	TSubclassOf<UInventoryViewWidget> InventoryViewWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory settings", meta = (ClampMin = 1, UIMin = 1))
	int32 Capacity = 16;

	virtual void BeginPlay() override;

	void CreateViewWidget(APlayerController* PlayerController);

	/** ДЗ №10 шаг 4: точка спавна — LineTrace вперёд-вниз от персонажа (только по полу)
	 *  Нашли пол — OutLocation = точка попадания; не нашли (обрыв/стена/промах) → false, выброс отменяется,
	 *  чтобы предмет не спавнить в воздухе над пропастью. */
	bool FindDropLocation(FVector& OutLocation) const;

	FInventorySlot* FindItemSlot(FName ItemID);
	FInventorySlot* FindFreeSlot();

	/** Единая точка освобождения слота: чистит слот, снимает сильную ссылку и уменьшает счётчик */
	void ReleaseSlot(int32 Index);

	/** Убрать объект предмета из ItemStorage (держит сильные ссылки, иначе растёт на каждый подбор) */
	void RemoveFromStorage(UInventoryItem* Item);

private:
	UPROPERTY()
	TObjectPtr<UInventoryViewWidget> InventoryViewWidget;

	/** Держим предметы живыми: в слотах только TWeakObjectPtr — без сильной ссылки GC удалял предмет (item=пусто, count=1) */
	UPROPERTY()
	TArray<TObjectPtr<UInventoryItem>> ItemStorage;

	int32 ItemsInInventory = 0;
};
