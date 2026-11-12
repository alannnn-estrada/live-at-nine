// DT_Events row: CONTRACTS "EventRow v1". Owner: gameplay.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Core/LanTypes.h"
#include "LanEventRow.generated.h"

class UTexture2D;

/**
 * Text fields (Name, FactLine, AnchorLine) are FText per the contract, but in DataTable/CSV they hold a TEXT KEY
 * (e.g. "event.rain.name"), never prose (D6). Call Resolved() to get a copy whose texts went through LanText::T
 * (current language). Resolved() must be called on the raw row only, never on an already resolved copy.
 * Id is the DataTable row name: it is not a CSV column, FLanTables fills it from the row name.
 */
USTRUCT(BlueprintType)
struct FLanEventRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "1", ClampMax = "5")) int32 Intensity = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ClampMin = "0", ClampMax = "3")) int32 Truth = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> Tags;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) EEventPattern Pattern = EEventPattern::Pop;
	/** Soft path key resolved by world/main to a static mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Mesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Count = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Radius = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Speed = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Duration = 8.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ShakeAmount = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName District;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Sfx;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bGrounded = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText FactLine;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FText AnchorLine;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UTexture2D> Icon;

	/** Copy with Name/FactLine/AnchorLine resolved through LanText::T. Empty key -> empty text. */
	FLanEventRow Resolved() const;
};
