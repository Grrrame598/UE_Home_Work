// Компонент экипировки персонажа: выдача, надевание/снятие и стрельба.

#include "CharacterEquipmentComponent.h"

#include "MyProject.h"
#include "Actors/Equipment/BaseWeapon.h"
#include "Actors/Equipment/EquipableItem.h"
#include "Characters/MyPlayerCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "Net/UnrealNetwork.h"

UCharacterEquipmentComponent::UCharacterEquipmentComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	// Компонент держит реплицируемое состояние (слот) — без этого RPC и OnRep не работают
	SetIsReplicatedByDefault(true);
}

void UCharacterEquipmentComponent::BeginPlay()
{
	Super::BeginPlay();

	CachedCharacter = Cast<ACharacter>(GetOwner());

	// ЗОНД 13.12 (старт без нажатий): какая копия компонента и с какими ролями стартует
	UE_LOG(LogMyProject, Log, TEXT("[ZOND-START] EquipComp BeginPlay %s: OwnerRole=%s, RemoteRole=%s, LocalRole=%s, HasAuthority=%d"),
		*GetNameSafe(GetOwner()), *UEnum::GetValueAsString(GetOwnerRole()),
		*UEnum::GetValueAsString(GetOwner() ? GetOwner()->GetRemoteRole() : ROLE_None),
		*UEnum::GetValueAsString(GetOwnerRole()), GetOwner() ? (GetOwner()->HasAuthority() ? 1 : 0) : -1);

	// ДЗ №9: на АВТОНОМНОМ клиенте тоже нужен лоадаут: иначе на его машине вообще нет акторов оружия
	// (серверные копии со спавном в авторитетной пешке к нему не приезжают).
	// Предмет тогда живёт в двух экземплярах по мирам, но Owner у обоих — этот же персонаж.
	if (!GetOwner() || GetOwner()->HasAuthority() || GetOwnerRole() == ROLE_AutonomousProxy)
	{
		CreateLoadout();
		// CurrentSlot мог приехать репликой ДО этого момента: OnRep тогда отработал на пустых Items.
		// Сейчас предметы есть — применяем слот ещё раз (иначе стартовое оружие не в руках до смены).
		OnRep_CurrentSlot();
		return;
	}

	UE_LOG(LogMyProject, Log, TEXT("[Equipment] BeginPlay: SimulatedProxy — ждём реплику (%s)"), *GetNameSafe(GetOwner()));
	OnRep_CurrentSlot();
}

