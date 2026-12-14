// Декоратор BT «проверить наличие оружия» (фидбек ДЗ №8, п.2).
// На ветке поиска/убегания ставится с инверсией (инвертирование в редакторе, галочка на узле):
// ветка живёт, пока HasWeapon == false. На ветке погони — без инверсии.
// Abort-режим Both через Observer: подобрал оружие -> ветка поиска сразу гаснет.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "Types/AI/BlackboardKeys.h"
#include "STUHasWeaponDecorator.generated.h"

UCLASS()
class MYPROJECT_API USTUHasWeaponDecorator : public UBTDecorator
{
	GENERATED_BODY()

public:
	USTUHasWeaponDecorator();

	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
	virtual FString GetStaticDescription() const override;

protected:
	/** Bool — у бота есть оружие (пишет STUUpdateWeaponStatusService) */
	UPROPERTY(EditAnywhere, Category = "Weapon")
	FBlackboardKeySelector HasWeaponKey;
};
