# HW9 — Мультиплеер / репликация (чекпоинт)


## 0. ГЛАВНЫЙ ВЫВОД СЕССИИ 11.12 (читать первым — сэкономит полдня)

**«Пропали все фичи» вовсе не значит «сломался код». Сначала проверить ДВА ассета, потом трогать C++.**

1. **`MAP_Default` → World Settings → GameMode Override ОБЯЗАН быть `BP_MyProjectGameMode`.**
   Пустой Override = играется C++ `MyProjectGameMode` → спавнится чистый C++ `MyPlayerCharacter`
   (в логе `owner=MyPlayerCharacter_0` **без `_C_`**), а не `BP_MyPlayerCharacter_C_0`.
   Симптомы ровно такие: нет оружия (`ItemClasses=0`), нет HUD (`[HUD] не задан HUDWidgetClass`),
   нет приседа/урона/интерфейса, при этом движение и плавание работают (это всё в C++).
   **Пустой Override — это была НАША ошибка из теста 10.12, закоммиченная в `474ea7c`.** Так не делать.
2. **Проверка одной командой:** в логе `Saved/Logs/MyProject.log` искать `[Equipment] BeginPlay: owner=…`.
   `_0` без `_C_` → играется C++-класс, Override пуст. `BP_MyPlayerCharacter_C_0` → всё правильно.

**Порядок диагностики «фичи пропали» (не дольше 2 минут):**
`git status` (Content чист?) → GameMode Override в MAP_Default → имя owner в логе → потом уже логи C++.

**Второй урок: DLL от исходников не зависит.** `Binaries/Win64/UnrealEditor-MyProject.dll` в `.gitignore`.
После `git reset --hard` редактор продолжает крутить старую DLL → «откат не сработал».
Правило: **любой откат/правка C++ = пересборка `scripts/build_hw9.ps1` при ЗАКРЫТОМ редакторе**
(Live Coding иначе блокирует сборку: `Unable to build while Live Coding is active`).

**Третий урок:** правки в BP (ItemClasses, HUDWidgetClass, LowMantleSettings) — только `Compile` + `Ctrl+S` + `Save All`.
Проверка, что записалось: `Get-Item <путь>.uasset | Select LastWriteTime` — дата должна быть сегодняшней.
Если дата старая, редактор ничего не сохранил, и PIE играет версию из git.


Ветка: `Homework9` · папка: `C:\Users\FAZA-PC\Documents\Unreal Projects\MyProject_HW9` (git worktree)
База: `Homework8` (36d0f75). Ветка `Homework8` в это время на ревью — не трогать.

## 1. Требования задания (H_Work9.pdf)

1. Репликация бега и подтягивания персонажа.
2. Репликация выстрелов и получения урона.
3. Репликация перезарядки: анимация перезарядки на одном клиенте видна всем.
4. (Рекомендация) Репликация продвинутого перемещения из Блока №2: направление персонажа + анимация.

Подсказка из задания: в `RangeWeaponItem` вызов перезарядки на клиенте → **reliable Server RPC** → на сервере
**NetMulticast RPC** на все машины; в теле — анимация + добавление патронов; текущий боезапас — `Replicated` свойство.

Критерии приёмки = пункты 1–3 + анимации (бег, подтягивание, урон, перезарядка) видны на других клиентах,
а не только физическое перемещение.

Референсы: подтягивание — `C:\Edu\homeWork3-4\After_02_04`; лекции по репликации — `C:\Edu\homeWork8\lectures\lecture_all.txt`.

## 2a. Что взять из лекций (C:\Edu\homeWork8\lectures\lecture_all.txt, 2009 строк)

Там готовые рецепты под все три критерия — брать оттуда, а не изобретать:

