#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MyProjectMovementComponent.generated.h"

/** Сохранённый ход с флагами спринта и мантла (Mov 01–03 из лекций). */
class FSavedMove_MyProject : public FSavedMove_Character
{
public:
	typedef FSavedMove_Character Super;

	uint8 bSavedIsSprinting : 1;
	uint8 bSavedIsMantling : 1;

	virtual void Clear() override;
	virtual uint8 GetCompressedFlags() const override;
	virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const override;
	virtual void SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData) override;
	virtual void PrepMoveFor(ACharacter* C) override;
};

/** Продвинутая клиентская предсказательная модель: отдаёт свой FSavedMove. */
class FNetworkPredictionData_Client_MyProject : public FNetworkPredictionData_Client_Character
{
public:
	FNetworkPredictionData_Client_MyProject(const UCharacterMovementComponent& ClientMovement);

	typedef FNetworkPredictionData_Client_Character Super;

	virtual FSavedMovePtr AllocateNewMove() override;
};

/** Параметры мантла (забраться на уступ). Перенесено из After_02_04. */
USTRUCT()
struct FMantlingMovementParameters
{
	GENERATED_BODY()

	FVector InitialLocation = FVector::ZeroVector;
	FRotator InitialRotation = FRotator::ZeroRotator;

	FVector TargetLocation = FVector::ZeroVector;
	FRotator TargetRotation = FRotator::ZeroRotator;

	FVector InitialAnimationLocation = FVector::ZeroVector;

	float Duration = 1.0f;
	float StartTime = 0.0f;

	UPROPERTY()
	class UCurveVector* MantlingCurve = nullptr;
};

UENUM(BlueprintType)
enum class ECustomMovementMode : uint8
{
	CMOVE_None = 0 UMETA(DisplayName = "None"),
	CMOVE_Mantling UMETA(DisplayName = "Mantling"),
	CMOVE_Max UMETA(Hidden)
};

/** Компонент движения персонажа: мантл (ДЗ №9) + крючки для сетевой репликации спринта/мантла.
 *  Взят из After_02_04 (GCBaseCharacterMovementComponent), ветка ладдера убрана — для ДЗ не нужна.
 */
UCLASS()
class MYPROJECT_API UMyProjectMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	/** Угол поворота вокруг цели (форс-поворот во время мантла) */
	virtual void PhysicsRotation(float DeltaTime) override;

	bool IsSprinting() const { return bIsSprinting; }
	void SetSprinting(bool bInSprinting) { bIsSprinting = bInSprinting; }

	/** A3: стамина на нуле — бег и прыжок запрещены, скорость падает до OutOfStaminaSpeed */
	FORCEINLINE bool IsOutOfStamina() const { return bIsOutOfStamina; }
	void SetIsOutOfStamina(bool bInOutOfStamina);

	virtual void StartMantle(const FMantlingMovementParameters& MantlingParameters);
	void EndMantle();

	/** Максимальная скорость с учётом спринта и усталости */
	virtual float GetMaxSpeed() const override;
	bool IsMantling() const;

	/** ДЗ №9: сюда приходится разбор compressed-флагов FSavedMove (спринт/мантл) на сервере */
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;

	/** ДЗ №9: своя клиентская предсказательная модель (без неё флаги не уходят на сервер) */
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;

protected:
	virtual void PhysCustom(float DeltaTime, int32 Iterations) override;
	void PhysMantling(float DeltaTime, int32 Iterations);

	virtual void OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character movement: sprint", meta = (ClampMin = 0.0f, UIMin = 0.0f))
	float SprintSpeed = 800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character movement: sprint", meta = (ClampMin = 0.0f, UIMin = 0.0f))
	float OutOfStaminaSpeed = 300.0f;

private:
	bool bIsSprinting = false;
	/** Разрешение на бросок мантла с сервера (ставится флагом из FSavedMove) */
	bool bWantsToMantle = false;
	bool bIsOutOfStamina = false;

	FMantlingMovementParameters CurrentMantlingParameters;
	FTimerHandle MantlingTimer;

	FRotator ForceTargetRotation = FRotator::ZeroRotator;
	bool bForceRotation = false;
};
