// Task BT «убегать от цели» (фидбек ДЗ №8, п.2): безоружный бот увеличивает дистанцию до UnarmedSafeDistance.
// Добежал до безопасной дистанции — Succeeded, дерево уходит на патруль («успокаивается»).

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "Types/AI/BlackboardKeys.h"
#include "STUFleeFromTargetTask.generated.h"

struct FSTUFleeMemory
{
	uint32 MoveRequestID = 0;
	float NextRepickTime = 0.f;
};

UCLASS()
class MYPROJECT_API USTUFleeFromTargetTask : public UBTTaskNode
{
	GENERATED_BODY()

public:
	USTUFleeFromTargetTask();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual uint16 GetInstanceMemorySize() const override { return sizeof(FSTUFleeMemory); }
	virtual FString GetStaticDescription() const override;

protected:
	/** Object — от кого убегаем */
	UPROPERTY(EditAnywhere, Category = "Flee")
	FBlackboardKeySelector TargetActorKey;

	/** Дистанция, на которой считаем себя в безопасности и прекращаем бег */
	UPROPERTY(EditAnywhere, Category = "Flee")
	float SafeDistance = 1500.f;

	/** На сколько см убегать от цели за один рывок */
	UPROPERTY(EditAnywhere, Category = "Flee")
	float FleeDistance = 1200.f;

	/** Как часто пересчитывать точку бега, пока цель двигается (с) */
	UPROPERTY(EditAnywhere, Category = "Flee")
	float RepickInterval = 1.f;

private:
	/** Считает точку на FleeDistance от цели и запускает MoveTo */
	EBTNodeResult::Type StartFlee(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, const AActor* TargetActor);
};