void UCharacterEquipmentComponent::CreateLoadout()
{
	UE_LOG(LogMyProject, Log, TEXT("[Equipment] CreateLoadout: ItemClasses=%d, SideArmClass=%s, CachedCharacter=%s, Items=%d, bEquipOnStart=%d"),
		ItemClasses.Num(), *GetNameSafe(SideArmClass),
		CachedCharacter.IsValid() ? TEXT("valid") : TEXT("NULL"),
		Items.Num(), bEquipOnStart ? 1 : 0);

	// Обратная совместимость с ДЗ №5: в BP персонажа задан только SideArmClass
	if (ItemClasses.Num() == 0 && SideArmClass)
	{
		ItemClasses.Add(EEquipableItemType::Pistol, SideArmClass);
	}

	if (!CachedCharacter.IsValid() || Items.Num() > 0)
	{
		UE_LOG(LogMyProject, Warning, TEXT("[Equipment] CreateLoadout early-return: CachedCharacter=%s, Items=%d"),
			CachedCharacter.IsValid() ? TEXT("valid") : TEXT("NULL"), Items.Num());
		return;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = GetOwner();
	SpawnParameters.Instigator = CachedCharacter.Get();
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	for (const TPair<EEquipableItemType, TSubclassOf<AEquipableItem>>& Pair : ItemClasses)
	{
		if (Pair.Key == EEquipableItemType::None || !Pair.Value)
		{
			UE_LOG(LogMyProject, Warning, TEXT("[Equipment] пропуск слота %d (нет класса)"), static_cast<int32>(Pair.Key));
			continue;
		}

		AEquipableItem* Item = GetWorld()->SpawnActor<AEquipableItem>(Pair.Value, SpawnParameters);

		if (!Item)
		{
			UE_LOG(LogMyProject, Warning, TEXT("[Equipment] Не удалось создать предмет %s"), *Pair.Value->GetName());
			continue;
		}

		// ДЗ №9: оружие реплицируется и является автономным прокси у своей пешки.
		// Без этого Server RPC оружия (ServerShot) молча не дойдёт до сервера.
		if (GetOwner() && GetOwner()->HasAuthority())
		{
			Item->SetReplicates(true);
			Item->SetAutonomousProxy(true);
		}

		UE_LOG(LogMyProject, Log, TEXT("[Equipment] %s: after spawn bReplicates=%d, Role=%s"),
			*Item->GetName(), Item->GetIsReplicated() ? 1 : 0, *UEnum::GetValueAsString(Item->GetLocalRole()));

		UE_LOG(LogMyProject, Log, TEXT("[Equipment] заспавнен %s для слота %d"), *Item->GetName(), static_cast<int32>(Pair.Key));

		Item->SetActorEnableCollision(false);
		Items.Add(Pair.Key, Item);

		// Пока не в руках — сразу в кобуру/на спину (или скрыто, если сокета нет)
		UnequipItem(Pair.Key);
	}

	UE_LOG(LogMyProject, Log, TEXT("[Equipment] заспавнено предметов: %d, bEquipOnStart=%d"), Items.Num(), bEquipOnStart ? 1 : 0);

	// Клиент (в т.ч. автономный со своим лоадаутом): у него есть только СВОИ копии предметов
	// (спавн сервера в чужих мирах не виден), поэтому просто берём в руки слот, приехавший репликацией.
	if (!GetOwner() || GetOwnerRole() != ROLE_Authority)
	{
		// CurrentSlot ещё не пришёл (=None) → OnRep сработает вхолостую. Берём слот сами,
		// иначе у клиента оружие вне рук до первой смены Q.
		if (bEquipOnStart && CurrentSlot == EEquipableItemType::None)
		{
			const TArray<EEquipableItemType> ClientSlots = GetSlotOrder();

			if (ClientSlots.Num() > 0)
			{
				CurrentSlot = ClientSlots.Contains(EEquipableItemType::Pistol) ? EEquipableItemType::Pistol : ClientSlots[0];
			}
		}

		OnRep_CurrentSlot();
		return;
	}
	if (!bEquipOnStart)
	{
		return;
	}

	// Стартовый слот: пистолет, если он есть, иначе первый по порядку
	const TArray<EEquipableItemType> Slots = GetSlotOrder();

	if (Slots.Num() > 0)
	{
		CurrentSlot = Slots.Contains(EEquipableItemType::Pistol) ? EEquipableItemType::Pistol : Slots[0];
		EquipItem(CurrentSlot);
		bIsEquipped = true;
	}
}

void UCharacterEquipmentComponent::Equip()
{
	if (CurrentSlot == EEquipableItemType::None)
	{
		// Слот ещё не выбран — берём первый доступный
		const TArray<EEquipableItemType> Slots = GetSlotOrder();

		if (Slots.Num() == 0)
		{
			return;
		}

		ApplySlot(Slots[0]);
		return;
	}

	ApplySlot(CurrentSlot);
}

void UCharacterEquipmentComponent::RefreshOwnershipForAutonomousProxy()
{
	// На сервере и на авто��омном клиенте. Главное — сервер: только он выставляет RemoteRole.
	if (!GetOwner() || GetOwnerRole() == ROLE_SimulatedProxy)
	{
		return;
	}

	// Предметов ещё нет (CreateLoadout не отработал) — цепочку не трогаем, иначе слетит фильтр релевантности
	if (Items.Num() == 0)
	{
		return;
	}

	AActor* OwnerActor = GetOwner();

	for (const TPair<EEquipableItemType, TObjectPtr<AEquipableItem>>& Pair : Items)
	{
		AEquipableItem* Item = Pair.Value;

		if (!IsValid(Item))
		{
			continue;
		}

		// Owner уже тот же — SetOwner выходит раньше проверки на AP, поэтому снимаем и ставим заново:
		// это попадает в список изменённых акторов и роль уйдёт клиенту в этом же тике.
		Item->SetOwner(nullptr);
		Item->SetOwner(OwnerActor);
		Item->SetAutonomousProxy(true);
	}

	UE_LOG(LogMyProject, Log, TEXT("[Equipment] Owner/AP обновлён для %d предметов (%s), Server=%d"),
		Items.Num(), *GetNameSafe(OwnerActor), GetOwner()->HasAuthority() ? 1 : 0);
}

void UCharacterEquipmentComponent::ApplySlot(EEquipableItemType ItemType)
{
	// Несерверный владелец (автономный клиент) не меняет состояние сам — отправляет запрос
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		if (GetOwnerRole() == ROLE_AutonomousProxy)
		{
			ServerEquipItemInSlot(ItemType);
		}

		return;
	}

	CurrentSlot = ItemType;
	EquipItem(ItemType);
	bIsEquipped = true;
}

