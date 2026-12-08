// Оружейный компонент для AI-персонажа (ДЗ №8, этап D).
// Отличие от UCharacterEquipmentComponent: боту не нужны слоты и кобура —
// только «есть оружие в руках или нет», выстрел и признак наличия оружия для Blackboard.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AIWeaponComponent.generated.h"

class ABaseWeapon;
class APickupWeapon;

/**
 * AI-версия экипировки: спавнит оружие в сокет CharacterWeaponSocket и стреляет.
 * Ходит через ABaseWeapon::Shot() без изменений — GetShotOrigin сам берёт контроллер
 * владельца, поэтому у бота сработает ветка «из дула» (камеры у него нет).
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UAIWeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAIWeaponComponent();

	/** Стрелять из текущего оружия (вызывает STUShootService) */
	UFUNCTION(BlueprintCallable, Category = "AI|Weapon")
	void Fire();

	/** Надеть оружие сразу при старте */
	UFUNCTION(BlueprintCallable, Category = "AI|Weapon")
	void Equip();

	/** Подобрать оружие пикапа и надеть его (вызывает STUPickupWeaponTask) */
	UFUNCTION(BlueprintCallable, Category = "AI|Weapon")
	bool PickupWeapon(APickupWeapon* Pickup);

	/** Есть ли оружие в руках: проверяется декоратором/сервисом перед стрельбой */
	UFUNCTION(BlueprintPure, Category = "AI|Weapon")
	bool HasWeapon() const { return CurrentWeapon != nullptr; }

	/** Текущее оружие (nullptr, если не надето) */
	UFUNCTION(BlueprintPure, Category = "AI|Weapon")
	ABaseWeapon* GetCurrentWeapon() const { return CurrentWeapon; }

protected:
	virtual void BeginPlay() override;

	/** Класс оружия по умолчанию (используется, если у пикапа не задан свой) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Weapon")
	TSubclassOf<ABaseWeapon> WeaponClass;

	/** Надевать при старте. false — бот стартует без оружия и идёт его искать (фидбек п.2) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|Weapon")
	bool bEquipOnStart = true;

private:
	/** Спавн и надевание конкретного класса оружия (общая часть Equip/PickupWeapon) */
	void EquipInternal(TSubclassOf<ABaseWeapon> InWeaponClass);

private:
	UPROPERTY()
	ABaseWeapon* CurrentWeapon = nullptr;
};
