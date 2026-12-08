#include "AI/Services/STUShootService.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/AIComponents/AIWeaponComponent.h"
#include "GameFramework/Pawn.h"
#include "Types/AI/BlackboardKeys.h"

USTUShootService::USTUShootService()
{
	NodeName = TEXT("STU Shoot");
	// Тик сервиса не реже кулдауна, иначе очередь выстрелов «плывёт»
	Interval = 0.1f;
	bNotifyTick = true;

	TargetActorKey.SelectedKeyName = BlackboardKeys::PlayerActor;
	TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(USTUShootService, TargetActorKey), AActor::StaticClass());
}

FString USTUShootService::GetStaticDescription() const
{
	return FString::Printf(TEXT("Стрелять по цели (ключ %s) в %.0f см, темп %.2f с"),
		*TargetActorKey.SelectedKeyName.ToString(), FireRange, FireInterval);
}

void USTUShootService::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	APawn* Pawn = AIController ? AIController->GetPawn() : nullptr;

	if (!IsValid(AIController) || !IsValid(Blackboard) || !IsValid(Pawn))
	{
		return;
	}

	UAIWeaponComponent* WeaponComponent = Pawn->FindComponentByClass<UAIWeaponComponent>();

	if (!IsValid(WeaponComponent) || !WeaponComponent->HasWeapon())
	{
		return;
	}

	AActor* TargetActor = Cast<AActor>(Blackboard->GetValueAsObject(TargetActorKey.SelectedKeyName));

	if (!IsValid(TargetActor))
	{
		return;
	}

	// Дальность считаем от дула (оно выше центра капсулы), с запасом на габариты цели
	const float Distance = FVector::Dist(Pawn->GetActorLocation(), TargetActor->GetActorLocation());

	if (Distance > FireRange)
	{
		return;
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();

	if (CurrentTime < NextShotTime)
	{
		return;
	}

	NextShotTime = CurrentTime + FireInterval;
	WeaponComponent->Fire();
}
