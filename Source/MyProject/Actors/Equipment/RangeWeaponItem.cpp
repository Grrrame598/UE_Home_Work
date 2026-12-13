// Огнестрельное оружие (пистолет) — наследник ABaseWeapon.

#include "RangeWeaponItem.h"
#include "Types/MyProjectShotInfo.h"

#include "MyProject.h"
#include "Actors/Projectiles/MyProjectile.h"
#include "Animation/AnimInstance.h"
#include "Characters/MyPlayerCharacter.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/Weapon/WeaponBarellComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"

// --- A5: патроны -----------------------------------------------------------

bool ARangeWeaponItem::IsControlledByLocalPlayer() const
{
	// Listen-сервер играет сам за себя — его выстрел тоже локальный
	if (GetNetMode() != NM_Client)
	{
		return true;
	}

	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	return OwnerPawn && OwnerPawn->IsLocallyControlled();
}

void ARangeWeaponItem::BeginPlay()
{
	Super::BeginPlay();

	// ДЗ №9: без контроллера/авторитета сетевые вызовы молчат — ловим сразу
	UE_LOG(LogMyProject, Log, TEXT("[%s] BeginPlay: bReplicates=%d, AutonomousProxy=%d, Role=%s"),
		*GetName(), bReplicates ? 1 : 0, IsNetMode(NM_Client) ? 1 : 0, *UEnum::GetValueAsString(GetLocalRole()));

	// Раскладываем стартовые значения по правилам (обойма не больше магазина)
	AmmoInMag = FMath::Clamp(AmmoInMag, 0, MagSize);

	if (!bInfiniteReserve && MaxReserveAmmo > 0)
	{
		ReserveAmmo = FMath::Clamp(ReserveAmmo, 0, MaxReserveAmmo);
	}

	OnAmmoChanged.Broadcast(GetAmmoInMag(), GetReserveAmmo());
}

void ARangeWeaponItem::SetAmmoInMag(int32 NewAmmo)
{
	AmmoInMag = FMath::Clamp(NewAmmo, 0, MagSize);
	OnAmmoChanged.Broadcast(GetAmmoInMag(), GetReserveAmmo());
}

void ARangeWeaponItem::SetReserveAmmo(int32 NewReserve)
{
	ReserveAmmo = MaxReserveAmmo > 0 ? FMath::Clamp(NewReserve, 0, MaxReserveAmmo) : FMath::Max(NewReserve, 0);
	OnAmmoChanged.Broadcast(GetAmmoInMag(), GetReserveAmmo());
}

void ARangeWeaponItem::StartReload()
{
	// Уже перезаряжаемся или обойма полна — ничего не делаем
	if (bIsReloading || AmmoInMag >= MagSize)
	{
		return;
	}

	// Перезаряжаться нечем (реальный запас кончился)
	if (!bInfiniteReserve && ReserveAmmo <= 0)
	{
		UE_LOG(LogMyProject, Warning, TEXT("[%s] перезарядка: запас пуст"), *GetName());
		return;
	}

	// ДЗ №9 (G): клиент не считает патроны сам — просит сервер (Reliable),
	// локальный монтаж играет сразу как предсказание
	if (!HasAuthority())
	{
		bIsReloading = true;
		ServerReload();
		return;
	}

	bIsReloading = true;
	UE_LOG(LogMyProject, Log, TEXT("[%s] начало перезарядки (%.2f с)"), *GetName(), ReloadDuration);

	// Монтаж перезарядки всем (Reliable Multicast на персонаже)
	Multicast_Reload();

	// Мгновенный вариант (ReloadDuration = 0) — без таймера
	if (ReloadDuration <= 0.f)
	{
		FinishReload();
		return;
	}

	GetWorldTimerManager().SetTimer(
		ReloadTimerHandle, this, &ARangeWeaponItem::FinishReload, ReloadDuration, false);
}

void ARangeWeaponItem::ServerReload_Implementation()
{
	// Пришло от клиента-стрелка: стартуем перезарядку на сервере (здесь же уйдёт Multicast)
	StartReload();
}

