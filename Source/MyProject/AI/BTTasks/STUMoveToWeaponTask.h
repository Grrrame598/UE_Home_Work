// Task BT «бежать к оружию» (фидбек ДЗ №8, п.2). MoveTo по позиции из черной доски.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "Types/AI/BlackboardKeys.h"
#include "STUMoveToWeaponTask.generated.h"

struct FSTUMoveToWeaponMemory
{
	/** Номер запроса MoveTo — чтобы не спутать своё завершение с чужим */
	uint32 MoveRequestID = 0;
};

UCLASS()
class MYPROJECT_API USTUMoveToWeaponTask : public UBTTaskNode
{
	GENERATED_BODY()

public:
	USTUMoveToWeaponTask();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual uint16 GetInstanceMemorySize() const override { return sizeof(FSTUMoveToWeaponMemory); }
	virtual FString GetStaticDescription() const override;

protected:
	/** Vector — куда бежать (пишет STUFindWeaponTask) */
	UPROPERTY(EditAnywhere, Category = "Weapon")
	FBlackboardKeySelector PickupLocationKey;

	/** Радиус, с которого считаем, что добежали до оружия */
	UPROPERTY(EditAnywhere, Category = "Weapon")
	float AcceptanceRadius = 100.f;
};
