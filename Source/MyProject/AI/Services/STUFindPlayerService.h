// Сервис BT «найти игрока»: пишет в Blackboard ближайшего видимого врага и флаг потери (ДЗ №8, этап C).

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "STUFindPlayerService.generated.h"

/**
 * По тику опрашивает UAIPerceptionComponent контроллера и пишет в ключ PlayerActor врага,
 * которого сейчас видно. Если не видно никого — ставит IsInvestigating и чистит ключ.
 * Второй сервис для этого не нужен: цель обновляется здесь, а не в OnTargetPerceptionUpdated,
 * потому что восприятие может «моргнуть», а сервис видит устойчивую картину на текущем кадре.
 */
UCLASS()
class MYPROJECT_API USTUFindPlayerService : public UBTService
{
	GENERATED_BODY()

public:
	USTUFindPlayerService();

	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual FString GetStaticDescription() const override;

protected:
	/** Object: найденный враг. Совпадает с BlackboardKeys::PlayerActor */
	UPROPERTY(EditAnywhere, Category = "AI")
	FBlackboardKeySelector PlayerActorKey;

	/** Bool: никого не видно — ветка проверки последней известной точки */
	UPROPERTY(EditAnywhere, Category = "AI")
	FBlackboardKeySelector IsInvestigatingKey;
};