- **Mov 01–02 «Спринт» (стр. 1–205).** Просто реплицировать флаг нельзя — будет rubber band, потому что
  `CharacterMovement` пересчитывает движение из `FSavedMove`. Рецепт: свой `FSavedMove_MyCharacter` (наследник
  `FSavedMove_Character`) с `bSavedIsSprinting` в кастомном compressed-флаге (`FLAG_Custom_0`, 1 бит),
  переопределить `Clear/GetCompressedFlags/CanCombineWith/SetMoveFor/PrepMoveFor`; свой
  `FNetworkPredictionData_Client_My`, `GetPredictionData_Client()` в персонаже (с `const_cast` + lazy init — стр. 160–190);
  `UpdateFromCompressedFlags()` в movement-компоненте — разбор флага на сервере; `friend`-класс для доступа
  к приватным полям компонента.
- **Mov 03 «Подтягивание» (стр. 208–400).** Источник механизма — референс из PDF `C:\Edu\homeWork3-4\After_02_04`
  (класс мантла, `Mantle()`, fixed-позиция/скорость, `StartMantle`, анимация). Сверху — сетевой слой:
  флаг `bSavedIsMantling` в `FLAG_Custom_1`, плюс **отдельное
  реплицируемое свойство** `bIsMantling` (`ReplicatedUsing=OnRep_IsMantling`) на персонаже; в `UpdateFromCompressedFlags`
  только на сервере — вызов `Mantle(force=true)`; в снятии флага прыжка для мантла: `Result ^= FLAG_JumpPressed`;
  старт анимации — на всех машинах, `StartMantle`-логика — только `ROLE_Authority` / locally-controlled;
  `OnRep_IsMantling` — только на `ROLE_SimulatedProxy`. Не забыть `GetLifetimeReplicatedProps`.
  Вывод лектора: лучше гонять сам `Mantle` через RPC с параметрами, чтобы не пересчитывать локально.
- **Mov 04–05 «Экипировка и стрельба» (стр. 364–470, 500–700).**`ServerEquipItemInSlot` (Reliable Server RPC)
  + `CurrentEquippedSlot` replicated с `RepNotify`; структура `FShotInfo` на квантованных векторах
  (`FVector_NetQuantize100` локация `*10`, направление — тоже net-quantized), массив `LastShotsInfo`
  `ReplicatedUsing=OnRep_LastShotsInfo` с `RepNotifyCondition = REPNOTIFY_Always`; метод `Shot()` на клиенте
  собирает массив → `ServerShot(TArray<FShotInfo>)` (Reliable) → `ShotInternal()` исполняет эффекты;
  `OnRep_LastShotsInfo` → `ShotInternal` на остальных клиентах. Ловушки: у equipable-айтемов должен быть
  `SetReplicates(true)`, у оружия-владельца `SetAutonomousProxy(true)` при установке Owner на сервере;
  иначе Server RPC молча не дойдёт. Анимация выстрела — через колбэк, не локально (стр. 845–860).
- **Mov 06 «Урон/здоровье» (стр. 866–905).** `Health` в `CharacterAttributesComponent` — `ReplicatedUsing=OnRep_Health`,
  компонент `SetIsReplicatedByDefault(true)`, `OnHealthChanged` → обновление HUD + смерть; `ProcessHit`/нанесение
  урона только под `GetOwner()->HasAuthority()` (сервер-авторити). `OnRep` не срабатывает на сервере — вызывать логику явно.
- **Mov 07 «Прожектайлы» (стр. 906–1030).** Пул объектов на сервере + реплицируемый массив прожектайлов,
  спавн только на сервере (иначе летит два снаряда).
- **Mov 18 «AI/башня» (стр. 1038–1140).** `CurrentTarget` replicated + `OnRep_CurrentTarget` на актёре-башне,
  `SetReplicates(true)` на AI-контроллере/башне. HW8-бот сам по себе реплицируется «из коробки» (через персонажа).
- **Стр. 1330–1470 (платформы).** Шаблон `bReplicates` + `GetLifetimeReplicatedProps` + `OnRep`; важное правило
  отладки: **запускать 3 инстанции** (сервер + 2 клиента) и смотреть `LocalRole` у колбэка;
  `GetLocalRole() == ROLE_Authority` для серверной логики, `ROLE_SimulatedProxy` — для косметики на клиентах.
