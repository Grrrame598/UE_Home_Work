// Задача BT «уйти в укрытие» (ДЗ №8, этап E).

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "STUFindCoverTask.generated.h"

class ACoverPoint;

struct FSTUFindCoverTaskMemory
{
	/** Запрос MoveTo: по нему отличаем своё завершение движения от чужого */
	uint32 MoveRequestID = 0;

	/** Найденная точка: бронь снимаем в AbortTask, если до неё не дошли */
	TWeakObjectPtr<ACoverPoint> ReservedCover;
};

/**
 * Берёт ближайшее свободное укрытие (UAICoverComponent::FindCoverPoint), бронирует его,
 * пишет позицию в ключ NextLocation и идёт туда. По прибытии разворачивается спиной к угрозе.
 * Укрытий нет — Failed, дерево уходит в погоню/патруль.
 */
UCLASS()
class MYPROJECT_API USTUFindCoverTask : public UBTTaskNode
{
	GENERATED_BODY()

public:
	USTUFindCoverTask();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual uint16 GetInstanceMemorySize() const override { return sizeof(FSTUFindCoverTaskMemory); }
	virtual FString GetStaticDescription() const override;

protected:
	/** Vector: позиция укрытия. Совпадает с BlackboardKeys::NextLocation */
	UPROPERTY(EditAnywhere, Category = "AI")
	FBlackboardKeySelector CoverLocationKey;

	/** Object (ACoverPoint*): занятое укрытие. Совпадает с BlackboardKeys::CoverPointActor */
	UPROPERTY(EditAnywhere, Category = "AI")
	FBlackboardKeySelector CoverPointKey;

	/** Vector: откуда стреляли (угроза). Совпадает с BlackboardKeys::LastDamageLocation */
	UPROPERTY(EditAnywhere, Category = "AI")
	FBlackboardKeySelector ThreatLocationKey;

	/** Дистанция прибытия в укрытие */
	UPROPERTY(EditAnywhere, Category = "AI", meta = (ClampMin = "10.0"))
	float AcceptanceRadius = 100.f;
};
