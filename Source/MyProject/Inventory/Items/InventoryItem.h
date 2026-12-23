// ДЗ №10: инвентарный предмет. Это UObject (не актор и не BP) — «описание» того, что лежит в слоте.
// Рецепт лекции Recording 13: InventoryItem + FInventoryItemTableRow + DataTable.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "InventoryItem.generated.h"

class AMyPlayerCharacter;
class APickableItem;

/** Описание предмета для UI: имя и иконка (заполняется из DataTable) */
USTRUCT(BlueprintType)
struct FInventoryItemDescription
{
	GENERATED_BODY()

	/** Отображаемое имя (в лекции — Name) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Description")
	FText Name;

	/** Иконка в слоте инвентаря */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Description")
	TSoftObjectPtr<UTexture2D> Icon;
};

/**
 * Сколько «штук» лежит в одном слоте (для расходников). Массив — задел под несколько экземпляров,
 * в задании достаточно одного, но лекция хранит Count в слоте.
 */
USTRUCT(BlueprintType)
struct FInventoryItemInfo
{
	GENERATED_BODY()

	/** Количество в слоте */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	int32 Count = 1;
};

/**
 * База инвентарного предмета. Наследники: аптечка, адреналин, оружие (WeaponInventoryItem).
 */
UCLASS(Blueprintable)
class MYPROJECT_API UInventoryItem : public UObject
{
	GENERATED_BODY()

public:
	/** Идентификатор строки в DataTable предметов */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	const FName& GetDataTableID() const { return DataTableID; }

	/** Описание (имя/иконка) — заполнено после Initialize */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	const FInventoryItemDescription& GetDescription() const { return Description; }

	/** Предмет расходуемый (аптечка/адреналин): ПКМ в слоте = Consume */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	virtual bool IsConsumable() const { return bIsConsumable; }

	/** Данные уже загружены из DataTable */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	bool IsInitialized() const { return bInitialized; }

	/** Сколько штук в одном экземпляре (переносится из пикапа в AddItem) */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetCount() const { return Count; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetCount(int32 NewCount) { Count = FMath::Max(1, NewCount); }

	/** Заполнить предмет из строки DataTable */
	void Initialize(const FName& ItemId, const FInventoryItemDescription& DescriptionIn);

	/**
	 * Употребить предмет (ПКМ по слоту). Возвращает false, если предмет нерасходуемый/нельзя.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Inventory")
	bool Consume(AMyPlayerCharacter* ConsumeTarget);
	virtual bool Consume_Implementation(AMyPlayerCharacter* ConsumeTarget);

	// --- ДЗ №10 шаг 4 (рекомендация ТЗ): сохранить внутренние данные при выбросе ---
	// При выбросе спавним пикап того же типа; данные предмета (количество, патроны) переносим.

	/** Записать состояние предмета в свежеспавненный пикап (по умолчанию — Count) */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Inventory")
	void CopyStateToPickable(APickableItem* Pickable);
	virtual void CopyStateToPickable_Implementation(APickableItem* Pickable);

	/** Восстановить состояние предмета из подобранного пикапа (по умолчанию — Count) */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Inventory")
	void InitFromPickable(APickableItem* Pickable);
	virtual void InitFromPickable_Implementation(APickableItem* Pickable);

protected:
	/** Ключ строки в DataTable (ITEM_Medkit, ITEM_Pistol и т.п.) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FName DataTableID = NAME_None;

	/** Признак расходного предмета: ПКМ в слоте вызывает Consume */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	bool bIsConsumable = false;

	/** Описание (имя/иконка) — заполняется в Initialize */
	UPROPERTY(BlueprintReadOnly, Category = "Item")
	FInventoryItemDescription Description;

	/** Сколько штук в слоте (переносим при выбросе/подборе) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	int32 Count = 1;

	/** Данные загружены из DataTable */
	UPROPERTY(BlueprintReadOnly, Category = "Item")
	bool bInitialized = false;
};
