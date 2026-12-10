#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MyProjectMovementComponent.generated.h"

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

	virtual void StartMantle(const FMantlingMovementParameters& MantlingParameters);
	void EndMantle();

	/** Максимальная скорость с учётом спринта и усталости */
	virtual float GetMaxSpeed() const override;
	bool IsMantling() const;

	/** ДЗ №9: сюда позже придёт разбор compressed-флагов FSavedMove (спринт/мантл) */
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;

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
	bool bIsOutOfStamina = false;

	FMantlingMovementParameters CurrentMantlingParameters;
	FTimerHandle MantlingTimer;

	FRotator ForceTargetRotation = FRotator::ZeroRotator;
	bool bForceRotation = false;
};
