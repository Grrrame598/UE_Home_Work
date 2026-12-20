// ДЗ №10: подбираемый предмет на сцене (аптечка, адреналин, оружие).
// Аналог PickableItem из референса After_06_01: у каждого актора свой DataTableID,
// по нему в DataTable ищется строка (что за предмет в инвентарь, что показать).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Actors/Interactive/InteractiveActor.h"
#include "PickableItem.generated.h"

class UStaticMeshComponent;
class AMyPlayerCharacter;

/**
 * База подбираемого предмета. Не Blueprintable абстрактно: наследники — APickablePowerups
 * (расходники) и APickableWeapon (оружие).
 */
UCLASS(Abstract, Blueprintable)
class MYPROJECT_API APickableItem : public AActor, public IInteractiveActor
{
	GENERATED_BODY()

public:
	APickableItem();

	/** Ключ строки в DataTable предметов */
	UFUNCTION(BlueprintPure, Category = "Item")
	const FName& GetDataTableID() const { return DataTableID; }

	/** Сколько штук «лежит» в этом пикапе (сохраняется при выбросе из инвентаря) */
	UFUNCTION(BlueprintPure, Category = "Item")
	int32 GetPickableCount() const { return PickableCount; }

	UFUNCTION(BlueprintCallable, Category = "Item")
	void SetPickableCount(int32 NewCount) { PickableCount = FMath::Max(1, NewCount); }

	/** Визуал на земле */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	/** Сфера взаимодействия (ECC_Visibility=Block). Меши без простой коллизии (пистолет/винтовка: prims=0)
	 *  без неё не видны свипу/оверлапу — Диагностика: зонд 14:15 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item")
	TObjectPtr<class USphereComponent> InteractionSphere;

	/** IInteractiveActor: подбор по E. Конкретный предмет реализуют наследники */
	virtual void Interact_Implementation(AMyPlayerCharacter* Caller) override {}

protected:
	/** Ключ строки в DataTable (ITEM_Medkit, ITEM_Adrenaline, ITEM_Pistol...) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FName DataTableID = NAME_None;

	/** Количество в пикапе (переносится из/в инвентарный предмет) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	int32 PickableCount = 1;
};
