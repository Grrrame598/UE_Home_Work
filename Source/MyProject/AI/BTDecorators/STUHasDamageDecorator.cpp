#include "AI/BTDecorators/STUHasDamageDecorator.h"

#include "AI/Controllers/MyAIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"

USTUHasDamageDecorator::USTUHasDamageDecorator()
{
	NodeName = TEXT("STU Has Damage");
	// Флаг урона живёт в контроллере, а не в BB: без тика декоратор не узнаёт о попадании
	bNotifyTick = true;
}

FString USTUHasDamageDecorator::GetStaticDescription() const
{
	return TEXT("Бот недавно получил урон (Damage sense)");
}

bool USTUHasDamageDecorator::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	const AMyAIController* MyController = Cast<AMyAIController>(OwnerComp.GetAIOwner());
	return IsValid(MyController) && MyController->HasRecentDamage();
}

uint16 USTUHasDamageDecorator::GetInstanceMemorySize() const
{
	return sizeof(FSTUHasDamageMemory);
}

void USTUHasDamageDecorator::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	// Наблюдаемый ключ тут не поможет: HasRecentDamage — отдельный флаг контроллера.
	// Переоцениваем дерево только в момент смены состояния, а не каждый тик
	const AMyAIController* MyController = Cast<AMyAIController>(OwnerComp.GetAIOwner());
	const bool bHasDamage = IsValid(MyController) && MyController->HasRecentDamage();

	FSTUHasDamageMemory* Memory = CastInstanceNodeMemory<FSTUHasDamageMemory>(NodeMemory);

	if (bHasDamage != Memory->bLastHasDamage)
	{
		Memory->bLastHasDamage = bHasDamage;
		OwnerComp.RequestExecution(this);
	}
}
