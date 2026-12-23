// ДЗ №10: окно инвентаря — сетка 4x4 из UInventorySlotWidget (лекция Recording 18).

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryViewWidget.generated.h"

struct FInventorySlot;
class UInventorySlotWidget;
class UGridPanel;
class UButton;
class UCharacterInventoryComponent;

UCLASS()
class MYPROJECT_API UInventoryViewWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Построить слоты по массиву слотов компонента инвентаря */
	void InitializeViewWidget(TArray<FInventorySlot>& InventorySlots);

	/** ДЗ №10 шаг 5: пересобрать сетку после сортировки (Э5) */
	void RefreshView(TArray<FInventorySlot>& InventorySlots);

	/** Связываем виджет с компонентом (вызывается при создании виджета) */
	void SetOwningInventoryComponent(UCharacterInventoryComponent* InComponent) { OwningInventoryComponent = InComponent; }

	/** Курсор над видимой областью инвентаря (сетка слотов). false → бросок за пределы окна = выброс */
	bool IsCursorInsideWindow() const;

	/** Точка броска над ЛЮБЫМ дочерним виджетом сетки (слот/кнопка). false → бросок мимо окна = выброс */
	bool IsScreenPosOverSlots(const FVector2D& ScreenPos) const;

protected:
	/** В WBP_InventoryView GridPanel назвать ровно GridPanelItemSlots (BindWidget) */
	UPROPERTY(meta = (BindWidget))
	UGridPanel* GridPanelItemSlots;

	/** ДЗ №10 шаг 5: в WBP_InventoryView Button назвать SortButton (BindWidgetOptional — кнопка не обязательна) */
	UPROPERTY(meta = (BindWidgetOptional))
	UButton* SortButton;

	/** Компонент инвентаря, которому принадлежит виджет (для сортировки) */
	UPROPERTY()
	TWeakObjectPtr<UCharacterInventoryComponent> OwningInventoryComponent;


	/** Нажатие кнопки «Сортировать» */
	UFUNCTION()
	void OnSortButtonClicked();

	/** Вернуть SortButton в конец сетки (после пересборки слотов) */
	void PlaceSortButtonAtEnd();

	/** WBP_InventorySlot */
	UPROPERTY(EditDefaultsOnly, Category = "Inventory View Settings")
	TSubclassOf<UInventorySlotWidget> InventorySlotWidgetClass;

	/** Столбцов в сетке (4 → 4x4 при Capacity 16) */
	UPROPERTY(EditDefaultsOnly, Category = "Inventory View Settings")
	int32 ColumnCount = 4;

	/** Добавить один виджет слота в сетку и привязать к слоту массива */
	void AddItemSlotView(FInventorySlot& SlotToAdd, int32 SlotIndex = INDEX_NONE);

	virtual void NativeConstruct() override;

	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/** ДЗ №10 шаг 4: drop на свободное место окна (мимо слотов) = ОСОЗНАННЫЙ выброс предмета в мир */
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
};
