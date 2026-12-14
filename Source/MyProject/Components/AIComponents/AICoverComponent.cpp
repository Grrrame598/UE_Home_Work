#include "Components/AIComponents/AICoverComponent.h"

#include "Actors/CoverPoint.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

UAICoverComponent::UAICoverComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

ACoverPoint* UAICoverComponent::FindCoverPoint(const FVector& ThreatLocation) const
{
	const AActor* Owner = GetOwner();
	UWorld* World = GetWorld();

	if (!IsValid(Owner) || !IsValid(World))
	{
		return nullptr;
	}

	const FVector OwnerLocation = Owner->GetActorLocation();

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(AICoverSearch), false, Owner);
	FCollisionObjectQueryParams ObjectParams(ECC_WorldStatic);

	TArray<FOverlapResult> Overlaps;
	// Профиль Pawn: укрытия-маркеры статические, но ищем по пересечению, а не по каналу трассы
	World->OverlapMultiByObjectType(Overlaps, OwnerLocation, FQuat::Identity, ObjectParams,
		FCollisionShape::MakeSphere(SearchRadius), QueryParams);

	ACoverPoint* BestCover = nullptr;
	float BestScore = -TNumericLimits<float>::Max();

	for (const FOverlapResult& Overlap : Overlaps)
	{
		ACoverPoint* CoverPoint = Cast<ACoverPoint>(Overlap.GetActor());

		if (!IsValid(CoverPoint) || CoverPoint->IsTaken())
		{
			continue;
		}

		const FVector CoverLocation = CoverPoint->GetActorLocation();
		const float DistanceToOwnerSq = FVector::DistSquared(OwnerLocation, CoverLocation);

		if (DistanceToOwnerSq > FMath::Square(SearchRadius + OverlapRadius))
		{
			continue;
		}

		// Оценка: ближе к боту — лучше (минус дистанция), дальше от угрозы — лучше (плюс дистанция).
		// Вес угрозы больше 1, чтобы бот предпочитал реальное укрытие, а не просто «рядом лежит»
		const float DistanceToThreat = FVector::Dist(ThreatLocation, CoverLocation);
		const float Score = -FMath::Sqrt(DistanceToOwnerSq) + DistanceToThreat * 1.5f;

		if (Score > BestScore)
		{
			BestScore = Score;
			BestCover = CoverPoint;
		}
	}

	return BestCover;
}

bool UAICoverComponent::OccupyCover(ACoverPoint* CoverPoint)
{
	if (!IsValid(CoverPoint))
	{
		return false;
	}

	if (CurrentCover == CoverPoint)
	{
		return true;
	}

	ReleaseCover();

	AActor* Owner = GetOwner();

	if (!CoverPoint->Occupy(Owner))
	{
		return false;
	}

	CurrentCover = CoverPoint;
	return true;
}

void UAICoverComponent::ReleaseCover()
{
	if (IsValid(CurrentCover))
	{
		CurrentCover->Release(GetOwner());
	}

	CurrentCover = nullptr;
}

void UAICoverComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Бот умер/удалён — бронь снять, иначе укрытие останется занятым навсегда
	ReleaseCover();

	Super::EndPlay(EndPlayReason);
}
