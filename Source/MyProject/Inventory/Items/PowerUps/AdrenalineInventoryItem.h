// ДЗ №10: адреналин — расходуемый предмет из инвентаря. ПКМ в слоте → мгновенно +Stamina.

#pragma once

#include "CoreMinimal.h"
#include "Inventory/Items/InventoryItem.h"
#include "AdrenalineInventoryItem.generated.h"

UCLASS()
class MYPROJECT_API UAdrenalineInventoryItem : public UInventoryItem
{
	GENERATED_BODY()

public:
	UAdrenalineInventoryItem();

	virtual bool Consume_Implementation(AMyPlayerCharacter* ConsumeTarget) override;

protected:
	/** Сколько стамины восстанавливает (по умолчанию — всё) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Adrenaline")
	float StaminaToRestore = 100.f;
};
