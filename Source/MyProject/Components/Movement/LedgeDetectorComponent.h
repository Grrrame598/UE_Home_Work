#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Utils/MyProjectTraceTypes.h"
#include "LedgeDetectorComponent.generated.h"

/** Description of a detected ledge.
 * Перенесено из After_02_04 под ДЗ №9 (мантл). DetectLedge: 3 запроса по каналу ECC_Climbing.
 */
USTRUCT(BlueprintType)
struct FLedgeDescription
{
	GENERATED_BODY()

	/** Player's location for detected ledge (considering a player's capsule half-height) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ledge description")
	FVector Location = FVector::ZeroVector;

	/** Ledge 2D normal (without Z-coordinate). Returned by forward sweep test */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ledge description")
	FVector LedgeNormal = FVector::ZeroVector;

	/** Player's rotation on a detected ledge. Orientation of negative ledge normal */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ledge description")
	FRotator Rotation = FRotator::ZeroRotator;
};

/** Component for detecting available ledges for a mantling movement. */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class MYPROJECT_API ULedgeDetectorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULedgeDetectorComponent();

	/** Detects a ledge available for mantling.
	 * 1. Forward test (ECC_Climbing): capsule sweep in a movement direction.
	 * 2. Downward test (ECC_Climbing): sphere sweep from a ledge maximum height.
	 * 3. Overlap test (Pawn profile): player's capsule must not overlap anything at a ledge's position.
	 */
	bool DetectLedge(OUT FLedgeDescription& LedgeDescription);

protected:
	virtual void BeginPlay() override;

	/** Minimal height from Player's bottom to a detected ledge. Usually equals to MaxStepHeight */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Detection settings", meta = (UIMin = 0.0f, ClampMin = 0.0f))
	float MinimumLedgeHeight = 40.0f;

	/** Maximal height from Player's bottom to a detected ledge. Max obstacle height available for mantling */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Detection settings", meta = (UIMin = 0.0f, ClampMin = 0.0f))
	float MaximumLedgeHeight = 200.0f;

	/** Maximum distance from player to a detected ledge in a movement direction */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Detection settings", meta = (UIMin = 0.0f, ClampMin = 0.0f))
	float ForwardCheckDistance = 100.0f;

private:
	/** Pointer to a component's owner casted to ACharacter class */
	TWeakObjectPtr<class ACharacter> CachedCharacterOwner;
};