void UCharacterEquipmentComponent::Unequip()
{
	if (CurrentSlot == EEquipableItemType::None)
	{
		return;
	}

	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		if (GetOwnerRole() == ROLE_AutonomousProxy)
		{
			ServerEquipItemInSlot(EEquipableItemType::None);
		}

		return;
	}

	UnequipItem(CurrentSlot);
	bIsEquipped = false;
	CurrentSlot = EEquipableItemType::None;
}

void UCharacterEquipmentComponent::SwitchToNextWeapon()
{
	const TArray<EEquipableItemType> Slots = GetSlotOrder();

	// ЗОНД 13.12: сколько слотов видит клиент и какой сейчас выбран
	UE_LOG(LogMyProject, Log, TEXT("[ZOND] SwitchToNextWeapon: Slots=%d, CurrentSlot=%d, Items=%d, OwnerRole=%s"),
		Slots.Num(), static_cast<int32>(CurrentSlot), Items.Num(), *UEnum::GetValueAsString(GetOwnerRole()));

	if (Slots.Num() == 0)
	{
		return;
	}

	// Одно оружие — сохраняем поведение ДЗ №5 (Q надевает/снимает)
	if (Slots.Num() == 1)
	{
		ToggleEquip();
		return;
	}

	const int32 CurrentIndex = Slots.IndexOfByKey(CurrentSlot);
	const EEquipableItemType NextSlot = Slots[(CurrentIndex + 1) % Slots.Num()];

	ApplySlot(NextSlot);
}

void UCharacterEquipmentComponent::EquipItem(EEquipableItemType ItemType)
{
	AEquipableItem* Item = GetItem(ItemType);

	if (!Item || !CachedCharacter.IsValid())
	{
		return;
	}

	if (USkeletalMeshComponent* CharacterMesh = CachedCharacter->GetMesh())
	{
		UE_LOG(LogMyProject, Log, TEXT("[Equipment] в руки: %s (слот %d)"),
			*Item->GetName(), static_cast<int32>(ItemType));
		Item->OnEquipped(CharacterMesh, SocketCharacterWeapon);
	}
}

void UCharacterEquipmentComponent::UnequipItem(EEquipableItemType ItemType)
{
	AEquipableItem* Item = GetItem(ItemType);

	if (!Item || !CachedCharacter.IsValid())
	{
		return;
	}

	USkeletalMeshComponent* CharacterMesh = CachedCharacter->GetMesh();
	const FName HolsterSocket = GetHolsterSocket(ItemType);

	if (CharacterMesh && !HolsterSocket.IsNone() && CharacterMesh->DoesSocketExist(HolsterSocket))
	{
		Item->OnUnequipped(CharacterMesh, HolsterSocket);
		return;
	}

	// Кобуры/спины нет в скелете — прячем, чтобы оружие не висело в руках
	UE_LOG(LogMyProject, Warning, TEXT("[Equipment] Нет сокета '%s' для %s — предмет скрыт"),
		*HolsterSocket.ToString(), *Item->GetName());
	Item->SetActorHiddenInGame(true);
}

