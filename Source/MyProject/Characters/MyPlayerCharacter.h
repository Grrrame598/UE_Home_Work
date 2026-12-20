// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Camera/CameraComponent.h"
#include "InputActionValue.h"
#include "GenericTeamAgentInterface.h"
#include "Types/MyProjectTypes.h"
#include "MyPlayerCharacter.generated.h"

class UAnimMontage;
/**
 * Собственный персонаж для задания «Продвинутое перемещение» (плавание).
 * Каркас: ACharacter + SpringArm + Camera + ориентирование по движению.
 */

/** Настройки мантла (подтягивание на уступ). Перенесено из After_02_04 в ДЗ №9. */
USTRUCT(BlueprintType)
struct FMantlingSettings
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	class UAnimMontage* MantlingMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	class UCurveVector* MantlingCurve = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = 0.0f, UIMin = 0.0f))
	float AnimationCorrectionXY = 65.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = 0.0f, UIMin = 0.0f))
	float AnimationCorrectionZ = 200.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = 0.0f, UIMin = 0.0f))
	float MaxHeight = 200.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = 0.0f, UIMin = 0.0f))
	float MinHeight = 100.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = 0.0f, UIMin = 0.0f))
	float MaxHeightStartTime = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = 0.0f, UIMin = 0.0f))
	float MinHeightStartTime = 0.5f;
};
UCLASS()
class MYPROJECT_API AMyPlayerCharacter : public ACharacter, public IGenericTeamAgentInterface
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	class USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	class UCameraComponent* FollowCamera;

	/** Скорость спринта, см/с */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character | Movement", meta = (AllowPrivateAccess = "true"))
	float SprintSpeed = 800.f;

	/** Обычная скорость ходьбы, см/с (к ней возвращаемся после спринта) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character | Movement", meta = (AllowPrivateAccess = "true"))
	float BaseWalkSpeed = 500.f;

public:
	AMyPlayerCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** IGenericTeamAgentInterface: AI-перцепция различает своих/чужих по этому ID (Player vs Enemy) */
	virtual FGenericTeamId GetGenericTeamId() const override { return TeamID; }

	/** Переопределение интерфейса: смена команды через FGenericTeamId */
	virtual void SetGenericTeamId(const FGenericTeamId& NewTeamID) override { TeamID = NewTeamID; }

	/** Удобная обёртка по числовому ID (ETeamID) — не виртуальная */
	void SetTeamByEnum(uint8 NewTeamID) { TeamID = FGenericTeamId(NewTeamID); }

	// --- B1: управление живёт в AMyPlayerController, он вызывает эти хендлеры ---

	/** Обычное перемещение по земле */
	void Move(const FInputActionValue& Value);

	/** Поворот камеры */
	void Look(const FInputActionValue& Value);

	/** Плавание: вперед/назад с учетом Pitch+Yaw камеры */
	void SwimForward(const FInputActionValue& Value);

	/** Плавание: влево/вправо с учетом Yaw камеры */
	void SwimRight(const FInputActionValue& Value);

	/** Плавание: вверх/вниз по мировому Up */
	void SwimUp(const FInputActionValue& Value);

	/** Присед: переключение состояния */
	UFUNCTION(BlueprintCallable, Category = "Character | Movement")
	void ChangeCrouchState();


	/** Спринт: ускорение + флаг для AnimBP */
	UFUNCTION(BlueprintCallable, Category = "Character | Movement")
	void StartSprint();

	/** Конец спринта: вернуть обычную скорость (зовётся и из компонента атрибутов на нуле стамины) */
	UFUNCTION(BlueprintCallable, Category = "Character | Movement")
	void StopSprint();

	/** Запрет бега извне (зона замедления, B2). Счётчик: несколько зон не гасят друг друга */
	void AddSprintSuppression();
	void RemoveSprintSuppression();
	bool IsSprintSuppressed() const { return SprintSuppressCount > 0; }

	/** A3: стамина на нуле — состояние out of stamina (реплицируется, читается AnimBP и может) */
	UFUNCTION(BlueprintCallable, Category = "Character | Movement")
	void SetOutOfStamina(bool bInOutOfStamina);

	UFUNCTION(BlueprintPure, Category = "Character | Movement")
	bool IsOutOfStamina() const { return bIsOutOfStamina; }

	/** Множитель скорости ходьбы (1.0 — обычная). Зона замедления ставит 0.5 */
	UFUNCTION(BlueprintCallable, Category = "Character | Movement")
	void ApplySpeedMultiplier(float Multiplier);


