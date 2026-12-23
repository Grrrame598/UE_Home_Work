// Fill out your copyright notice in the Description page of Project Settings.

#include "Characters/MyPlayerCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CharacterComponents/CharacterAttributesComponent.h"
#include "Components/CharacterComponents/CharacterInventoryComponent.h"
#include "Inventory/Items/InventoryItem.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "MyProject.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UObjectGlobals.h"
#include "Components/CharacterComponents/CharacterEquipmentComponent.h"
#include "Components/CharacterComponents/CharacterAttributesComponent.h"
#include "Components/Movement/LedgeDetectorComponent.h"
#include "Components/Movement/MyProjectMovementComponent.h"
#include "Curves/CurveVector.h"
#include "Animation/AnimMontage.h"
#include "Actors/Interactive/InteractiveActor.h"
#include "Actors/Equipment/RangeWeaponItem.h"
#include "GameModes/MyPlayerController.h"
#include "UI/MyHUD.h"
#include "Engine/OverlapResult.h"
#include "Actors/Interactive/Pickables/PickableItem.h"
#include "Net/UnrealNetwork.h"

// ---------------------------------------------------------------------------
// B1: тела оружейных хендлеров. Раньше лежали в MyPlayerCharacterWeapon.cpp,
// файл удалён при переносе ввода в AMyPlayerController — методы потерялись.
// ---------------------------------------------------------------------------

void AMyPlayerCharacter::PlayCharacterFireMontage(UAnimMontage* Montage)
{
	if (Montage && GetMesh())
	{
		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
		{
			AnimInstance->Montage_Play(Montage);
		}
	}
}

void AMyPlayerCharacter::Multicast_PlayFireMontage_Implementation(UAnimMontage* Montage)
{
	// Доезжает на сервер и все клиенты; сама не ищет оружие — берёт монтаж из аргумента
	PlayCharacterFireMontage(Montage);
}

void AMyPlayerCharacter::Multicast_PlayReloadMontage_Implementation(UAnimMontage* Montage)
{
	// ДЗ №9 (G): перезарядка видна всем — тот же канал, что и монтаж выстрела
	PlayCharacterFireMontage(Montage);
}

void AMyPlayerCharacter::Multicast_PlayMantleMontage_Implementation(UAnimMontage* Montage, float StartTime)
{
	// ДЗ №9 (D): монтаж мантла раньше игрался только у инициатора — теперь у всех
	if (!Montage)
	{
		return;
	}

	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		if (UAnimInstance* AnimInstance = MeshComp->GetAnimInstance())
		{
			AnimInstance->Montage_Play(Montage, 1.0f, EMontagePlayReturnType::Duration, StartTime);
		}
	}
}

void AMyPlayerCharacter::PlayWeaponFireMontageForEveryone()
{
	if (CharacterEquipmentComponent)
	{
		ARangeWeaponItem* Weapon = Cast<ARangeWeaponItem>(CharacterEquipmentComponent->GetCurrentWeapon());

		if (Weapon)
		{
			PlayCharacterFireMontage(Weapon->GetCharacterFireMontage());
		}
	}
	else
	{
	}
}

void AMyPlayerCharacter::OnEquipmentSlotChanged()
{
	if (!CharacterEquipmentComponent)
	{
		return;
	}

	SetStrafeMode(CharacterEquipmentComponent->IsEquipped());

	if (AMyPlayerController* PC = Cast<AMyPlayerController>(GetController()))
	{
		if (AMyHUD* MyHud = Cast<AMyHUD>(PC->GetHUD()))
		{
			MyHud->RefreshWeapon();
		}
	}
}

void AMyPlayerCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// РЕПЛИКАЦИЯ: SetAutonomousProxy(true) сервер учитывает только если у владельца уже есть
	// Controller (иначе RemoteRole останется SimulatedProxy). Здесь Controller точно есть.
	if (CharacterEquipmentComponent)
	{
		CharacterEquipmentComponent->RefreshOwnershipForAutonomousProxy();
	}
}

void AMyPlayerCharacter::Fire()
{
	if (CharacterEquipmentComponent)
	{
		CharacterEquipmentComponent->Fire();
	}
}

void AMyPlayerCharacter::AltFire()
{
	if (CharacterEquipmentComponent)
	{
		CharacterEquipmentComponent->AltFire();
	}
}

