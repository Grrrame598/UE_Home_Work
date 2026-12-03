// Задача BT «идти к следующей точке патруля» (ДЗ №8).

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "Types/MyProjectTypes.h"
#include "STUPatrolTask.generated.h"

class UAIPatrollingComponent;

struct FSTUPatrolTaskMemory
{
	/** Номер текущего запроса MoveTo: нужен, чтобы отличить чужое завершение движения от своего */
	uint32 MoveRequestID = 0;

	/** Ветку прервали (например, бот увидел игрока) — по завершении не двигаемся дальше по маршруту */
	bool bWasAborted = false;
};

/**
 * Берёт следующую точку маршрута, пишет её в ключ NextLocation и идёт туда (MoveToLocation).
 * Возвращает InProgress: задача завершится, когда AIController сообщит FinishMove.
 */
UCLASS()
class MYPROJECT_API USTUPatrolTask : public UBTTaskNode
{
	GENERATED_BODY()

public:
	USTUPatrolTask();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual uint16 GetInstanceMemorySize() const override { return sizeof(FSTUPatrolTaskMemory); }
	virtual FString GetStaticDescription() const override;

protected:
	/** Прибытие в точку: следующая точка маршрута, пункт назначения MoveTo */
	UPROPERTY(EditAnywhere, Category = "Patrol")
	FBlackboardKeySelector NextLocationKey;
};