- **Настройка теста (стр. 1450):** Play → Number of Players 3, Net Mode = Play As Listen Server,
  Advanced Settings → New Window Position 960 (окна не наезжают).
- Чего в лекциях НЕТ: перезарядки (п.3 задания) — её делаем по подсказке из PDF (Server RPC → Multicast).

## 2b. План работ (по этапам, коммит на этап)

- [ ] **A. Аудит — СДЕЛАНО 09.12 (факты по HW9).** `grep` по `Source/MyProject`: `Replicated` / `ReplicatedUsing` / `UFUNCTION(Server|Multicast|Client)` / `GetLifetimeReplicatedProps` — **0 совпадений**. Сети нет вообще.
      - `AMyPlayerCharacter` (`Characters/MyPlayerCharacter.h:17`) — наследует `ACharacter` напрямую, **своего movement-компонента нет**;
        `StartSprint/StopSprint` (`:369–430`) пишут `GetCharacterMovement()->MaxWalkSpeed` локально — это и даст rubber band на клиенте (лекция Mov 01).
      - Сам мантл — **отсутствует**: поиск `Mantle|Ledge|Ladder` по `Source` — пусто. Т.е. его надо сначала перенести из `C:\Edu\homeWork3-4\After_02_04` (см. 2c), а потом реплицировать.
      - Стамина: `CharacterAttributesComponent` (`:36–52`) — поле `Stamina`, тик тратит/восстанавливает, при нуле → `StopSprint`; поле не реплицировано → на клиентах стамина неверная.
      - Оружие: `CharacterEquipmentComponent` (слоты, спавн, `EquipItemInSlot`), `RangeWeaponItem`, `WeaponBarellComponent` (выстрел/разброс/патроны), `ExplosiveProjectile`-пул — ни одного RPC/свойства.
      - Ввод ушёл в `AMyPlayerController` (HW7): `OnSprintStarted`, `OnReload`, `OnFire`, `OnInteract` (`GameModes/MyPlayerController.h:42–60`) — RPC вешать отсюда или из персонажа.
      - AI: `AICharacter`, `AICharacter_Bot`, `MyAIController`, сервисы/таски + `AICoverComponent`/`AIPatrollingComponent` — по лекции Mov 18 AI реплицируется через персонажа, но `MyAIController` создаётся только на сервере; после правок проверить бота на клиентах.

## 2c. Подтягивание: что копировать из After_02_04 (прочитано)

Референс — проект `GameCode` (`C:\Edu\homeWork3-4\After_02_04\Source\GameCode`), код переносится в `MyProject`:
- `Components/LedgeDetectorComponent.{h,cpp}` — `FLedgeDescription` (`Location/LedgeNormal/Rotation`), `DetectLedge()`: 3 запроса по каналу `ECC_Climbable` (вперёд, вниз, overlap), параметры `MinimumLedgeHeight=40`, `MaximumLedgeHeight=200`, `ForwardCheckDistance=100`.
- `Components/MovementComponents/GCBaseCharacterMovementComponent.{h,cpp}` — `FMantlingMovementParameters`, `ECustomMovementMode::CMOVE_Mantling`, `StartMantle()` / `EndMantle()` / `PhysMantling()`, таймер `MantlingTimer`, `PhysicsRotation` + форс-поворот (`bForceRotation`, `ForceTargetRotation`), `GetCustomMovementMode()`.
- `Characters/GCBaseCharacter.{h,cpp}` — `Mantle(bool bForce)` (стр. 59–95), `CanMantle()` (:244), `FMantlingSettings` (High/Low, `LowMantleMaxHeight=125`), вызов `StartMantle`, `GetBaseCharacterMovementComponent()`.
- `Characters/Controllers/GCPlayerController.cpp:90` — `Mantle()` по вводу; в AnimInstance — флаг мантла для графа.
- В HW9: `AGCBaseCharacter` → `AMyPlayerCharacter` (сейчас наследует `ACharacter` напрямую — задать класс movement-компонента в BP или через `SetDefaultSubobjectClass`), префиксы `GC` → `MyProject`.
- Переносить **файлами целиком** (`.h`+`.cpp`) одной пачкой, не выдёргивать куски — иначе поплывут `#include`/`.generated.h`.\n- Термины: **мантл (подтягивание)** = забраться на уступ, `CMOVE_Mantling`, нужен для HW9.\n  **Клаймб (лазание по лестнице)** = `ALadder` + `CMOVE_Ladder`, для HW9 НЕ нужен, но приезжает вместе с компонентом — норм.\n- Ограничение референса: код **однопользовательский**, `Mantle()` вызывается локально без проверки роли.\n  Сетевой слой (сохранённый флаг в `FSavedMove`, `bIsMantling` RepNotify) — из лекций стр. 208–400, ложится сверху:\n  `UpdateFromCompressedFlags()` вызывает `Mantle(true)` на сервере.\n- Ассеты мантла (кривые `UCurveVector`, анимации) могут лежать только в `Content`/BP референса — проверить перед переносом.