void AMyPlayerCharacter::ToggleWeapon()
{
	if (CharacterEquipmentComponent)
	{
		// Q = «следующее оружие»: 1 слот -> надеть/снять, 2+ -> пистолет <-> винтовка
		CharacterEquipmentComponent->SwitchToNextWeapon();

		// Поза/локомоция зависят от того, в руках ли оружие
		SetStrafeMode(CharacterEquipmentComponent->IsEquipped());

		// A6: оружие в слоте уже сменилось — HUD перечитывает его патроны
		if (AMyPlayerController* PC = Cast<AMyPlayerController>(GetController()))
		{
			if (AMyHUD* MyHud = Cast<AMyHUD>(PC->GetHUD()))
			{
				MyHud->RefreshWeapon();
			}
		}
	}
}

void AMyPlayerCharacter::ToggleShotOrigin()
{
	if (CharacterEquipmentComponent)
	{
		CharacterEquipmentComponent->ToggleShotOrigin();
	}
}

void AMyPlayerCharacter::ReloadWeapon()
{
	if (ABaseWeapon* Weapon = CharacterEquipmentComponent ? CharacterEquipmentComponent->GetCurrentWeapon() : nullptr)
	{
		// Патроны живут в огнестрельном оружии (ARangeWeaponItem), база о них не знает
		if (ARangeWeaponItem* RangeWeapon = Cast<ARangeWeaponItem>(Weapon))
		{
			RangeWeapon->StartReload();
		}
	}
}



AMyPlayerCharacter::AMyPlayerCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UMyProjectMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	// ДЗ №9: репликация персонажа (без неё клиент не получает autonomous-канал и ввод игнорируется)
	bReplicates = true;
	SetReplicateMovement(true);

	// ДЗ №9: свой movement-компонент (машина состояний мантла)
	MyMovementComponent = Cast<UMyProjectMovementComponent>(GetCharacterMovement());

	// ДЗ №9: детектор уступа для подтягивания
	LedgeDetectorComponent = CreateDefaultSubobject<ULedgeDetectorComponent>(TEXT("LedgeDetector"));

	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	GetCharacterMovement()->JumpZVelocity = 700.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;

	// Присед: работает без «нажатой» клавиши и без NavAgent-проверок в редакторе
	GetCharacterMovement()->NavAgentProps.bCanCrouch = true;
	GetCharacterMovement()->SetCrouchedHalfHeight(50.f);

	// Параметры плавания
	GetCharacterMovement()->MaxSwimSpeed = 300.f;
	GetCharacterMovement()->Buoyancy = 1.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Компонент экипировки: выдает персонажу оружие (класс задаётся в BP персонажа)
	CharacterEquipmentComponent = CreateDefaultSubobject<UCharacterEquipmentComponent>(TEXT("CharacterEquipment"));

	// Атрибуты персонажа (A3): HP и стамина
	CharacterAttributesComponent = CreateDefaultSubobject<UCharacterAttributesComponent>(TEXT("CharacterAttributes"));

	// ДЗ №10: инвентарь (Capacity 16, виджет WBP_InventoryView задаётся в BP персонажа)
	InventoryComponent = CreateDefaultSubobject<UCharacterInventoryComponent>(TEXT("InventoryComponent"));

	// Существующие меш и AnimBP проекта (Manny)
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> SKManny(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny.SKM_Manny"));
	if (SKManny.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(SKManny.Object);
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -90.f));
		GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	}

	static ConstructorHelpers::FClassFinder<UAnimInstance> ABPManny(TEXT("/Game/Characters/Mannequins/Animations/ABP_Manny.ABP_Manny_C"));
	if (ABPManny.Succeeded())
	{
		GetMesh()->SetAnimInstanceClass(ABPManny.Class);
	}

	// Стандартные Input Actions шаблона живут в AMyPlayerController (B1)
}

void AMyPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	// HW10: все пикапы в мире — координаты и расстояние до игрока (убран ZOND)

	// Шаблонный меш манекена — самая частая причина «персонаж-невидимка» и кривой анимации
	if (!GetMesh() || !GetMesh()->GetSkeletalMeshAsset())
	{
		UE_LOG(LogMyProject, Error, TEXT("[Character] %s: не выставлен меш персонажа (GetMesh) — анимация и сокеты оружия работать не будут"), *GetName());
	}

	// Оружие может быть надето сразу (bEquipOnStart) — тогда стрейф должен быть включён с первого кадра
	if (CharacterEquipmentComponent && CharacterEquipmentComponent->IsEquipped())
	{
		SetStrafeMode(true);
	}
}

