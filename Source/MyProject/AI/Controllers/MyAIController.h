// AI-контроллер бота: восприятие игрока + запуск Behavior Tree (ДЗ №8, этап C).

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Types/MyProjectTypes.h"
#include "MyAIController.generated.h"

class UAIPerceptionComponent;
class UAISenseConfig_Sight;
class UBehaviorTree;

/**
 * Запускает BT на Pawn при Possess и владеет UAIPerceptionComponent.
 * Восприятие настроено так, чтобы не видеть своих: DetectionByAffiliation с фильтром по вражде,
 * вражда определяется через IGenericTeamAgentInterface на персонажах (см. AMyProjectCharacter::GetGenericTeamId).
 */
UCLASS()
class MYPROJECT_API AMyAIController : public AAIController
{
	GENERATED_BODY()

public:
	AMyAIController();

	/** Команда контроллера: по ней AIPerception решает, кого считать врагом */
	virtual FGenericTeamId GetGenericTeamId() const override { return FGenericTeamId(static_cast<uint8>(ETeamID::Enemy)); }

	/** Поведение, которое контроллер запускает при Possess (ставится в BP_AIBot) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI")
	UBehaviorTree* BehaviorTreeAsset;

protected:
	virtual void OnPossess(APawn* InPawn) override;

	/** Обновление чёрной доски по событию восприятия: пишем PlayerActor, когда враг замечен */
	UFUNCTION()
	void OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	UAIPerceptionComponent* AIPerceptionComponent;

	UPROPERTY()
	UAISenseConfig_Sight* SightConfig;
};