- [x] **A0. Перенести мантл в HW9 — СДЕЛАНО 10.12 (коммит `51fc476`, локальный, без push).**
  - `Components/Movement/LedgeDetectorComponent.{h,cpp}`, `MyProjectMovementComponent.{h,cpp}` (ладдер вырезан), `Utils/MyProjectTraceTypes.{h,cpp}`.
  - `MyPlayerCharacter.{h,cpp}`: `FMantlingSettings` (глобальный scope — внутри класса `USTRUCT` не компилится), `Mantle()/CanMantle()/GetMantlingSettings()`,
    конструктор `FObjectInitializer::SetDefaultSubobjectClass<UMyProjectMovementComponent>`, `LedgeDetectorComponent` создаётся в конструкторе.
  - Канал `ECC_GameTraceChannel2` = `Climbing` (DefaultResponse=Ignore) — `Config/DefaultEngine.ini:245`; на уступах выставлять `Block` вручную (Trace Responses → Climbing).
  - Ввод: `IA_Mantle` создаётся в `EnsureInputDefaults()`, клавиша **X** (Q занят сменой оружия) → `OnMantle()` → `Mantle()`.
  - Сборка: `scripts/build_hw9.ps1` (запускать после закрытия редактора; Live Coding блокирует Build.bat).