void AMyPlayerCharacter::SetStrafeMode(bool bEnabled)
{
	if (bIsStrafing == bEnabled)
	{
		return;
	}

	bIsStrafing = bEnabled;
	ApplyStrafeModeLocally();
}

void AMyPlayerCharacter::ApplyStrafeModeLocally()
{
	const bool bEnabled = bIsStrafing;

	// Разворот корпуса по камере + отключение доворота по движению = стрейф-локомоция:
	// WASD уходит в ноги, Direction (CalculateDirection) в бленд-спейсе перестаёт быть нулём.
	bUseControllerRotationYaw = bEnabled;
	GetCharacterMovement()->bOrientRotationToMovement = !bEnabled;

	// При входе в стрейф мгновенно доворачиваем корпус по камере,
	// иначе персонажа «закрутит» через Blend Poses / старый yaw.
	if (bEnabled && Controller)
	{
		const FRotator DesiredRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
		SetActorRotation(DesiredRotation);
	}
}


void AMyPlayerCharacter::Interact()
{
	UE_LOG(LogMyProject, Log, TEXT("[Interact] %s: нажата E"), *GetName());
	if (!Controller)
	{
		UE_LOG(LogMyProject, Warning, TEXT("[Interact] нет Controller"));
		return;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(Interact), false, this);
	const FCollisionShape TraceShape = FCollisionShape::MakeSphere(InteractTraceRadius);

	// 1) Свип: сфера стартует у камеры и летит вперёд — целиться в точку на двери не нужно,
	//    достаточно смотреть примерно в её сторону.
	FHitResult Hit;
	const FVector TraceEnd = ViewLocation + ViewRotation.Vector() * InteractTraceDistance;

	if (GetWorld()->SweepSingleByChannel(Hit, ViewLocation, TraceEnd, FQuat::Identity, ECC_Visibility, TraceShape, Params))
	{
		UE_LOG(LogMyProject, Log, TEXT("[Interact] свип попал в %s"), *GetNameSafe(Hit.GetActor()));

		if (AActor* HitActor = Hit.GetActor())
		{
			// ДЗ №10 (фикс детерминированности подбора): пикапы свипом НЕ берём —
			// иначе подбирался предмет в 4 м по взгляду (стоя спиной). Пикапы — только оверлап-сферой рядом.
			if (HitActor->IsA(APickableItem::StaticClass()))
			{
			}
			else if (HitActor->Implements<UInteractiveActor>())
			{
				// BlueprintNativeEvent нельзя звать напрямую (ассерт движка) — только через Execute_
				IInteractiveActor::Execute_Interact(HitActor, this);
				return;
			}
			else
			{
				UE_LOG(LogMyProject, Warning, TEXT("[Interact] %s не реализует IInteractiveActor"), *HitActor->GetName());
			}
		}
	}

	// 2) Запасной вариант: оверлап сферой вокруг персонажа. Если смотрим в стену рядом с дверью
	//    или камера смотрит мимо — ближайший интерактивный актор в радиусе всё равно откроется.
	TArray<FOverlapResult> Overlaps;
	// HW10: центр сферы — на уровне ног персонажа (пикапы лежат на полу, Z≈40-50:
	// при центре +80 по вертикали до них было 127 см и сфера R=150 по диагонали не доставала)
	const FVector SphereCenter = GetActorLocation() + FVector(0.f, 0.f, -50.f);

	const bool bAnyOverlap = GetWorld()->OverlapMultiByChannel(Overlaps, SphereCenter, FQuat::Identity, ECC_Visibility, TraceShape, Params);

	if (bAnyOverlap)
	{
		AActor* BestActor = nullptr;
		float BestDistSq = TNumericLimits<float>::Max();

		for (const FOverlapResult& Overlap : Overlaps)
		{
			AActor* Candidate = Overlap.GetActor();

			if (!Candidate || !Candidate->Implements<UInteractiveActor>())
			{
				continue;
			}

			const float DistSq = FVector::DistSquared(Candidate->GetActorLocation(), GetActorLocation());


			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				BestActor = Candidate;
			}
		}

		if (BestActor)
		{
			UE_LOG(LogMyProject, Log, TEXT("[Interact] сфера у персонажа нашла %s"), *BestActor->GetName());
			IInteractiveActor::Execute_Interact(BestActor, this);
			return;
		}
	}

	UE_LOG(LogMyProject, Log, TEXT("[Interact] %s: интерактивный объект не найден"), *GetName());
}

