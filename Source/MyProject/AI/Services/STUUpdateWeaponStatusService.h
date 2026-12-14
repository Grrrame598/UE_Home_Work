// Сервис BT «обновить признак оружия» (фидбек ДЗ №8, п.2).
// Каждые Interval секунд пишет в ключ HasWeapon реальное состояние UAIWeaponComponent.
// Благодаря нему дерево само переключается: подобрал оружие -> HasWeapon=true -> ветки поиска и убегания гаснут.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "Types/AI/BlackboardKeys.h"
#include "STUUpdateWeaponStatusService.generated.h"

UCLASS()
class MYPROJECT_API USTUUpdateWeaponStatusService : public UBTService
{
	GENERATED_BODY()

public:
	USTUUpdateWeaponStatusService();

	virtual FString GetStaticDescription() const override;

protected:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

	/** Bool — у бота есть оружие */
	UPROPERTY(EditAnywhere, Category = "Weapon")
	FBlackboardKeySelector HasWeaponKey;
};
