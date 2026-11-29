#include "AI/BTDecorators/STUCanSeeTargetDecorator.h"

#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Types/AI/BlackboardKeys.h"

USTUCanSeeTargetDecorator::USTUCanSeeTargetDecorator()
{
	NodeName = TEXT("STU Can See Target");
	PlayerActorKey.SelectedKeyName = BlackboardKeys::PlayerActor;
	// Ключ меняет сервис поиска — подписываемся на его изменения, чтобы декоратор пересчитался сам
	PlayerActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(USTUCanSeeTargetDecorator, PlayerActorKey), AActor::StaticClass());
}

FString USTUCanSeeTargetDecorator::GetStaticDescription() const
{
	return FString::Printf(TEXT("Видит цель (ключ %s не пуст)"), *PlayerActorKey.SelectedKeyName.ToString());
}

bool USTUCanSeeTargetDecorator::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();

	if (!IsValid(Blackboard))
	{
		return false;
	}

	return IsValid(Cast<AActor>(Blackboard->GetValueAsObject(PlayerActorKey.SelectedKeyName)));
}
