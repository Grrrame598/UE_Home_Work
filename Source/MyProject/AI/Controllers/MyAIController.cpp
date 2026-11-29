#include "AI/Controllers/MyAIController.h"

#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BrainComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISense_Damage.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISenseConfig_Damage.h"
#include "Types/AI/BlackboardKeys.h"

AMyAIController::AMyAIController()
{
	AIPerceptionComponent = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerception"));
	SetPerceptionComponent(*AIPerceptionComponent);

	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = 2000.f;
	SightConfig->LoseSightRadius = 2500.f;
	// Половина FOV: 60 => 120 градусов обзора
	SightConfig->PeripheralVisionAngleDegrees = 60.f;
	SightConfig->SetMaxAge(5.f);
	SightConfig->AutoSuccessRangeFromLastSeenLocation = 500.f;

	// Нейтралов не видим: цель — только враги (игрок). Вражда берётся из IGenericTeamAgentInterface
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = false;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = false;

	AIPerceptionComponent->ConfigureSense(*SightConfig);

	// Damage sense: сам по себе факт урона не даёт позицию стрелка, но StimulusLocation = точка попадания;
	// направление на стрелка берётся из события OnTargetPerceptionUpdated. Радиус не задаём —
	// Damage-сенс реагирует на UAISense_Damage::ReportDamageEvent, а не на радиус.
	DamageConfig = CreateDefaultSubobject<UAISenseConfig_Damage>(TEXT("DamageConfig"));
	AIPerceptionComponent->ConfigureSense(*DamageConfig);
	AIPerceptionComponent->SetDominantSense(SightConfig->GetSenseImplementation());

	AIPerceptionComponent->OnTargetPerceptionUpdated.AddDynamic(this, &AMyAIController::OnTargetPerceptionUpdated);
}

void AMyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// Команда контроллера — от неё зависит, кого AIPerception считает врагом
	SetGenericTeamId(GetGenericTeamId());

	if (IsValid(BehaviorTreeAsset))
	{
		RunBehaviorTree(BehaviorTreeAsset);
	}
}

void AMyAIController::OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	UBlackboardComponent* BB = GetBlackboardComponent();

	if (!IsValid(BB) || !IsValid(Actor))
	{
		return;
	}

	if (Stimulus.Type == UAISense::GetSenseID<UAISense_Damage>())
	{
		// Урон: StimulusLocation = точка попадания, Actor = тот, кто нанёс.
		// Пишем стрелка в цель: даже если его не видно, бот пойдёт проверять точку и искать укрытие
		bHasRecentDamage = true;
		LastDamageTime = GetWorld()->GetTimeSeconds();

		BB->SetValueAsObject(BlackboardKeys::PlayerActor, Actor);
		BB->SetValueAsVector(BlackboardKeys::LastDamageLocation, Actor->GetActorLocation());
		BB->SetValueAsBool(BlackboardKeys::IsInvestigating, true);
		return;
	}

	if (Stimulus.WasSuccessfullySensed())
	{
		BB->SetValueAsObject(BlackboardKeys::PlayerActor, Actor);
		BB->SetValueAsBool(BlackboardKeys::IsInvestigating, false);
		return;
	}

	BB->SetValueAsVector(BlackboardKeys::LastDamageLocation, Stimulus.StimulusLocation);

	if (BB->GetValueAsObject(BlackboardKeys::PlayerActor) == Actor)
	{
		BB->SetValueAsBool(BlackboardKeys::IsInvestigating, true);
	}
}

bool AMyAIController::HasRecentDamage() const
{
	if (!bHasRecentDamage)
	{
		return false;
	}

	// «Свежий» урон истекает сам: иначе бот будет бегать в укрытие вечно после одного попадания
	return GetWorld() && (GetWorld()->GetTimeSeconds() - LastDamageTime) < DamageMemoryTime;
}
