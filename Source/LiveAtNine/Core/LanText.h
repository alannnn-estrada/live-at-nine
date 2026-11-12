// Text registry: CONTRACTS "Text v1" (D6: no user-visible literals, keys only). Game thread only.
#pragma once

#include "CoreMinimal.h"
#include "Core/LanTypes.h"

namespace LanText
{
	/** Localised text for Key. Unknown key -> "[Key]". es empty/missing -> en (one log warning per key). */
	FText T(FName Key);

	void SetLanguage(ELanLanguage L);
	ELanLanguage GetLanguage();

	/** True when at least one key exists and every key has a non-empty es (Settings hides the toggle otherwise). */
	bool HasSpanish();

	/** Registers/overrides a key from C++ (tests). Pass an empty Es to test the fallback. */
	void AddForTest(FName Key, const FString& En, const FString& Es);

	/** Drops the cache and the test keys, and resets the language to English; next T() reloads the CSVs. Tests only. */
	void ResetForTest();
}