void ARangeWeaponItem::Multicast_Reload_Implementation()
{
	// ДЗ №9 (G): монтаж перезарядки у всех, включая самого стрелка
	if (AMyPlayerCharacter* OwnerCharacter = Cast<AMyPlayerCharacter>(GetOwner()))
	{
		OwnerCharacter->Multicast_PlayReloadMontage(CharacterReloadMontage);
	}
}

void ARangeWeaponItem::FinishReload()
{
	// Перезарядку завершает только сервер — он же и рассылает всё остальным
	if (!HasAuthority())
	{
		return;
	}

	// Reload() сам не работает во время перезарядки — снимаем флаг ДО вызова
	bIsReloading = false;
	Reload();
}

bool ARangeWeaponItem::Reload()
{
	if (bIsReloading)
	{
		return false;
	}

	const int32 Missing = MagSize - AmmoInMag;

	if (Missing <= 0)
	{
		return false;
	}

	int32 AmountToLoad = Missing;

	if (!bInfiniteReserve)
	{
		// С реальным запасом берём столько, сколько есть
		AmountToLoad = FMath::Min(Missing, ReserveAmmo);
		SetReserveAmmo(ReserveAmmo - AmountToLoad);
	}

	if (AmountToLoad <= 0)
	{
		UE_LOG(LogMyProject, Warning, TEXT("[%s] перезарядка: запас пуст"), *GetName());
		return false;
	}

	SetAmmoInMag(AmmoInMag + AmountToLoad);
	UE_LOG(LogMyProject, Log, TEXT("[%s] перезарядка: %d / %d (запас %d)"),
		*GetName(), GetAmmoInMag(), MagSize, GetReserveAmmo());

	return true;
}


ARangeWeaponItem::ARangeWeaponItem()
{
	// Тип предмета: по нему AnimBP персонажа включает позу «с пистолетом»
	ItemType = EEquipableItemType::Pistol;

	// Подствольник: точка под стволом, откуда вылетает снаряд (положение задаётся в BP)
	UnderbarrelBarell = CreateDefaultSubobject<UWeaponBarellComponent>(TEXT("UnderbarrelBarell"));
	UnderbarrelBarell->SetupAttachment(WeaponMesh);
}

void ARangeWeaponItem::Shot()
{
	// 0. Только клиентская сторона собирает выстрел: на сервере он уже пришёл через RPC
	if (HasAuthority() && !IsControlledByLocalPlayer())
	{
		return;
	}

	// 0.1. Патроны: без них только сухой клик
	if (!HasAmmo())
	{
		// Во время перезарядки не спамим лог на каждый клик
		if (bIsReloading)
		{
			UE_LOG(LogMyProject, Verbose, TEXT("[%s] сухой клик (идёт перезарядка)"), *GetName());
		}
		else
		{
			UE_LOG(LogMyProject, Log, TEXT("[%s] сухой клик: обойма пуста"), *GetName());
		}

		if (bAutoReload && !bIsReloading)
		{
			StartReload();
		}

		return;
	}

	// 1. Монтаж стрелка — сразу (предсказание). Остальным его сыграет реплика
	// LastShotsInfo через ABaseWeapon::OnRep_LastShotsInfo (COND_SkipOwner до стрелка не доходит).
	// Только не на авторитете: сервер получит тот же монтаж из OnRep в ServerShot_Implementation.
	PlayWeaponFireMontage();

	if (AMyPlayerCharacter* OwnerCharacter = Cast<AMyPlayerCharacter>(GetOwner()))
	{
		if (!OwnerCharacter->HasAuthority())
		{
			OwnerCharacter->PlayCharacterFireMontage(CharacterFireMontage);
		}
	}

	// 2. Собираем выстрел и отправляем на сервер (в трассе — камера или дуло, см. ShotOriginType)
	FVector ShotStart = FVector::ZeroVector;
	FVector ShotDirection = GetActorForwardVector();
	AController* InstigatorController = nullptr;
	GetShotOrigin(ShotStart, ShotDirection, InstigatorController);

	if (!WeaponBarell)
	{
		return;
	}

	FShotInfo ShotInfo = WeaponBarell->MakeShotInfo(ShotStart, ShotDirection);

	// Свои эффекты (вспышка/трасса) играем локально — сервер не пришлёт их обратно (COND_SkipOwner)
	WeaponBarell->PlayShotFX(ShotInfo);

	// Предсказание патронов: чтобы HUD не отставал на один выстрел (сервер исправит через OnRep)
	SetAmmoInMag(AmmoInMag - 1);

	TArray<FShotInfo> ShotsInfo;
	ShotsInfo.Add(ShotInfo);

	ServerShot(ShotsInfo);
}

