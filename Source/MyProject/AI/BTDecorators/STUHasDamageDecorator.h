// Декоратор BT «бот получил урон» (ДЗ №8, этап E).

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "STUHasDamageDecorator.generated.h"

/**
 * Пропускает ветку, только если AMyAIController::HasRecentDamage(), т.е. Damage-sense
 * зафиксировал попадание не более DamageMemoryTime секунд назад.
 * Abort Self: как только попали, дерево само снимает ветку и уходит в укрытие.
 */
UCLASS()
class MYPROJECT_API USTUHasDamageDecorator : public UBTDecorator
{
	GENERATED_BODY()

public:
	USTUHasDamageDecorator();

	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
	virtual FString GetStaticDescription() const override;
};
