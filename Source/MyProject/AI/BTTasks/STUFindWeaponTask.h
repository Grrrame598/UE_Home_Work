// Task BT «найти оружие на карте» (фидбек ДЗ №8, п.2).
// Ищет ближайший доступный APickupWeapon в радиусе SearchRadius, пишет его в ключ и в NextLocation.
// Если не нашёл — Fail: дерево уйдёт на ветку убегания.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "Types/AI/BlackboardKeys.h"
#include "STUFindWeaponTask.generated.h"

UCLASS()
class MYPROJECT_API USTUFindWeaponTask : public UBTTaskNode
{
	GENERATED_BODY()

public:
	USTUFindWeaponTask();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual FString GetStaticDescription() const override;

protected:
	/** Object (APickupWeapon*) — найденный пикап, читает STUPickupWeaponTask */
	UPROPERTY(EditAnywhere, Category = "Weapon")
	FBlackboardKeySelector PickupActorKey;

	/** Vector — позиция пикапа для STUMoveToWeaponTask */
	UPROPERTY(EditAnywhere, Category = "Weapon")
	FBlackboardKeySelector PickupLocationKey;

	/** Радиус поиска оружия от бота (см). Бот не видит сквозь стены — ищем просто по дистанции */
	UPROPERTY(EditAnywhere, Category = "Weapon")
	float SearchRadius = 2500.f;
};