protected:
	virtual void BeginPlay() override;

	/** ДЗ №9: Controller уже есть — включаем предметам автономность и переустанавливаем Owner */
	virtual void PossessedBy(AController* NewController) override;

	/** B1: прыжок инициирует контроллер — он проверяет CanJump перед вызовом Jump() */
	virtual bool CanJumpInternal_Implementation() const override;

public:
	/** Публичная обёртка: контроллер не может звать protected CanJumpInternal_Implementation */
	bool CanJumpPublic() const { return CanJumpInternal_Implementation(); }

protected:

	/**
	 * Лог входа/выхода из воды (шаг 4 ТЗ, критерий «логирование в критических точках»).
	 * Ловит ЛЮБОЙ источник режима плавания — PhysicsVolume с Water Volume, собственный
	 * триггер, Water Plugin: лог не привязан к конкретному актору воды.
	 */
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;

	/** Дальность взаимодействия по E, см */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character | Interaction")
	float InteractTraceDistance = 400.f;

	/** Радиус сферы при E, см — прощает неточное прицеливание */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character | Interaction", meta = (ClampMin = "1.0"))
	float InteractTraceRadius = 150.f;

	/** Можно ли сейчас бежать (не в воде, не в приседе, есть стамина) */
	UFUNCTION(BlueprintPure, Category = "Character | Movement")
	bool CanSprint() const;

	/** Спринт (LeftShift, удержание) */
	void OnSprintStarted();
	void OnSprintCompleted();

	/** Присед: камера через spring arm */
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

public:

	/** ДЗ №9: проиграть монтаж стрельбы у ВСЕХ (Multicast от стрелявшего оружия) */
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayFireMontage(UAnimMontage* Montage);

	/** ДЗ №9: проиграть монтаж стрельбы на персонаже (локально) */
	void PlayWeaponFireMontageForEveryone();

	/** ДЗ №9 (G): проиграть монтаж перезарядки у ВСЕХ (Multicast от оружия) */
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayReloadMontage(UAnimMontage* Montage);

	/** ДЗ №9 (D): монтаж мантла у ВСЕХ — локальный Montage_Play виден только инициатору */
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayMantleMontage(UAnimMontage* Montage, float StartTime);

	/** Монтаж стрельбы на персонаже (из ABaseWeapon, т.к. он знает монтаж оружия) */
	void PlayCharacterFireMontage(UAnimMontage* Montage);

	/** Текущий слот меняется (в т.ч. репликацией) — AnimBP/стрейф/HUD перечитывают позу */
	void OnEquipmentSlotChanged();

	UFUNCTION(BlueprintPure, Category = "Character | Movement")
	bool IsSprinting() const { return bIsSprinting; }

	/** Returns CameraBoom subobject **/

	/** Правая кнопка мыши — альтернативный выстрел (снаряд из подствольника) */
	void AltFire();

	/** Нажатие кнопки выстрела — пробрасывается в текущее оружие */
	void Fire();

	/** Взаимодействие (E): трассировка вперёд, вызов Interact() у интерактивного актора */
	UFUNCTION(BlueprintCallable, Category = "Character | Interaction")
	void Interact();

	/** ДЗ №10: положить предмет в инвентарь (иначе false — нет места) */
	UFUNCTION(BlueprintCallable, Category = "Character | Inventory")
	bool PickUpItem(class UInventoryItem* Item);

	/** ДЗ №10: открыть/закрыть инвентарь (клавиша I) */
	UFUNCTION(BlueprintCallable, Category = "Character | Inventory")
	void UseInventory();

	/** A5: перезарядка текущего оружия (F) */
	UFUNCTION(BlueprintCallable, Category = "Character | Weapon")
	void ReloadWeapon();

	/** Надеть/снять оружие */
	void ToggleWeapon();

	/** Переключить тип выстрела (камера / дуло) */
	void ToggleShotOrigin();

	/**
	 * Создает дефолтные InputAction и MappingContext для наземного управления и плавания,
	 * если они не назначены в Blueprint. Нужно, чтобы механика работала без редакторских ассетов.
	 */
	void EnsureInputDefaults();

public:
	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }

	/** Returns CharacterEquipmentComponent subobject **/
	FORCEINLINE class UCharacterEquipmentComponent* GetCharacterEquipmentComponent() const { return CharacterEquipmentComponent; }

	/** Returns CharacterAttributesComponent subobject (HP, стамина) **/
	FORCEINLINE class UCharacterAttributesComponent* GetCharacterAttributesComponent() const { return CharacterAttributesComponent; }

	/** ДЗ №10: компонент инвентаря */
	FORCEINLINE class UCharacterInventoryComponent* GetInventoryComponent() const { return InventoryComponent; }

	/**
	 * Включает/выключает режим стрейфа (как в референсном проекте: bIsStrafing = !bOrientRotationToMovement).
	 * В стрейфе корпус всегда смотрит по камере (bUseControllerRotationYaw = true), а WASD уводит
	 * перемещение в ноги — благодаря этому Direction в бленд-спейсе становится ненулевым
	 * и играются боковые/задние анимации вместо простого доворота персонажа.
	 */
	void SetStrafeMode(bool bEnabled);

	/** Активен ли режим стрейфа (стрейф-локомоция) */
	UFUNCTION(BlueprintPure, Category = "Character | Movement")
	bool IsStrafing() const { return bIsStrafing; }

	// ДЗ №9: мантл. Перенесено из After_02_04 (GCBaseCharacter + LedgeDetectorComponent).