- [x] **A1. Анимация мантла — СДЕЛАНО 10.12.**
  - Кривые: `Content/MyProject/Mantle/CV_LowMantling` + `CV_HighMantling` (скопированы из After_02_04, от скелета не зависят).
  - Серии UE4: `Content/Characters/Mannequin_UE4/Animations/Mantle/AS_Mantle_{Low_1m,High_2m}` (скопированы из референса).
  - Ретаргет на Manny готовым `RTG_UE4Manny_UE5Manny` → `Content/Characters/Mannequins/Animations/Mantle/` (монтажи `AM_Mantle_*` создаются из них).
  - В BP персонажа: `LowMantleSettings` = CV_LowMantling + AM_Mantle_Low_1m (Min 0 / Max 125), `HighMantleSettings` = CV_HighMantling + AM_Mantle_High_2m (125..200).
  - **ЦЕННЫЙ ОПЫТ AnimBP:** приватные / `VisibleAnywhere` поля C++ в AnimBP НЕ видны. Чтобы нода появилась в графе —
    добавить в `UMyPlayerAnimInstance` геттер `UFUNCTION(BlueprintPure, Category=..., meta=(BlueprintThreadSafe))` (для Control Rig — метаданные ОБЯЗАТЕЛЬНЫ,
    `BlueprintThreadSafe` как спецификатор UFUNCTION = ошибка UHT). Пример: `IsMantlingForAnimGraph()` + `bIsMantling` в `NativeUpdateAnimation`.
  - **Граф `ABP_Manny_Full` — КАРТА ЦЕПОЧЕЙ (снято с графа 10.12; `ABP_Manny` УСТАРЕЛ, не трогаем — вся работа только в `ABP_Manny_Full`):**
    1. `Main States` (State Machine) → `Slot 'DefaultSlot'` → `Transform (Modify) Bone` (Bone=root, Translation, Z=−10; Alpha ← Select от `CurrentEquippedItemType`) → `Component To Local` → `Blend Poses by bool (Blend_Swim_Logic).True Pose` → **`Layered blend per bone.Base Pose`**.
    2. Второй вход `Blend_Swim_Logic.False Pose` ← `Blend Poses by bool (False=B…; True=?)` → в его `False Pose` идёт `Slot 'DefaultSlot'`; выход → `Control Rig.Source` → .
    3. `Control Rig` → `Blend Poses by bool.True Pose` (а в `False Pose` — `BS_Swimming`) → **`Layered blend per bone.BlendPoses 0`**.
    4. `Select` (Bool) True=1.0 / False=0.0 — выход идёт В ДВА места: `Control Rig.Alpha` И `Layered blend per bone.BlendWeights 0`.
    5. Далее `Layered blend per bone` → `AO_Pistol` (Aim Offset; Yaw ← `Aim Yaw`, Pitch ← `Aim Pitch`) → `Output Pose`.

  - **Причина «с пистолетом мантл без анимации»:** `Control Rig` и `BlendWeights 0` пересчитывали позу при плавании. Фикс: `Index` у `Select` = `NOT IsMantling` **AND** (логика плавания),
    т.е. при мантле Control Rig не гасит монтаж. Проверено в PIE: с пистолетом / винтовкой / без оружия — работает.
  - **Внимание:** устаревший `ABP_Manny` НЕ правим; `bIsMantling` / `IsMantlingForAnimGraph` живут в C++ и доступны любому AnimBP на `MyPlayerAnimInstance`.
  - **ПРАВИЛО при добавлении новых монтажей:** монтаж должен идти через `Slot 'DefaultSlot'` и не попадать под `Control Rig` / `BlendWeights 0` с ненулевым весом. Новые флаги в граф — только через геттер в `UMyPlayerAnimInstance` с `meta=(BlueprintThreadSafe)`.

- [x] **B. Каркас теста — СДЕЛАНО 10.12.** PIE: `Net Mode = Play As Listen Server`, `Number of Players = 3`,
      Advanced Settings → `Left Position = 0`, `Top Position = 0`. Персонажи `_C_0/_C_1/_C_2` в каждом окне видны.
      Полезные команды для проверки: `ShowDebug INPUT`, `ShowDebug EnhancedInput`, `DisplayAll MyPlayerController Pawn`.

- [~] **C. Сеть: спринт + мантл — КОД НАПИСАН 10.12, ТЕСТ НЕ ПРОВЕДЁН (следующая точка входа).**
  - `MyProjectMovementComponent.h/.cpp`: `FSavedMove_MyProject` (`FLAG_Custom_0` = спринт, `FLAG_Custom_1` = мантл),
    `FNetworkPredictionData_Client_MyProject`, `GetPredictionData_Client()`, `UpdateFromCompressedFlags()` → на сервере `Mantle(true)`.
    `GetMaxSpeed()` — скорость с учётом спринта/усталости.
  - `MyPlayerCharacter`: спринт идёт через `MyMovementComponent->SetSprinting()`, `bIsMantling` — `ReplicatedUsing=OnRep_IsMantling`
    + `GetLifetimeReplicatedProps` + `IsMantling()` + `SetMantlingFinished()` (сброс в `EndMantle()`).
  - **Найденный баг и фикс:** у клиентов ввод доходил (ShowDebug INPUT работал, IMC активны), но персонаж стоял.
    Причина: не был выставлен `bReplicates`. Фикс в конструкторе: `bReplicates = true; SetReplicateMovement(true);` — логгика ввода в `MyPlayerController` верная, не трогать.
  - **TODO при старте следующей сессии:** собрать/уже собрано и проверить в 3 окнах: (1) клиент ходит, (2) спринт виден другому клиенту и без rubber band,
    (3) мантл клиента виден второму с монтажом, (4) в логе клиента `[Mantle] ... OnRep bIsMantling=1, Role=SimulatedProxy`.
    Если мантл на сервере не начинается — смотреть `UpdateFromCompressedFlags` и `bWantsToMantle`.