// ДЗ №10: подобрать предмет в инвентарь (вызывается Pickable-акторами по E).
// Возвращает true, если предмет реально лёг в слот (тогда актор себя Destroy-ит).
bool AMyPlayerCharacter::PickUpItem(UInventoryItem* Item)
{
	if (Item == nullptr || InventoryComponent == nullptr)
	{
		return false;
	}

	// Количество берём у предмета (из пикапа: InitFromPickable), а не жёсткое 1 —
	// иначе слот с Count=1 vs Consume, который ест весь слот (фитбэк по HW10)
	const bool bAdded = InventoryComponent->AddItem(Item, FMath::Max(1, Item->GetCount()));
	if (bAdded)
	{
		UE_LOG(LogMyProject, Log, TEXT("[Inventory] %s подобрал %s"), *GetName(), *Item->GetDataTableID().ToString());
	}
	return bAdded;
}

// ДЗ №10: открыть/закрыть инвентарь (клавиша I). InputMode переключает контроллер.
void AMyPlayerCharacter::UseInventory()
{
	if (InventoryComponent == nullptr)
	{
		return;
	}

	APlayerController* PC = Cast<APlayerController>(Controller);
	if (PC == nullptr)
	{
		return;
	}

	InventoryComponent->ToggleViewInventory(PC);
}

void AMyPlayerCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();

	// Обычное перемещение только на земле/в падении; в воде управляют Swim-функции
	if (Controller != nullptr && (GetCharacterMovement()->IsMovingOnGround() || GetCharacterMovement()->IsFalling()))
	{
		const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);

		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void AMyPlayerCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void AMyPlayerCharacter::SwimForward(const FInputActionValue& Value)
{
	const float AxisValue = Value.Get<float>();

	if (GetCharacterMovement()->IsSwimming() && !FMath::IsNearlyZero(AxisValue, 1e-6f))
	{
		const FRotator ControlRotation = GetControlRotation();
		const FRotator PitchYawRotation(ControlRotation.Pitch, ControlRotation.Yaw, 0.0f);
		const FVector ForwardDirection = PitchYawRotation.RotateVector(FVector::ForwardVector);

		AddMovementInput(ForwardDirection, AxisValue);
	}
}

void AMyPlayerCharacter::SwimRight(const FInputActionValue& Value)
{
	const float AxisValue = Value.Get<float>();

	if (GetCharacterMovement()->IsSwimming() && !FMath::IsNearlyZero(AxisValue, 1e-6f))
	{
		const FRotator YawRotation(0.0f, GetControlRotation().Yaw, 0.0f);
		const FVector RightDirection = YawRotation.RotateVector(FVector::RightVector);

		AddMovementInput(RightDirection, AxisValue);
	}
}

void AMyPlayerCharacter::SwimUp(const FInputActionValue& Value)
{
	const float AxisValue = Value.Get<float>();

	if (GetCharacterMovement()->IsSwimming() && !FMath::IsNearlyZero(AxisValue, 1e-6f))
	{
		AddMovementInput(FVector::UpVector, AxisValue);
	}
}

void AMyPlayerCharacter::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);

	const EMovementMode CurrentMode = GetCharacterMovement()->MovementMode;

	if (CurrentMode == MOVE_Swimming && PrevMovementMode != MOVE_Swimming)
	{
		UE_LOG(LogMyProject, Log, TEXT("[Water] %s -> Swimming"), *GetName());
	}
	else if (PrevMovementMode == MOVE_Swimming && CurrentMode != MOVE_Swimming)
	{
		UE_LOG(LogMyProject, Log, TEXT("[Water] %s -> Walking (выход из воды)"), *GetName());
	}
}

bool AMyPlayerCharacter::CanJumpInternal_Implementation() const
{
	// В воде прыжок как на суше запрещаем
	if (GetCharacterMovement()->IsSwimming())
	{
		return false;
	}
	// A3: при нуле стамины прыжок запрещён
	if (bIsOutOfStamina)
	{
		return false;
	}

	return Super::CanJumpInternal_Implementation();
}

