// ДЗ №10: виджет одного слота инвентаря (лекция Recording 17-18).
// Иконка предмета, ПКМ → Consume (расходники), ЛКМ → drag&drop между слотами.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/CharacterComponents/CharacterInventoryComponent.h"
#include "InventorySlotWidget.generated.h"

struct FInventorySlot;
class UImage;

UCLASS()
class MYPROJECT_API UInventorySlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Привязать виджет к слоту массива InventorySlots (указатель живёт, пока жив массив) */
	void InitializeItemSlot(FInventorySlot& InventorySlot);

	/** Перерисовать иконку по состоянию слота */
	void UpdateView();

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetItemIcon(UTexture2D* Icon);

	/** Компонент инвентаря, которому принадлежит слот (для выброса Э4) */
	void SetOwningInventoryComponent(UCharacterInventoryComponent* InComponent) { OwningInventoryComponent = InComponent; }

	/** Индекс слота в массиве компонента (для DropItem) */
	void SetSlotIndex(int32 InIndex) { SlotIndex = InIndex; }

protected:
	/** В WBP_InventorySlot Image назвать ровно ImageItemIcon (BindWidget) */
	UPROPERTY(meta = (BindWidget))
	UImage* ImageItemIcon;

	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual void NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	/** Курсор вне окна инвентаря (бросок за пределы окна = выброс) */
	bool IsCursorOutsideView() const;

private:
	/** Слот, за который отвечает виджет (в массиве компонента инвентаря) */
	FInventorySlot* LinkedSlot = nullptr;

	UPROPERTY()
	TWeakObjectPtr<UCharacterInventoryComponent> OwningInventoryComponent;

	int32 SlotIndex = INDEX_NONE;
};
