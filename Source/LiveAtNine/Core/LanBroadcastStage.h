#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "LanBroadcastStage.generated.h"

UENUM()
enum class ELanStageSpeaker : uint8
{
	None,
	Anchor,
	Expert,
	Reporter,
	Passerby
};

UINTERFACE(MinimalAPI)
class ULanBroadcastStage : public UInterface
{
	GENERATED_BODY()
};

/**
 * Contract between the broadcast sequencer (ALanGameMode, owner: gameplay) and the news-studio set (ALanStudio, owner: world2).
 * The sequencer decides WHEN, the stage decides HOW (camera cut, which characters are visible, how they move).
 * Every call must be safe to repeat and safe when meshes are missing (primitive fallbacks).
 */
class LIVEATNINE_API ILanBroadcastStage
{
	GENERATED_BODY()

public:
	/** Camera to the studio desk: anchor behind the desk; with bExpertOnCamera the expert (second chair) is the close-up. */
	virtual void CutToStudio(bool bExpertOnCamera) = 0;
	/** Camera to a street shot at EventFocus: reporter + camera operator in the foreground. PasserbyIndex >= 0 also shows that passer-by being interviewed (0..2). */
	virtual void CutToStreet(const FVector& EventFocus, int32 PasserbyIndex) = 0;
	/** Back to the normal recon/broadcast camera over the city (ALanReconPawn). Hides studio and street characters. */
	virtual void CutToCity() = 0;
	/** The speaker nods, leans and gestures while bTalking (driven by the voice line length); None stops everyone. */
	virtual void SetSpeaker(ELanStageSpeaker Speaker, bool bTalking) = 0;
};