void AMyPlayerCharacter::OnRep_IsMantling()
{
	// Сюда приходят только клиенты (на сервере OnRep не вызывается)
	UE_LOG(LogMyProject, Log, TEXT("[Mantle] %s: OnRep bIsMantling=%d, Role=%s"),
		*GetName(), bIsMantling ? 1 : 0, *UEnum::GetValueAsString(GetLocalRole()));
}

void AMyPlayerCharacter::SetMantlingFinished()
{
	bIsMantling = false;
	UE_LOG(LogMyProject, Log, TEXT("[Mantle] %s: завершён, Role=%s"),
		*GetName(), *UEnum::GetValueAsString(GetLocalRole()));
}

void AMyPlayerCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMyPlayerCharacter, bIsMantling);
	DOREPLIFETIME(AMyPlayerCharacter, bIsSprinting);
	DOREPLIFETIME(AMyPlayerCharacter, bIsOutOfStamina);
	DOREPLIFETIME(AMyPlayerCharacter, bIsStrafing);
}

void AMyPlayerCharacter::OnRep_IsStrafing()
{
	// Клиентская копия/чужой персонаж: применять позу и ориентацию по факту репликации
	ApplyStrafeModeLocally();
}

void AMyPlayerCharacter::Mantle(bool bForce)
{
	if (!(CanMantle() || bForce))
	{
		return;
	}

	if (!LedgeDetectorComponent || !MyMovementComponent || MyMovementComponent->IsMantling())
	{
		return;
	}

	FLedgeDescription LedgeDescription;
	if (!LedgeDetectorComponent->DetectLedge(LedgeDescription))
	{
		return;
	}

	FMantlingMovementParameters MantlingParameters;
	MantlingParameters.InitialLocation = GetActorLocation();
	MantlingParameters.InitialRotation = GetActorRotation();
	MantlingParameters.TargetLocation = LedgeDescription.Location;
	MantlingParameters.TargetRotation = LedgeDescription.Rotation;

	const float MantlingHeight = (MantlingParameters.TargetLocation - MantlingParameters.InitialLocation).Z;
	const FMantlingSettings& MantlingSettings = GetMantlingSettings(MantlingHeight);

	UCurveVector* MantlingCurve = MantlingSettings.MantlingCurve;
	if (!IsValid(MantlingCurve))
	{
		UE_LOG(LogMyProject, Warning, TEXT("[Mantle] %s: не задана MantlingCurve в настройках мантла"), *GetName());
		return;
	}

	float MinRange = 0.0f;
	float MaxRange = 0.0f;
	MantlingCurve->GetTimeRange(MinRange, MaxRange);

	MantlingParameters.Duration = MaxRange - MinRange;
	MantlingParameters.MantlingCurve = MantlingCurve;

	const FVector2D SourceRange(MantlingSettings.MinHeight, MantlingSettings.MaxHeight);
	const FVector2D TargetRange(MantlingSettings.MinHeightStartTime, MantlingSettings.MaxHeightStartTime);
	MantlingParameters.StartTime = FMath::GetMappedRangeValueClamped(SourceRange, TargetRange, MantlingHeight);

	MantlingParameters.InitialAnimationLocation = MantlingParameters.TargetLocation
		- MantlingSettings.AnimationCorrectionZ * FVector::UpVector
		+ MantlingSettings.AnimationCorrectionXY * LedgeDescription.LedgeNormal;

	MyMovementComponent->StartMantle(MantlingParameters);

	// ДЗ №9: флаг реплицируется на клиентов; на сервере OnRep не вызывается — логику держим явно
	bIsMantling = true;

	// ДЗ №9 (D): монтаж мантла — только через Multicast с авторитета, иначе виден только инициатору
	Multicast_PlayMantleMontage(MantlingSettings.MantlingMontage, MantlingParameters.StartTime);

	UE_LOG(LogMyProject, Log, TEXT("[Mantle] %s: старт подтягивания, высота %.1f"), *GetName(), MantlingHeight);
}

bool AMyPlayerCharacter::CanMantle() const
{
	return !bIsCrouched && GetCharacterMovement()->IsMovingOnGround();
}

const FMantlingSettings& AMyPlayerCharacter::GetMantlingSettings(float LedgeHeight) const
{
	return LedgeHeight > LowMantleMaxHeight ? HighMantleSettings : LowMantleSettings;
}

