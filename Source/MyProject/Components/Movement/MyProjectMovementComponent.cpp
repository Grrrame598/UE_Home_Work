#include "Components/Movement/MyProjectMovementComponent.h"
#include "GameFramework/Character.h"
#include "Curves/CurveVector.h"
#include "Characters/MyPlayerCharacter.h"

// ---------------------------------------------------------------------------
// ДЗ №9: сохранённый ход и клиентская предсказательная модель (лекция Mov 01–03)
// ---------------------------------------------------------------------------

void FSavedMove_MyProject::Clear()
{
	Super::Clear();

	bSavedIsSprinting = false;
	bSavedIsMantling = false;
}

uint8 FSavedMove_MyProject::GetCompressedFlags() const
{
	uint8 Result = Super::GetCompressedFlags();

	if (bSavedIsSprinting)
	{
		Result |= FLAG_Custom_0;
	}
	if (bSavedIsMantling)
	{
		Result |= FLAG_Custom_1;
	}

	return Result;
}

bool FSavedMove_MyProject::CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const
{
	const FSavedMove_MyProject* NewMyProjectMove = static_cast<const FSavedMove_MyProject*>(NewMove.Get());

	if (bSavedIsSprinting != NewMyProjectMove->bSavedIsSprinting ||
		bSavedIsMantling != NewMyProjectMove->bSavedIsMantling)
	{
		return false;
	}

	return Super::CanCombineWith(NewMove, InCharacter, MaxDelta);
}

void FSavedMove_MyProject::SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData)
{
	Super::SetMoveFor(C, InDeltaTime, NewAccel, ClientData);

	const UMyProjectMovementComponent* MovementComponent = Cast<UMyProjectMovementComponent>(C->GetCharacterMovement());
	if (!MovementComponent)
	{
		return;
	}

	bSavedIsSprinting = MovementComponent->IsSprinting();
	bSavedIsMantling = MovementComponent->IsMantling();
}

void FSavedMove_MyProject::PrepMoveFor(ACharacter* C)
{
	Super::PrepMoveFor(C);

	UMyProjectMovementComponent* MovementComponent = Cast<UMyProjectMovementComponent>(C->GetCharacterMovement());
	if (!MovementComponent)
	{
		return;
	}

	// Локальное восстановление скорости — без этого клиент «дёргается» на коррекциях сервера
	MovementComponent->SetSprinting(bSavedIsSprinting);
}

FNetworkPredictionData_Client_MyProject::FNetworkPredictionData_Client_MyProject(const UCharacterMovementComponent& ClientMovement)
	: Super(ClientMovement)
{
}

FSavedMovePtr FNetworkPredictionData_Client_MyProject::AllocateNewMove()
{
	return FSavedMovePtr(new FSavedMove_MyProject());
}

void UMyProjectMovementComponent::PhysicsRotation(float DeltaTime)
{
	if (bForceRotation)
	{
		FRotator CurrentRotation = UpdatedComponent->GetComponentRotation();
		CurrentRotation.DiagnosticCheckNaN(TEXT("UMyProjectMovementComponent::PhysicsRotation(): CurrentRotation"));

		FRotator DeltaRot = GetDeltaRotation(DeltaTime);
		DeltaRot.DiagnosticCheckNaN(TEXT("UMyProjectMovementComponent::PhysicsRotation(): GetDeltaRotation"));

		const float AngleTolerance = 1e-3f;

		if (!CurrentRotation.Equals(ForceTargetRotation, AngleTolerance))
		{
			FRotator DesiredRotation = ForceTargetRotation;

			if (!FMath::IsNearlyEqual(CurrentRotation.Pitch, DesiredRotation.Pitch, AngleTolerance))
			{
				DesiredRotation.Pitch = FMath::FixedTurn(CurrentRotation.Pitch, DesiredRotation.Pitch, DeltaRot.Pitch);
			}
			if (!FMath::IsNearlyEqual(CurrentRotation.Yaw, DesiredRotation.Yaw, AngleTolerance))
			{
				DesiredRotation.Yaw = FMath::FixedTurn(CurrentRotation.Yaw, DesiredRotation.Yaw, DeltaRot.Yaw);
			}
			if (!FMath::IsNearlyEqual(CurrentRotation.Roll, DesiredRotation.Roll, AngleTolerance))
			{
				DesiredRotation.Roll = FMath::FixedTurn(CurrentRotation.Roll, DesiredRotation.Roll, DeltaRot.Roll);
			}

			DesiredRotation.DiagnosticCheckNaN(TEXT("UMyProjectMovementComponent::PhysicsRotation(): DesiredRotation"));
			MoveUpdatedComponent(FVector::ZeroVector, DesiredRotation, /*bSweep*/ false);
		}
		else
		{
			ForceTargetRotation = FRotator::ZeroRotator;
			bForceRotation = false;
		}
		return;
	}

	Super::PhysicsRotation(DeltaTime);
}

void UMyProjectMovementComponent::SetIsOutOfStamina(bool bInOutOfStamina)
{
	if (bIsOutOfStamina == bInOutOfStamina)
	{
		return;
	}
	bIsOutOfStamina = bInOutOfStamina;

	// В состоянии out of stamina бег останавливается
	if (bIsOutOfStamina && bIsSprinting)
	{
		bIsSprinting = false;
		if (AMyPlayerCharacter* MyCharacter = Cast<AMyPlayerCharacter>(CharacterOwner))
		{
			MyCharacter->StopSprint();
		}
	}
}

