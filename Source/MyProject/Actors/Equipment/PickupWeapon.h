// Оружие, лежащее на карте: бот-безоружник находит его, бежит и подбирает (фидбек ДЗ №8, п.2).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PickupWeapon.generated.h"

class ABaseWeapon;
class UStaticMeshComponent;

/**
 * Пикап на земле. Не содержит логики поведения — только «где лежит и что дать».
 *  - режим A: размещается на карте руками (BP_WeaponPickup в 2-3 точках);
 *  - режим B: спавнится в рантайме и сюда же «падает» винтовка, выбитая из рук бота.
 */
UCLASS(Blueprintable)
class MYPROJECT_API APickupWeapon : public AActor
{
	GENERATED_BODY()

public:
	APickupWeapon();

	/** Какое оружие получит бот при подборе */
	UFUNCTION(BlueprintPure, Category = "Pickup")
	TSubclassOf<ABaseWeapon> GetWeaponClass() const { return WeaponClass; }

	/** Ящик/винтовка уже подобраны — искать больше не надо */
	UFUNCTION(BlueprintPure, Category = "Pickup")
	bool IsAvailable() const { return !bPickedUp; }

	/** Забрали: актор сразу уничтожается, чтобы не искали второй раз */
	UFUNCTION(BlueprintCallable, Category = "Pickup")
	void MarkPickedUp();

	/** ДЗ №9: пикап реплицируется (иначе остаётся на клиентах после подбора ботом) */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

	/** Класс оружия, который достанется боту (BP_Rifle) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	TSubclassOf<ABaseWeapon> WeaponClass;

	/** Визуал на земле: статический меш или скелет оружия; на логику не влияет */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pickup")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

private:
	/** ДЗ №9: флаг меняется на сервере — клиенты гасят пикап репликацией */
	UPROPERTY(Replicated)
	bool bPickedUp = false;
};
