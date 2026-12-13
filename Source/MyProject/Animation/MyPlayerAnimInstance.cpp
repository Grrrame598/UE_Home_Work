// Анимационный инстанс персонажа: передаёт в AnimBP данные для оружия и Aim Offset.

#include "MyPlayerAnimInstance.h"

#include "MyProject.h"
#include "Components/CharacterComponents/CharacterEquipmentComponent.h"
#include "GameFramework/Character.h"
#include "Characters/MyPlayerCharacter.h"
#include "Components/Movement/MyProjectMovementComponent.h"

void UMyPlayerAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	CachedCharacter = Cast<AMyPlayerCharacter>(TryGetPawnOwner());
}

void UMyPlayerAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (!CachedCharacter)
	{
		CachedCharacter = Cast<AMyPlayerCharacter>(TryGetPawnOwner());
	}

	if (!CachedCharacter)
	{
		return;
	}

	// ЗОНД 13.12: что реально видит AnimBP (раз в секунду, без спама)
	{
		static float ZondNextPrint = 0.f;
		const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

		if (Now >= ZondNextPrint)
		{
			ZondNextPrint = Now + 1.f;
			const AActor* OwnerActor = CachedCharacter.Get();
			UE_LOG(LogMyProject, Log, TEXT("[ZOND-ANIM] [NetMode=%d] %s: ItemType=%d, Strafe=%d, Role=%s, Strafing=%d, Mesh=%d"),
				(OwnerActor && OwnerActor->GetWorld()) ? static_cast<int32>(OwnerActor->GetWorld()->GetNetMode()) : -1,
				*GetNameSafe(OwnerActor), static_cast<int32>(CurrentEquippedItemType), bIsStrafing ? 1 : 0,
				OwnerActor ? *UEnum::GetValueAsString(OwnerActor->GetLocalRole()) : TEXT("null"),
				IsValid(CachedCharacter.Get()) ? CachedCharacter->IsStrafing() : 0,
				IsValid(CachedCharacter.Get()) && CachedCharacter->GetMesh() ? 1 : 0);
		}
	}

	// Данные для Aim Offset
	AimRotation = CachedCharacter->GetBaseAimRotation();
	AimPitch = FMath::ClampAngle(AimRotation.Pitch, -90.f, 90.f);
	AimYaw = FRotator::NormalizeAxis(AimRotation.Yaw - CachedCharacter->GetActorRotation().Yaw);

	// Поза зависит от того, экипировано ли оружие
	if (const UCharacterEquipmentComponent* EquipmentComponent = CachedCharacter->GetCharacterEquipmentComponent())
	{
		CurrentEquippedItemType = EquipmentComponent->GetCurrentEquippedItemType();
	}

	// Для бленд-спейсов движения: горизонтальная скорость и направление относительно персонажа
	const FVector Velocity = CachedCharacter->GetVelocity();
	Speed = Velocity.Size2D();

	// Стрейф-локомоция: корпус по камере, ноги — по направлению ввода
	bIsStrafing = CachedCharacter->IsStrafing();

	// ЗОНД 13.12: печатаем ПОСЛЕ пересчёта — видно, обновляется ли тип в анимации

	// Спринт и присед (A2) — входы State Machine в ABP_Manny
	bIsSprinting = CachedCharacter->IsSprinting();
	bIsCrouching = CachedCharacter->bIsCrouched;

	// ДЗ №9: мантл активен — граф обходит оружейный слой (иначе пистолетная поза перебивает монтаж)
	if (const UMyProjectMovementComponent* MovementComponent = CachedCharacter->GetMyMovementComponent())
	{
		bIsMantling = MovementComponent->IsMantling();
	}

	// Аналог UKismetAnimationLibrary::CalculateDirection — чтобы не зависеть от нод шаблона в AnimGraph
	Direction = 0.f;
	if (!Velocity.IsNearlyZero())
	{
		const FVector NormalizedVelocity = Velocity.GetSafeNormal2D();
		const FMatrix ActorRotationMatrix = FRotationMatrix(CachedCharacter->GetActorRotation());
		const FVector ForwardVector = ActorRotationMatrix.GetScaledAxis(EAxis::X);
		const FVector RightVector = ActorRotationMatrix.GetScaledAxis(EAxis::Y);

		const float ForwardDeltaDegrees = FMath::RadiansToDegrees(
			FMath::Acos(FMath::Clamp(FVector::DotProduct(ForwardVector, NormalizedVelocity), -1.f, 1.f)));

		Direction = FVector::DotProduct(RightVector, NormalizedVelocity) < 0.f ? -ForwardDeltaDegrees : ForwardDeltaDegrees;
	}
}
