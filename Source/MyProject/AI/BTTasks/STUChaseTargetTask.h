// Задача BT «преследовать цель»: MoveTo по актёру из ключа PlayerActor (ДЗ №8, этап D).

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "STUChaseTargetTask.generated.h"

struct FSTUChaseTargetTaskMemory
{
	/** Запрос MoveToToActor: по нему отличаем своё завершение движения от чужого */
	uint32 MoveRequestID = 0;
};

/**
 * Идёт за целью, пока её видно. Цель пропала — задача проваливается, Selector уводит
 * бота в ветку проверки последней известной точки (LastDamageLocation ставит OnTargetPerceptionUpdated).
 */
UCLASS()
class MYPROJECT_API USTUChaseTargetTask : public UBTTaskNode
{
	GENERATED_BODY()

public:
	USTUChaseTargetTask();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual uint16 GetInstanceMemorySize() const override { return sizeof(FSTUChaseTargetTaskMemory); }
	virtual FString GetStaticDescription() const override;

protected:
	/** Object: преследуемая цель. Совпадает с BlackboardKeys::PlayerActor */
	UPROPERTY(EditAnywhere, Category = "AI")
	FBlackboardKeySelector TargetActorKey;

	/** Дистанция, с которой считается, что цель догнали */
	UPROPERTY(EditAnywhere, Category = "AI", meta = (ClampMin = "50.0"))
	float AcceptanceRadius = 150.f;
};
