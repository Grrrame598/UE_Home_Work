// ДЗ №10: аптечка — расходуемый предмет из инвентаря. ПКМ в слоте → +Health.

#pragma once

#include "CoreMinimal.h"
#include "Inventory/Items/InventoryItem.h"
#include "MedkitInventoryItem.generated.h"

UCLASS()
class MYPROJECT_API UMedkitInventoryItem : public UInventoryItem
{
	GENERATED_BODY()

public:
	UMedkitInventoryItem();

	virtual bool Consume_Implementation(AMyPlayerCharacter* ConsumeTarget) override;

protected:
	/** Сколько здоровья добавляет */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Medkit")
	float HealthToRestore = 50.f;
};