- [ ] **D. Продвинутое перемещение (Блок 2).** Реплицировать направление (yaw/aim offset) и анимационные флаги
      (спринт/присед/прыжок), а не только позицию.
- [ ] **E. Выстрелы (Mov 04–05).** `FShotInfo` (net-quantized) → массив `LastShotsInfo` (RepNotify + REPNOTIFY_Always),
      `ServerShot` (Reliable) → `ShotInternal` на сервере → `OnRep` на клиентах; у айтемов `SetReplicates(true)`,
      у оружия `SetAutonomousProxy(true)` на сервере.
- [ ] **F. Урон (Mov 06).** `Health` в `CharacterAttributesComponent` → `ReplicatedUsing=OnRep_Health`,
      нанесение урона только на сервере, `OnHealthChanged` → HUD + смерть; OnRep на сервере не вызывается.
- [ ] **G. Перезарядка (в лекциях нет, делать по PDF).** В `RangeWeaponItem`: клиент → `ServerReload()` (Reliable);
      сервер меняет `CurrentAmmo` (`Replicated`) и вызывает `Multicast_Reload()`; multicast проигрывает анимацию
      у всех; защита от двойной перезарядки на сервере. Проверять на 3 инстанциях.
- [ ] **H. Проверка на 2–3 клиентах.** Чек-лист: стрельба одного видна другому; урон отображается у обоих;
      анимация перезарядки у обоих; бег/подтягивание/присед видны; HUD/патроны синхронны.
- [ ] **I. Оформление PR.** Скриншоты/видео чек-листа, список изменённых классов в описании PR.

## 6. СТАТУС НА 11.12.2026 11:30 (точка возобновления)

- Коммиты: `51fc476` (A0 мантл), `2a05f97` (A1 анимация), **`474ea7c`** (C: сеть спринт+мантл + диагностика).
- Ветка `Homework9`: ahead origin/main на 13, **ничего не запушено**.

### ОПЕН-БАГ: на клиентах персонаж стоит на месте
- Сервер (окно 1): ввод работает, персонаж движется. Клиенты (2–3): `ShowDebug INPUT` показывает нажатия,
  но пешка не двигается.
- **Ключевой контрфакт:** если в `Default Pawn Class` поставить движковый `Default Pawn` (GameMode/PC не менять) —
  управление работает во всех трёх окнах. Значит спавн PC и possess корректны, ломается именно `AMyPlayerCharacter`.
- Логи `[Controller]` (`docs/logs.txt`): на сервере PC `_0/_1/_2` с `ROLE_Authority`; в клиентских мирах —
  `MyPlayerController_0` с `ROLE_AutonomousProxy, IsLocal=1, NetMode=3` — это НОРМАЛЬНО (нумерация в клиентском
  мире своя, `DisplayAll` показывает только релевантные акторы). Гипотеза «клиентские PC не спавнятся» — ОТВЕРГНУТА.
- НЕ причина (проверено): BP GameMode, World Settings, `Replicates`/`Replicate Movement`/`Net Load on Client`
  у `BP_MyPlayerCharacter` (true), отсутствие `BP_MyPlayerController` (есть только `Content/MyProject/AI/BP_MyAIController`,
  PC — чистый C++).

### Изменено в этапе C (474ea7c)
- `MyProjectMovementComponent`: `FSavedMove_MyProject` (FLAG_Custom_0 спринт, FLAG_Custom_1 мантл),
  `FNetworkPredictionData_Client_MyProject`, `GetPredictionData_Client`, `UpdateFromCompressedFlags`,
  `GetMaxSpeed` (autonomous — через `Super`, иначе 0 на не-авторитете), ранний выход для `ROLE_AutonomousProxy`.
- `MyPlayerCharacter`: `bReplicates`/`SetReplicateMovement`, `bIsMantling` + `OnRep_IsMantling` + `GetLifetimeReplicatedProps`,
  `StopSprint` не затирает `MaxWalkSpeed`, `ApplySpeedMultiplier` — только под `HasAuthority()`.
