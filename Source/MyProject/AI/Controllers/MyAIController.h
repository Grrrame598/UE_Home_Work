// AI-контроллер бота: восприятие игрока + запуск Behavior Tree (ДЗ №8, этап C).

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Types/MyProjectTypes.h"
#include "MyAIController.generated.h"

class UAIPerceptionComponent;
class UAISenseConfig_Sight;
class UAISenseConfig_Damage;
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

	/** Лежит ли бот под огнём (для декоратора STUHasDamageDecorator) */
	UFUNCTION(BlueprintPure, Category = "AI")
	bool HasRecentDamage() const;

protected:
	virtual void OnPossess(APawn* InPawn) override;

	/** Признак «получал урон»: ставится Damage-sense, снимается по таймеру в OnTargetPerceptionUpdated */
	bool bHasRecentDamage = false;

	/** Сколько секунд считать урон «свежим» */
	UPROPERTY(EditDefaultsOnly, Category = "AI")
	float DamageMemoryTime = 5.f;

	/** Когда урон был получен последний раз */
	float LastDamageTime = 0.f;
	UFUNCTION()
	void OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	UAIPerceptionComponent* AIPerceptionComponent;

	UPROPERTY()
	UAISenseConfig_Sight* SightConfig;

	/** Damage sense: даёт позицию стрелка, даже если стреляли из-за спины */
	UPROPERTY()
	UAISenseConfig_Damage* DamageConfig;
};