/** Компонент экипировки: выдает оружие и переключает его наличие */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character | Components")
	class UCharacterEquipmentComponent* CharacterEquipmentComponent;

	/** Компонент атрибутов: HP и стамина (A3) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character | Components")
	class UCharacterAttributesComponent* CharacterAttributesComponent;

	/** ДЗ №10: инвентарь слотов (подбор/выброс/сортировка) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character | Components")
	class UCharacterInventoryComponent* InventoryComponent;

	/** ДЗ №9: подтягивание на уступ (mantle). bForce — пропустить CanMantle (вызов с сервера) */
	void Mantle(bool bForce = false);

	/** ДЗ №9: подтягивание идёт (флаг реплицируется, AnimBP гасит плавательный Control Rig) */
	UFUNCTION(BlueprintPure, Category = "Character | Movement")
	bool IsMantling() const { return bIsMantling; }

	/** ДЗ №9: конец мантла — гасит реплицируемый флаг */
	void SetMantlingFinished();

	/** ДЗ №9: сетевая репликация (флаг мантла) */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** ДЗ №9: возвращает свой movement-компонент (машина состояний мантла) */
	FORCEINLINE class UMyProjectMovementComponent* GetMyMovementComponent() const { return MyMovementComponent; }

	/** Команда персонажа для AI-перцепции. Производные (бот) переопределяют в конструкторе */
	FGenericTeamId TeamID = FGenericTeamId(static_cast<uint8>(ETeamID::Player));

protected:
	/** Можно ли сейчас подтянуться (нет активного мантла) */
	bool CanMantle() const;

	/** ДЗ №9: реплицируемый флаг мантла — включает монтаж на всех клиентах */
	UFUNCTION()
	void OnRep_IsMantling();

	UPROPERTY(ReplicatedUsing = OnRep_IsMantling)
	bool bIsMantling = false;

	/** Выбор Low/High настроек мантла по высоте уступа */
	const FMantlingSettings& GetMantlingSettings(float LedgeHeight) const;

	/** ДЗ №9: кэш своего movement-компонента */
	class UMyProjectMovementComponent* MyMovementComponent = nullptr;

	/** ДЗ №9: детектор уступа для мантла */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character | Movement | Mantling")
	class ULedgeDetectorComponent* LedgeDetectorComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character | Movement | Mantling")
	FMantlingSettings HighMantleSettings;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character | Movement | Mantling")
	FMantlingSettings LowMantleSettings;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character | Movement | Mantling", meta = (ClampMin = 0.0f, UIMin = 0.0f))
	float LowMantleMaxHeight = 125.0f;

	/** Режим стрейфа включён (персонаж с оружием: корпус по камере, ноги — в сторону движения) */
	UPROPERTY(ReplicatedUsing = OnRep_IsStrafing, VisibleAnywhere, BlueprintReadOnly, Category = "Character | Movement")
	bool bIsStrafing = false;

	/** ДЗ №9: OnRep стрейфа — клиент включает позу/ориентацию без сервера */
	UFUNCTION()
	void OnRep_IsStrafing();

	/** Применение флагов стрейфа к ориентации (общая часть сервера и OnRep на клиенте) */
	void ApplyStrafeModeLocally();

	/** Бег включён (для AnimBP и стамины в A3) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "Character | Movement")
	bool bIsSprinting = false;

	/** A3: стамина на нуле (реплицируется — AnimBP читает и на чужих клиентах) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "Character | Movement")
	bool bIsOutOfStamina = false;

public:
	/** ДЗ №9 (D): сервер выставляет флаг из compressed-flags FSavedMove — сам по себе он живёт только в компоненте,
	 *  а AnimBP и репликация читают флаг ПЕРСОНАЖА (иначе чужие пешки бегут без анимации) */
	void SetSprintingFromMovement(bool bInSprinting) { bIsSprinting = bInSprinting; }

protected:

	/** Сколько зон сейчас запрещают бег (B2) */
	int32 SprintSuppressCount = 0;
};
