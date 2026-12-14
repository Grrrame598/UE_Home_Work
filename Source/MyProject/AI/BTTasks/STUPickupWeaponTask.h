// Task BT «подобрать оружие» (фидбек ДЗ №8, п.2).
// На дистанции PickupRadius вызывает UAIWeaponComponent::PickupWeapon и пишет HasWeapon=true.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "Types/AI/BlackboardKeys.h"
#include "STUPickupWeaponTask.generated.h"

UCLASS()
class MYPROJECT_API USTUPickupWeaponTask : public UBTTaskNode
{
	GENERATED_BODY()

public:
	USTUPickupWeaponTask();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual FString GetStaticDescription() const override;

protected:
	/** Object (APickupWeapon*) — что подбираем (пишет STUFindWeaponTask) */
	UPROPERTY(EditAnywhere, Category = "Weapon")
	FBlackboardKeySelector PickupActorKey;

	/** Bool — у бота есть оружие; после подбора ветка поиска/убегания выключается */
	UPROPERTY(EditAnywhere, Category = "Weapon")
	FBlackboardKeySelector HasWeaponKey;

	/** Дистанция, с которой оружие считается поднятым — бот не должен влезать в сам пикап */
	UPROPERTY(EditAnywhere, Category = "Weapon")
	float PickupRadius = 300.f;
};