void UCharacterEquipmentComponent::RefreshItemsFromReplicated()
{
	// На сервере предметы уже в Items (спавн), на клиенте их надо найти среди акторов мира
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AEquipableItem*> Found;
	for (TActorIterator<AEquipableItem> It(World); It; ++It)
	{
		AEquipableItem* Item = *It;
		// ЗОНД 13.12: видим всё, что вообще дошло репликацией в клиентский мир,
		// и почему отбраковывается (Owner не приехал / ItemType=None / скрыт).
		UE_LOG(LogMyProject, Log, TEXT("[Equipment] кандидат %s: Owner=%s (наш %s), Type=%d, bRep=%d, Hidden=%d, Role=%s"),
			*GetNameSafe(Item), *GetNameSafe(Item ? Item->GetOwner() : nullptr), *GetNameSafe(GetOwner()),
			Item ? static_cast<int32>(Item->GetItemType()) : -1,
			Item && Item->GetIsReplicated() ? 1 : 0,
			Item && Item->IsHidden() ? 1 : 0,
			Item ? *UEnum::GetValueAsString(Item->GetLocalRole()) : TEXT("null"));
		if (IsValid(Item) && Item->GetOwner() == GetOwner())
		{
			Found.Add(Item);
		}
	}

	for (AEquipableItem* Item : Found)
	{
		const EEquipableItemType ItemType = Item->GetItemType();
		if (ItemType == EEquipableItemType::None)
		{
			continue;
		}

		// Приоритет у своего (AutonomousProxy) актора: RPC выстрела уходит только с него
		TObjectPtr<AEquipableItem>& Slot = Items.FindOrAdd(ItemType);
		if (!Slot || Item->GetLocalRole() == ROLE_AutonomousProxy)
		{
			Slot = Item;
		}
	}

	UE_LOG(LogMyProject, Log, TEXT("[Equipment] клиент подобрал предметов: %d для %s, Role=%s"),
		Items.Num(), *GetNameSafe(GetOwner()),
		*UEnum::GetValueAsString(GetOwnerRole()));

	// РЕПЛИКАЦИЯ: OnRep_CurrentSlot мог прийти ДО того, как предметы доехали (Items=0), и повторно
	// не придёт (слот не меняется). Догоняем: до 3 повторов с шагом 0.2с.
	// ВАЖНО: только CreateUObject (не лямбда) — лямбда с захватом this крашила на теардауне PIE.
	if (Items.Num() == 0 && !bRefreshRetryScheduled)
	{
		bRefreshRetryScheduled = true;
		RefreshRetryCount = 0;

		World->GetTimerManager().SetTimer(RetryHandle_RefreshItems,
			FTimerDelegate::CreateUObject(this, &UCharacterEquipmentComponent::RetryRefreshItems),
			0.2f, true, 0.2f);
	}
}

void UCharacterEquipmentComponent::ClearRetryTimer()
{
	bRefreshRetryScheduled = false;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RetryHandle_RefreshItems);
	}
}

void UCharacterEquipmentComponent::RetryRefreshItems()
{
	if (!GetWorld())
	{
		return;
	}

	if (Items.Num() > 0)
	{
		ClearRetryTimer();
		OnRep_CurrentSlot();
		return;
	}

	if (++RefreshRetryCount >= 3)
	{
		ClearRetryTimer();
		return;
	}

	RefreshItemsFromReplicated();

	// Предметы доехали — проигрываем текущий слот ещё раз (иначе оружие не в руках)
	if (Items.Num() > 0)
	{
		ClearRetryTimer();
		OnRep_CurrentSlot();
	}
}

AEquipableItem* UCharacterEquipmentComponent::GetItem(EEquipableItemType ItemType) const
{
	const TObjectPtr<AEquipableItem>* Found = Items.Find(ItemType);
	return Found ? Found->Get() : nullptr;
}

FName UCharacterEquipmentComponent::GetHolsterSocket(EEquipableItemType ItemType) const
{
	if (const FName* Found = HolsterSockets.Find(ItemType))
	{
		return *Found;
	}

	// Дефолт, если карта не настроена в BP
	switch (ItemType)
	{
	case EEquipableItemType::Pistol:
		return SocketCharacterSideArm;
	case EEquipableItemType::Rifle:
		return SocketCharacterBack;
	default:
		return NAME_None;
	}
}