- `MyPlayerController`: `bReplicates = true` + диагностические логи (BeginPlay/OnPossess/AddMappingContexts).
- `MAP_Default.umap`: World Settings — убран `GameMode Override` (тест; вернуть при необходимости).

### СЛЕДУЮЩИЙ ШАГ (1 команда)
В клиентском окне PIE при **зажатом W**: `DisplayAll MyPlayerCharacter`
- `Velocity != 0` / `Location` меняется → движение есть, рассинхрон (копать `FSavedMove`/prediction).
- `Velocity == 0` → `AddMovementInput` не доходит: смотреть пару PC↔Pawn на клиенте (`MyPlayerController.cpp:44`)
  и `bUseControllerRotationYaw`/`bOrientRotationToMovement`.

## 6-старое. СТАТУС НА 10.12.2026 22:20 (история)

- Коммиты: `51fc476` (A0 мантл), `2a05f97` (A1 анимация). Оба **локальные, не запушены**.
- Этапы B (стенд 3 окна) и C (сеть: спринт + мантл) — **код написан, сборка успешна**, но НЕ проверено в PIE и НЕ закоммичено.
- Следующее действие: открыть проект → PIE 3 окна — чек-лист из этапа C.
- Сборка: `scripts/build_hw9.ps1` (только при закрытом редакторе; Live Coding блокирует).

## 3. Правила работы с репозиторием (схема веток)

- `main` — только принятые ДЗ. Работать в нём напрямую нельзя.
- Каждое ДЗ — своя ветка. Папка на диске = ветка (git worktree), `.git` общий.
- Сейчас: `MyProject` → `Homework8` (на ревью, PR открыт), `MyProject_HW9` → `Homework9` (работа).

## 4. Когда HW8 примут (пошагово)

1. На GitHub: **Merge pull request** для HW8.
2. Локально обновить main:
   ```
   git -C "…\MyProject" switch main
   git -C "…\MyProject" pull --ff-only
   ```
3. Влить свежий main в HW9 (папка HW9, редактор UE закрыт):
   ```
   git -C "…\MyProject_HW9" merge origin/main
   ```
   Конфликты решаются здесь; затем пересобрать (`Build.bat MyProjectEditor Win64 Development -Project=…`).
4. Дорабатывать HW9 в папке `MyProject_HW9`.
5. По готовности HW9:
   ```
   git -C "…\MyProject_HW9" add -A
   git -C "…\MyProject_HW9" commit -m "HW9: multiplayer replication"
   git -C "…\MyProject_HW9" push -u origin Homework9
   ```
   Затем открыть PR `Homework9 → main` (upstream почти настроен, но пуш всегда с явным именем ветки).
6. После приёма HW9 и мержа PR: обновить main (п.2), удалить папку-воркtree и ветку:
   ```
   git -C "…\MyProject" worktree remove "…\MyProject_HW9"
   git -C "…\MyProject" branch -d Homework9
   ```
   Если папку уже снесли вручную — `git worktree prune`. `.git/worktrees/…` чистится автоматически.
7. Новое ДЗ: `git worktree add "…\MyProject_HW10" -b Homework10 origin/main` — и цикл повторяется.

## 5. Ограничения / не забыть

- Последние коммиты: `51fc476` (A0 мантл), `2a05f97` (A1 анимация). Оба **локальные, не запушены**.
- Сейчас: код этапа C (сеть спринт+мантл) написан и **собран успешно**, но НЕ проверен в PIE и НЕ закоммичен.
- Следующее действие: открыть проект → PIE 3 окна → чек-лист из пункта C этого файла.
- Сборка без редактора: `scripts/build_hw9.ps1` (запуск сразу после закрытия UE).


- Одна рабочая копия = одна ветка; нельзя держать две папки с одинаковыми `.uasset` открытыми и править обе.
- `.uasset`/`.umap` — Git LFS (`.gitattributes`); после merge всегда пересобрать и открыть карту.
- Ассеты, созданные локально и не закоммиченные (пример: `M_Water_Transparent`), в новой папке отсутствуют —
  держать всё в git, а не «на диске».