bool AMyPlayerCharacter::CanSprint() const
{
	// В воде и в приседе не бежим; стамина проверяется через компонент атрибутов (A3)
	if (GetCharacterMovement()->IsSwimming() || bIsCrouched || IsSprintSuppressed())
	{
		return false;
	}
	if (CharacterAttributesComponent && !CharacterAttributesComponent->HasStamina())
	{
		return false;
	}
	return GetCharacterMovement()->IsMovingOnGround() || GetCharacterMovement()->IsFalling();
}

void AMyPlayerCharacter::StartSprint()
{
	if (!CanSprint())
	{
		return;
	}

	bIsSprinting = true;
	// ДЗ №9: скорость ставит сам компонент через GetMaxSpeed и флаг уходит на сервер в FSavedMove
	if (MyMovementComponent)
	{
		MyMovementComponent->SetSprinting(true);
	}
	if (CharacterAttributesComponent)
	{
		CharacterAttributesComponent->SetSprinting(true);
	}
	UE_LOG(LogMyProject, Log, TEXT("[Movement] %s -> Sprint (%.0f)"), *GetName(), SprintSpeed);
}

void AMyPlayerCharacter::AddSprintSuppression()
{
	++SprintSuppressCount;
}

void AMyPlayerCharacter::RemoveSprintSuppression()
{
	SprintSuppressCount = FMath::Max(0, SprintSuppressCount - 1);
}

void AMyPlayerCharacter::ApplySpeedMultiplier(float Multiplier)
{
	const float NewSpeed = BaseWalkSpeed * FMath::Clamp(Multiplier, 0.1f, 1.f);
	// ДЗ №9: MaxWalkSpeed — реплицируемое свойство компонента, пишем только на сервере
	if (HasAuthority())
	{
		GetCharacterMovement()->MaxWalkSpeed = bIsSprinting ? SprintSpeed : NewSpeed;
	}
	UE_LOG(LogMyProject, Log, TEXT("[Movement] %s скорость ходьбы %.0f (множитель %.2f)"),
	       *GetName(), NewSpeed, Multiplier);
}

void AMyPlayerCharacter::StopSprint()
{
	if (!bIsSprinting)
	{
		return;
	}

	bIsSprinting = false;
	// ДЗ №9: спринт гаснет через компонент (он же чистит флаг на сервере)
	if (MyMovementComponent)
	{
		MyMovementComponent->SetSprinting(false);
	}
	// ДЗ №9: MaxWalkSpeed здесь НЕ трогаем — иначе затирается значение из BP (клиент теряет скорость);
	// скорость спринта/усталости считает GetMaxSpeed() в movement-компоненте
	if (CharacterAttributesComponent)
	{
		CharacterAttributesComponent->SetSprinting(false);
	}
	UE_LOG(LogMyProject, Log, TEXT("[Movement] %s -> Walk (%.0f)"), *GetName(), BaseWalkSpeed);
}

void AMyPlayerCharacter::SetOutOfStamina(bool bInOutOfStamina)
{
	if (bIsOutOfStamina == bInOutOfStamina)
	{
		return;
	}
	bIsOutOfStamina = bInOutOfStamina;

	if (MyMovementComponent)
	{
		MyMovementComponent->SetIsOutOfStamina(bInOutOfStamina);
	}
	UE_LOG(LogMyProject, Log, TEXT("[Movement] %s -> OutOfStamina %s"), *GetName(), bInOutOfStamina ? TEXT("ON") : TEXT("OFF"));
}

void AMyPlayerCharacter::OnSprintStarted()
{
	StartSprint();
}

void AMyPlayerCharacter::OnSprintCompleted()
{
	StopSprint();
}

void AMyPlayerCharacter::ChangeCrouchState()
{
	// В воде присед не работает: LeftCtrl там занят погружением (SwimUp -1)
	if (GetCharacterMovement()->IsSwimming())
	{
		return;
	}

	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
}

void AMyPlayerCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);

	// Камера едет вместе с капсулой: присели — опускаем spring arm на половину разницы высот
	if (CameraBoom)
	{
		CameraBoom->TargetOffset.Z += ScaledHalfHeightAdjust;
	}
	StopSprint();
	UE_LOG(LogMyProject, Log, TEXT("[Movement] %s -> Crouch"), *GetName());
}

void AMyPlayerCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);

	if (CameraBoom)
	{
		CameraBoom->TargetOffset.Z -= ScaledHalfHeightAdjust;
	}
	UE_LOG(LogMyProject, Log, TEXT("[Movement] %s -> Stand"), *GetName());
}