void ARangeWeaponItem::ServerShot_Implementation(const TArray<FShotInfo>& ShotsInfo)
{
	// Урон/трасса — на сервере (база), а патроны списываем тоже только здесь
	Super::ServerShot_Implementation(ShotsInfo);

	if (!HasAuthority() || bIsReloading)
	{
		return;
	}

	// Монтаж остальным — НЕ отсюда: его играет ABaseWeapon::OnRep_LastShotsInfo по реплике
	// LastShotsInfo (схема лекции: анимация по колбэку). Свой монтаж стрелок уже сыграл в Shot().

	SetAmmoInMag(AmmoInMag - ShotsInfo.Num());

	if (AmmoInMag <= 0 && bAutoReload)
	{
		StartReload();
	}
}

void ARangeWeaponItem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(ARangeWeaponItem, AmmoInMag, COND_None);
}

void ARangeWeaponItem::OnRep_AmmoInMag()
{
	OnAmmoChanged.Broadcast(GetAmmoInMag(), GetReserveAmmo());
}

void ARangeWeaponItem::AltShot()
{
	// ДЗ №9: снаряд спавнит только сервер. Клиент собирает направление и шлёт RPC,
	// иначе на каждой машине летит свой снаряд и урон/взрыв расходятся.
	FVector ShotStart = FVector::ZeroVector;
	FVector ShotDirection = GetActorForwardVector();
	AController* InstigatorController = nullptr;
	GetShotOrigin(ShotStart, ShotDirection, InstigatorController);

	if (!HasAuthority())
	{
		ServerAltShot(ShotDirection);
		return;
	}

	AltShotInternal(ShotDirection);
}

void ARangeWeaponItem::ServerAltShot_Implementation(FVector_NetQuantize ShotDirection)
{
	AltShotInternal(ShotDirection);
}

void ARangeWeaponItem::AltShotInternal(const FVector& ShotDirection)
{
	UWorld* World = GetWorld();
	if (!World || !GrenadeProjectileClass || !HasAuthority())
	{
		UE_LOG(LogMyProject, Warning, TEXT("[%s] AltShot: не задан GrenadeProjectileClass или не авторитет"), *GetName());
		return;
	}

	// А спавним снаряд из подствольника, а не из камеры
	const FVector SpawnLocation = UnderbarrelBarell ? UnderbarrelBarell->GetComponentLocation() : GetActorLocation();

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = GetOwner();
	SpawnParameters.Instigator = Cast<APawn>(GetOwner());
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AMyProjectile* Projectile = World->SpawnActor<AMyProjectile>(
		GrenadeProjectileClass, SpawnLocation, ShotDirection.Rotation(), SpawnParameters);

	if (!Projectile)
	{
		return;
	}

	Projectile->LaunchProjectile(ShotDirection);

	// Анимация отдачи персонажа — тот же монтаж, что у обычного выстрела
	if (ACharacter* CharacterOwner = Cast<ACharacter>(GetOwner()))
	{
		if (CharacterFireMontage && CharacterOwner->GetMesh())
		{
			if (UAnimInstance* CharacterAnimInstance = CharacterOwner->GetMesh()->GetAnimInstance())
			{
				CharacterAnimInstance->Montage_Play(CharacterFireMontage);
			}
		}
	}
}

float ARangeWeaponItem::PlayWeaponFireMontage()
{
	if (!WeaponFireMontage)
	{
		return 0.f;
	}

	USkeletalMeshComponent* MeshComponent = GetWeaponMesh();
	if (!MeshComponent)
	{
		return 0.f;
	}

	if (UAnimInstance* AnimInstance = MeshComponent->GetAnimInstance())
	{
		return AnimInstance->Montage_Play(WeaponFireMontage);
	}

	return 0.f;
}
