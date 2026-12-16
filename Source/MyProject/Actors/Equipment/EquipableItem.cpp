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
