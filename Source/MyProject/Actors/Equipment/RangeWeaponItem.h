// Огнестрельное оружие (пистолет) — наследник ABaseWeapon.

#pragma once

#include "CoreMinimal.h"
#include "Actors/Equipment/BaseWeapon.h"
#include "RangeWeaponItem.generated.h"

class UAnimMontage;
class UWeaponBarellComponent;
class AMyProjectile;

/** Патроны изменились: (в обойме, в запасе). Запас = -1 означает «бесконечный» */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAmmoChanged, int32, AmmoInMag, int32, ReserveAmmo);

/**
 * Оружие с монтажами выстрела.
 * Наследник базового класса: добавляет анимации оружия и персонажа,
 * а сам выстрел (трасса + урон) выполняется в ABaseWeapon::Shot().
 */
UCLASS(Blueprintable)
class MYPROJECT_API ARangeWeaponItem : public ABaseWeapon
{
	GENERATED_BODY()

public:
	ARangeWeaponItem();

	/** ДЗ №9: оружием управляет локальный игрок либо listen-сервер, он же автор выстрела */
	bool IsControlledByLocalPlayer() const;

	virtual void Shot() override;

	/**
	 * ДЗ №9: клиент стреляет только на сервер — там трасса и урон,
	 * а всем остальным выстрел приезжает через LastShotsInfo (OnRep).
	 */
	virtual void ServerShot_Implementation(const TArray<FShotInfo>& ShotsInfo) override;

	/** ДЗ №9: патроны в обойме реплицируются всем (HUD и анимация перезарядки) */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_AmmoInMag();

	/** Альтернативный выстрел: снаряд из подствольника, летит по баллистике */
	virtual void AltShot() override;

	/** ДЗ №9: клиент просит сервер выстрелить гранатой (Reliable) */
	UFUNCTION(Server, Reliable)
	void ServerAltShot(FVector_NetQuantize ShotDirection);

	/** Реальный спавн снаряда — только на авторитете */
	void AltShotInternal(const FVector& ShotDirection);

	// --- A5: патроны ---------------------------------------------------------
	// Схема «обойма + запас». Запас пока бесконечный (-1), поэтому снаружи
	// поведение как в референсе; чтобы ввести реальный запас, достаточно
	// выставить MaxReserveAmmo и обнулить bInfiniteReserve в BP.

	/** Патроны изменились — на него подписывается HUD (A6) */
	UPROPERTY(BlueprintAssignable, Category = "Weapon|Ammo")
	FOnAmmoChanged OnAmmoChanged;

	/** Патронов в обойме */
	UFUNCTION(BlueprintPure, Category = "Weapon|Ammo")
	int32 GetAmmoInMag() const { return AmmoInMag; }

	/** Патронов в запасе; -1 — бесконечный */
	UFUNCTION(BlueprintPure, Category = "Weapon|Ammo")
	int32 GetReserveAmmo() const { return bInfiniteReserve ? -1 : ReserveAmmo; }

	/** Размер обоймы */
	UFUNCTION(BlueprintPure, Category = "Weapon|Ammo")
	int32 GetMagSize() const { return MagSize; }

	/** Есть ли чем стрелять */
	UFUNCTION(BlueprintPure, Category = "Weapon|Ammo")
	bool HasAmmo() const { return AmmoInMag > 0; }

	/** Перезарядка: добирает обойму из запаса. Возвращает false, если перезаряжаться нечем */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Ammo")
	bool Reload();

	/** Перезарядка с задержкой ReloadDuration (автоперезарядка, F) */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Ammo")
	void StartReload();

	/** ДЗ №9 (G): клиент просит сервер перезарядить (Reliable) */
	UFUNCTION(Server, Reliable)
	void ServerReload();

	/** ДЗ №9 (G): перезарядка видна/слышна всем — монтаж персонажа у всех */
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_Reload();

	/** Идёт ли перезарядка */
	UFUNCTION(BlueprintPure, Category = "Weapon|Ammo")
	bool IsReloading() const { return bIsReloading; }

protected:
	/** Размер обоймы, патронов */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Ammo", meta = (ClampMin = "1"))
	int32 MagSize = 12;

	/** Стартовое количество патронов в обойме (дальше меняется только на сервере) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, ReplicatedUsing = OnRep_AmmoInMag, Category = "Weapon|Ammo", meta = (ClampMin = "0"))
	int32 AmmoInMag = 12;

	/** Запас патронов (не используется, пока bInfiniteReserve = true) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Ammo", meta = (ClampMin = "0"))
	int32 ReserveAmmo = 0;

	/** Бесконечный запас: обойма всегда добирается до полной */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Ammo")
	bool bInfiniteReserve = true;

	/** Сколько патронов максимум может лежать в запасе (0 — без лимита) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Ammo", meta = (ClampMin = "0"))
	int32 MaxReserveAmmo = 0;

	/** Автоматически перезаряжаться, когда обойма опустела */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Ammo")
	bool bAutoReload = true;

	/** Длительность перезарядки, с */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Ammo", meta = (ClampMin = "0.0"))
	float ReloadDuration = 1.5f;

	/** Идёт перезарядка прямо сейчас */
	bool bIsReloading = false;

	/** Таймер перезарядки */
	FTimerHandle ReloadTimerHandle;

	/** Реальная перезарядка по таймеру */
	virtual void FinishReload();

	/** Меняет обойму и рассылает OnAmmoChanged */
	void SetAmmoInMag(int32 NewAmmo);

	/** Меняет запас и рассылает OnAmmoChanged */
	void SetReserveAmmo(int32 NewReserve);

	virtual void BeginPlay() override;

	/** Монтаж выстрела на самом оружии (отдача/затвор) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animations")
	UAnimMontage* WeaponFireMontage = nullptr;

	/** Монтаж выстрела на персонаже (руки/корпус) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animations")
	UAnimMontage* CharacterFireMontage = nullptr;

	/** ДЗ №9 (G): монтаж перезарядки персонажа — свой у пистолета и винтовки (ставится в BP) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animations")
	UAnimMontage* CharacterReloadMontage = nullptr;

public:
	/** ДЗ №9: монтаж стрельбы персонажа — чтобы проигрывался у всех (OnRep оружия) */
	UAnimMontage* GetCharacterFireMontage() const { return CharacterFireMontage; }

	/** ДЗ №9 (G): монтаж перезарядки для всех */
	UAnimMontage* GetCharacterReloadMontage() const { return CharacterReloadMontage; }

protected:

	/** Подствольник: точка спавна снаряда (позиция подбирается в BP) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon|Components")
	UWeaponBarellComponent* UnderbarrelBarell;

	/** Класс снаряда альтернативного выстрела (BP_ExplosiveProjectile) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|AltShot")
	TSubclassOf<AMyProjectile> GrenadeProjectileClass;

private:
	/** Проигрывает монтаж на меше оружия, возвращает длительность */
	float PlayWeaponFireMontage();
};
