// Декоратор BT «видит цель»: пропускает ветку, только если PlayerActor в чёрной доске не пуст (ДЗ №8, этап C).

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "STUCanSeeTargetDecorator.generated.h"

/**
 * Observer-декоратор на ключе PlayerActor: ветка активна, пока ключ заполнен.
 * Abort-режим Both — как только цель пропала, ветка снимается и Selector уходит в патруль,
 * без ожидания нового тика сервиса.
 */
UCLASS()
class MYPROJECT_API USTUCanSeeTargetDecorator : public UBTDecorator
{
	GENERATED_BODY()

public:
	USTUCanSeeTargetDecorator();

	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
	virtual FString GetStaticDescription() const override;

protected:
	/** Object: цель. Совпадает с BlackboardKeys::PlayerActor */
	UPROPERTY(EditAnywhere, Category = "AI")
	FBlackboardKeySelector PlayerActorKey;
};
