// Задача BT «развернуться на цель» (ДЗ №8, этап D).

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "STURotateToTargetTask.generated.h"

/**
 * Доворачивает корпус бота на цель. Instant-задача (Succeeded сразу):
 * в Tick не живёт, потому что преследование/стрельба и так идут в параллельной ветке,
 * а «стоять и смотреть» — это UBTWait с обновлением цели.
 *
 * Важно: у AAICharacter bOrientRotationToMovement = true, поэтому при движении корпус
 * всё равно смотрит по вектору движения; задача нужна для остановленной ветки.
 */
UCLASS()
class MYPROJECT_API USTURotateToTargetTask : public UBTTaskNode
{
	GENERATED_BODY()

public:
	USTURotateToTargetTask();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual FString GetStaticDescription() const override;

protected:
	/** Object: цель. Совпадает с BlackboardKeys::PlayerActor */
	UPROPERTY(EditAnywhere, Category = "AI")
	FBlackboardKeySelector TargetActorKey;

	/** Скорость доворота корпуса к цели, градусов в секунду (0 — повернуть сразу) */
	UPROPERTY(EditAnywhere, Category = "AI", meta = (ClampMin = "0.0"))
	float RotationSpeed = 360.f;
};
