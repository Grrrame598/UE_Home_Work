// База любого надеваемого предмета. ДЗ №6.

#include "EquipableItem.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "MyProject.h"
#include "TimerManager.h"

AEquipableItem::AEquipableItem()
{
	PrimaryActorTick.bCanEverTick = false;

	// ДЗ №9: репликация нужна и для состояния (слот/патроны), и для Server RPC выстрела
	bReplicates = true;
}

void AEquipableItem::BeginPlay()
{
	Super::BeginPlay();

	// Подстраховка: если BP/спавн сбросили флаг — возвращаем его до первого выстрела
	if (!bReplicates)
	{
		SetReplicates(true);
	}

	// ДИАГНОСТИКА: снимаем состояние сразу после BeginPlay
	PrintDiagState(TEXT("BeginPlay"));

	// Зонд роли по таймеру (NextTick убран: к этому моменту роль ещё не приезжает)
	if (UWorld* World = GetWorld())
	{
		FTimerHandle DelayedHandle;
		World->GetTimerManager().SetTimer(DelayedHandle, FTimerDelegate::CreateLambda([this]()
		{
			if (this && IsValid(this))
			{
				PrintDiagState(TEXT("Delayed0.5s"));
			}
		}), 0.5f, false);
	}
}

void AEquipableItem::PrintDiagState(const TCHAR* Tag) const
{
	const AActor* OwnerActor = GetOwner();
	const APawn* OwnerPawn = Cast<APawn>(OwnerActor);
	const AController* OwnerCtrl = OwnerPawn ? OwnerPawn->GetController() : nullptr;
	UE_LOG(LogMyProject, Log, TEXT("[EquipDIAG %s] %s: Role=%s, RemoteRole=%s, Owner=%s, OwnerCtrl=%s, ItemNetConn=%s, OwnerNetConn=%s, HasAuth=%d, NetMode=%d"),
		Tag, *GetName(),
		*UEnum::GetValueAsString(GetLocalRole()),
		*UEnum::GetValueAsString(GetRemoteRole()),
		*GetNameSafe(OwnerActor),
		*GetNameSafe(OwnerCtrl),
		*GetNameSafe(GetNetConnection()),
		*GetNameSafe(OwnerActor ? OwnerActor->GetNetConnection() : nullptr),
		HasAuthority() ? 1 : 0,
		(int32)GetNetMode());
}

void AEquipableItem::OnEquipped(USkeletalMeshComponent* CharacterMesh, FName SocketName)
{
	if (CharacterMesh)
	{
		AttachToComponent(CharacterMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketName);
	}

	SetActorHiddenInGame(false);
}

void AEquipableItem::OnUnequipped(USkeletalMeshComponent* CharacterMesh, FName SocketName)
{
	if (CharacterMesh && !SocketName.IsNone())
	{
		AttachToComponent(CharacterMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketName);
		SetActorHiddenInGame(false);
		return;
	}

	// Сокета нет (например, ещё не создан в скелете) — просто скрываем предмет
	SetActorHiddenInGame(true);
}
