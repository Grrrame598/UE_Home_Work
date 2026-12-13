// Базовый абстрактный класс оружия (ДЗ №5).

#include "BaseWeapon.h"

#include "RangeWeaponItem.h"

#include "MyProject.h"
#include "Characters/MyPlayerCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/Weapon/WeaponBarellComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"

ABaseWeapon::ABaseWeapon()
{
	PrimaryActorTick.bCanEverTick = false;

	WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
	SetRootComponent(WeaponMesh);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponMesh->SetGenerateOverlapEvents(false);

	// Компонент ствола крепится к мешу без сокета: в BP его просто ставят на дуло.
	WeaponBarell = CreateDefaultSubobject<UWeaponBarellComponent>(TEXT("WeaponBarell"));
	WeaponBarell->SetupAttachment(WeaponMesh);
}

void ABaseWeapon::GetShotOrigin(FVector& OutStart, FVector& OutDirection, AController*& OutInstigator) const
{
	OutInstigator = nullptr;

	// Владельцем оружия является персонаж (см. UCharacterEquipmentComponent)
	if (const APawn* OwnerPawn = Cast<APawn>(GetOwner()))
	{
		OutInstigator = OwnerPawn->GetController();
	}

	// Тип выстрела №1: из камеры игрока
	if (ShotOriginType == EShotOrigin::Camera && IsValid(OutInstigator))
	{
		FVector ViewLocation = FVector::ZeroVector;
		FRotator ViewRotation = FRotator::ZeroRotator;
		OutInstigator->GetPlayerViewPoint(ViewLocation, ViewRotation);

		OutStart = ViewLocation;
		OutDirection = ViewRotation.Vector();
		return;
	}

	// Тип выстрела №2: из дула оружия
	OutStart = WeaponBarell ? WeaponBarell->GetComponentLocation() : GetActorLocation();
	OutDirection = WeaponBarell ? WeaponBarell->GetForwardVector() : GetActorForwardVector();
}

void ABaseWeapon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// REPNOTIFY_Always: содержимое может совпасть — эффекты должны сыграть всё равно
	DOREPLIFETIME_CONDITION_NOTIFY(ABaseWeapon, LastShotsInfo, COND_SkipOwner, REPNOTIFY_Always);
}

void ABaseWeapon::OnRep_LastShotsInfo()
{
	// Остальные клиенты видят выстрел: трасса и вспышка, без урона (урон считает только сервер)
	if (WeaponBarell)
	{
		for (const FShotInfo& ShotInfo : LastShotsInfo)
		{
			WeaponBarell->PlayShotFX(ShotInfo);
		}
	}

	// Монтаж здесь НЕ играем: OnRep исполняется и на сервере (вызван вручную из ServerShot),
	// иначе ServerShot(клиент) + OnRep(сервер) + OnRep(остальные) = 3 вызова Multicast на каждый выстрел.
	// Единственная точка запуска монтажа у всех — AMyPlayerCharacter::Multicast_PlayFireMontage
	// (из RangeWeaponItem::ServerShot_Implementation / Shot).
#if 0
	// Монтаж — через Multicast от самого оружия: у чужих копий Items пуст (предметы в мир не приезжают),
	// поэтому GetCurrentWeapon() там = nullptr, а тут монтаж известен точно
	// ДЗ №9: монтаж стрельбы остальным — через персонажа (у оружия нет NetConnection,
	// Multicast с него не доставляется). Свои/сервер/все: см. AMyPlayerCharacter::Multicast_PlayFireMontage
	if (AMyPlayerCharacter* OwnerCharacter = Cast<AMyPlayerCharacter>(GetOwner()))
	{
		if (ARangeWeaponItem* RangeWeapon = Cast<ARangeWeaponItem>(this))
		{
			if (UAnimMontage* Montage = RangeWeapon->GetCharacterFireMontage())
			{
				OwnerCharacter->Multicast_PlayFireMontage(Montage);
			}
		}
	}
#endif
}

void ABaseWeapon::ServerShot_Implementation(const TArray<FShotInfo>& ShotsInfo)
{
	if (!HasAuthority() || !WeaponBarell)
	{
		return;
	}

	LastShotsInfo = ShotsInfo;
	OnRep_LastShotsInfo();   // на сервере OnRep сам не вызывается — играем эффекты явно

	AController* InstigatorController = nullptr;
	if (const APawn* OwnerPawn = Cast<APawn>(GetOwner()))
	{
		InstigatorController = OwnerPawn->GetController();
	}

	for (const FShotInfo& ShotInfo : ShotsInfo)
	{
		WeaponBarell->ProcessShotDamage(ShotInfo, InstigatorController);
	}
}

void ABaseWeapon::Shot()
{
	FVector ShotStart = FVector::ZeroVector;
	FVector ShotDirection = GetActorForwardVector();
	AController* InstigatorController = nullptr;

	GetShotOrigin(ShotStart, ShotDirection, InstigatorController);

	if (!WeaponBarell)
	{
		return;
	}

	// Вся логика (трасса, урон, эффекты) живёт в компоненте ствола
	WeaponBarell->Shot(ShotStart, ShotDirection, InstigatorController);
}

void ABaseWeapon::AltShot()
{
	UE_LOG(LogMyProject, Warning, TEXT("[%s] AltShot: у этого оружия нет альтернативного выстрела"), *GetName());
}

void ABaseWeapon::ToggleShotOrigin()
{
	// Рекомендация из задания: два типа выстрела — из камеры игрока и из дула оружия
	ShotOriginType = (ShotOriginType == EShotOrigin::Camera) ? EShotOrigin::Muzzle : EShotOrigin::Camera;

	const FString Message = FString::Printf(TEXT("[%s] Shot origin: %s"), *GetName(),
		ShotOriginType == EShotOrigin::Camera ? TEXT("Camera") : TEXT("Muzzle"));

	UE_LOG(LogMyProject, Log, TEXT("%s"), *Message);

	if (GEngine)
	{
		// GetUniqueID() возвращает uint32, а перегрузки принимают int32/uint64 — приводим явно
		GEngine->AddOnScreenDebugMessage(static_cast<int32>(GetUniqueID()), 2.f, FColor::Cyan, Message);
	}
}