float UMyProjectMovementComponent::GetMaxSpeed() const
{
	// ДЗ №9: базовый UCharacterMovementComponent::GetMaxSpeed() на НЕ-авторитете возвращает 0,
	// поэтому автономного клиента считаем через Super, а свои скорости (спринт/усталость —
	// они уже восстановлены из FSavedMove::PrepMoveFor) применяем ВСЕГДА, для любой роли.
	if (CharacterOwner && CharacterOwner->GetLocalRole() == ROLE_AutonomousProxy)
	{
		return Super::GetMaxSpeed();
	}

	if (bIsSprinting)
	{
		return SprintSpeed;
	}
	if (bIsOutOfStamina)
	{
		return OutOfStaminaSpeed;
	}
	return Super::GetMaxSpeed();
}

void UMyProjectMovementComponent::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);

	// ДЗ №9: разбор флагов — только на сервере (и на симуляции); на autonomous-клиенте это replay
	// собственных ходов, там флаги уже выставлены локально, а Mantle(true) дёргать нельзя
	if (CharacterOwner && CharacterOwner->GetLocalRole() == ROLE_AutonomousProxy)
	{
		return;
	}

	bIsSprinting = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
	bWantsToMantle = (Flags & FSavedMove_Character::FLAG_Custom_1) != 0;

	// ДЗ №9 (D): дублируем флаг на персонажа — только оттуда он реплицируется и его читает AnimBP
	if (AMyPlayerCharacter* MyCharacter = Cast<AMyPlayerCharacter>(CharacterOwner))
	{
		MyCharacter->SetSprintingFromMovement(bIsSprinting);
	}

	if (bWantsToMantle && !IsMantling())
	{
		if (ACharacter* OwnerCharacter = Cast<ACharacter>(CharacterOwner))
		{
			// Старт мантла живёт в персонаже (ему нужны детектор/кривые), компонент только просит
			if (AMyPlayerCharacter* MyCharacter = Cast<AMyPlayerCharacter>(OwnerCharacter))
			{
				MyCharacter->Mantle(true);
			}
		}
	}
}

FNetworkPredictionData_Client* UMyProjectMovementComponent::GetPredictionData_Client() const
{
	if (!ClientPredictionData)
	{
		UMyProjectMovementComponent* MutableThis = const_cast<UMyProjectMovementComponent*>(this);
		MutableThis->ClientPredictionData = new FNetworkPredictionData_Client_MyProject(*this);
	}

	return ClientPredictionData;
}

void UMyProjectMovementComponent::StartMantle(const FMantlingMovementParameters& MantlingParameters)
{
	CurrentMantlingParameters = MantlingParameters;
	SetMovementMode(EMovementMode::MOVE_Custom, (uint8)ECustomMovementMode::CMOVE_Mantling);
}

void UMyProjectMovementComponent::EndMantle()
{
	// ДЗ №9: гасим реплицируемый флаг у персонажа (иначе AnimBP навсегда останется в мантле)
	if (AMyPlayerCharacter* MyCharacter = Cast<AMyPlayerCharacter>(CharacterOwner))
	{
		MyCharacter->SetMantlingFinished();
	}

	SetMovementMode(MOVE_Walking);
}

bool UMyProjectMovementComponent::IsMantling() const
{
	return UpdatedComponent && MovementMode == MOVE_Custom && CustomMovementMode == (uint8)ECustomMovementMode::CMOVE_Mantling;
}

void UMyProjectMovementComponent::PhysCustom(float DeltaTime, int32 Iterations)
{
	switch (CustomMovementMode)
	{
	case (uint8)ECustomMovementMode::CMOVE_Mantling:
	{
		PhysMantling(DeltaTime, Iterations);
		break;
	}
	default:
		break;
	}

	Super::PhysCustom(DeltaTime, Iterations);
}

void UMyProjectMovementComponent::PhysMantling(float DeltaTime, int32 Iterations)
{
	if (!IsValid(CurrentMantlingParameters.MantlingCurve))
	{
		return;
	}

	const float ElapsedTime = GetWorld()->GetTimerManager().GetTimerElapsed(MantlingTimer) + CurrentMantlingParameters.StartTime;

	const FVector MantlingCurveValue = CurrentMantlingParameters.MantlingCurve->GetVectorValue(ElapsedTime);

	const float PositionAlpha = MantlingCurveValue.X;
	const float XYCorrectionAlpha = MantlingCurveValue.Y;
	const float ZCorrectionAlpha = MantlingCurveValue.Z;

	FVector CorrectedInitialLocation = FMath::Lerp(CurrentMantlingParameters.InitialLocation, CurrentMantlingParameters.InitialAnimationLocation, XYCorrectionAlpha);
	CorrectedInitialLocation.Z = FMath::Lerp(CurrentMantlingParameters.InitialLocation.Z, CurrentMantlingParameters.InitialAnimationLocation.Z, ZCorrectionAlpha);

	const FVector NewLocation = FMath::Lerp(CorrectedInitialLocation, CurrentMantlingParameters.TargetLocation, PositionAlpha);
	const FRotator NewRotation = FMath::Lerp(CurrentMantlingParameters.InitialRotation, CurrentMantlingParameters.TargetRotation, PositionAlpha);

	const FVector Delta = NewLocation - GetActorLocation();

	FHitResult Hit;
	SafeMoveUpdatedComponent(Delta, NewRotation, false, Hit);
}

void UMyProjectMovementComponent::OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PreviousMovementMode, PreviousCustomMode);

	if (MovementMode == MOVE_Custom)
	{
		switch (CustomMovementMode)
		{
		case (uint8)ECustomMovementMode::CMOVE_Mantling:
		{
			GetWorld()->GetTimerManager().SetTimer(MantlingTimer, this, &UMyProjectMovementComponent::EndMantle, CurrentMantlingParameters.Duration, false);
			break;
		}
		default:
			break;
		}
	}
}
