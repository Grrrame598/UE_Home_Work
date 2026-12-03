// Сервис BT «стрелять по цели» (ДЗ №8, этап D).
// Это именно СЕРВИС, а не задача: стрельба идёт фоном, пока активна ветка преследования,
// и не блокирует TickTask преследования.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "STUShootService.generated.h"

/**
 * Пока цель в ключе PlayerActor видна и в пределах дальности — дёргает
 * UAIWeaponComponent::Fire() с интервалом FireInterval.
 * Конус/линию видимости проверяет уже сама трасса ствола, поэтому здесь только дистанция и кулдаун.
 */
UCLASS()
class MYPROJECT_API USTUShootService : public UBTService
{
	GENERATED_BODY()

public:
	USTUShootService();

	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual FString GetStaticDescription() const override;

protected:
	/** Object: цель. Совпадает с BlackboardKeys::PlayerActor */
	UPROPERTY(EditAnywhere, Category = "AI")
	FBlackboardKeySelector TargetActorKey;

	/** Максимальная дистанция огня, см */
	UPROPERTY(EditAnywhere, Category = "AI", meta = (ClampMin = "0.0"))
	float FireRange = 1200.f;

	/** Интервал между выстрелами (темп), секунды */
	UPROPERTY(EditAnywhere, Category = "AI", meta = (ClampMin = "0.05"))
	float FireInterval = 0.5f;

private:
	/** Время следующего выстрела в секундах игрового мира */
	float NextShotTime = 0.f;
};