TArray<EEquipableItemType> UCharacterEquipmentComponent::GetSlotOrder() const
{
	TArray<EEquipableItemType> Slots;
	Items.GetKeys(Slots);
	Slots.Sort([](const EEquipableItemType& Left, const EEquipableItemType& Right)
	{
		return static_cast<uint8>(Left) < static_cast<uint8>(Right);
	});

	return Slots;
}

void UCharacterEquipmentComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(UCharacterEquipmentComponent, CurrentSlot, COND_None);
}

void UCharacterEquipmentComponent::OnRep_CurrentSlot()
{
	// На клиентах: старое оружие в кобуру, новое в руки (без RPC — вызвано репликацией)
	if (!CachedCharacter.IsValid())
	{
		return;
	}

	RefreshItemsFromReplicated();

	for (const TPair<EEquipableItemType, TObjectPtr<AEquipableItem>>& Pair : Items)
	{
		if (Pair.Key == CurrentSlot)
		{
			continue;
		}

		UnequipItem(Pair.Key);
	}

	EquipItem(CurrentSlot);
	bIsEquipped = CurrentSlot != EEquipableItemType::None;

	UE_LOG(LogMyProject, Log, TEXT("[Equipment] OnRep CurrentSlot=%d (role=%s) для %s"),
		static_cast<int32>(CurrentSlot),
		*UEnum::GetValueAsString(GetOwnerRole()), *GetNameSafe(GetOwner()));

	// Стрейф/HUD перечитывают позу — и по локальному вводу, и по репликации
	if (AMyPlayerCharacter* Character = Cast<AMyPlayerCharacter>(GetOwner()))
	{
		Character->OnEquipmentSlotChanged();
	}
}

void UCharacterEquipmentComponent::ServerEquipItemInSlot_Implementation(EEquipableItemType ItemType)
{
	// Сервер — владелец состояния: меняет слот, дальше репликация разносит его всем, включая стрелка
	if (ItemType != EEquipableItemType::None && !GetItem(ItemType))
	{
		return;
	}

	if (CurrentSlot == ItemType)
	{
		return;
	}

	CurrentSlot = ItemType;
	OnRep_CurrentSlot();
}

void UCharacterEquipmentComponent::ToggleEquip()
{
	if (bIsEquipped)
	{
		Unequip();
	}
	else
	{
		Equip();
	}
}

void UCharacterEquipmentComponent::Fire()
{
	// ЗОНД 13.12: где рвётся цепочка ввод -> персонаж -> компонент -> оружие
	UE_LOG(LogMyProject, Log, TEXT("[ZOND] Equipment::Fire: Equipped=%d, Slot=%d, Items=%d, Weapon=%s, OwnerRole=%s"),
		bIsEquipped ? 1 : 0, static_cast<int32>(CurrentSlot), Items.Num(),
		*GetNameSafe(GetCurrentWeapon()), *UEnum::GetValueAsString(GetOwnerRole()));

	if (bIsEquipped)
	{
		if (ABaseWeapon* Weapon = GetCurrentWeapon())
		{
			Weapon->Shot();
		}
	}
}

void UCharacterEquipmentComponent::AltFire()
{
	if (bIsEquipped)
	{
		if (ABaseWeapon* Weapon = GetCurrentWeapon())
		{
			Weapon->AltShot();
		}
	}
}

void UCharacterEquipmentComponent::ToggleShotOrigin()
{
	if (ABaseWeapon* Weapon = GetCurrentWeapon())
	{
		Weapon->ToggleShotOrigin();
	}
}

EEquipableItemType UCharacterEquipmentComponent::GetCurrentEquippedItemType() const
{
	return (bIsEquipped && GetItem(CurrentSlot)) ? CurrentSlot : EEquipableItemType::None;
}

ABaseWeapon* UCharacterEquipmentComponent::GetCurrentWeapon() const
{
	return Cast<ABaseWeapon>(GetItem(CurrentSlot));
}
