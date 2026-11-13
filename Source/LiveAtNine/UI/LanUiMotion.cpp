#include "UI/LanUiMotion.h"

#include "Components/Widget.h"
#include "Misc/ConfigCacheIni.h"
#include "Slate/WidgetTransform.h"

namespace
{
	const TCHAR* ConfigSection = TEXT("LiveAtNine.UI");
	const TCHAR* ConfigKey = TEXT("bReduceMotion");
	int8 CachedReduce = -1; // -1 = not read yet
}

namespace LanMotion
{
	bool ReduceMotion()
	{
		if (CachedReduce < 0)
		{
			bool bValue = false;
			if (GConfig)
			{
				GConfig->GetBool(ConfigSection, ConfigKey, bValue, GGameUserSettingsIni);
			}
			CachedReduce = bValue ? 1 : 0;
		}
		return CachedReduce > 0;
	}

	void SetReduceMotion(bool bOn)
	{
		CachedReduce = bOn ? 1 : 0;
		if (GConfig)
		{
			GConfig->SetBool(ConfigSection, ConfigKey, bOn, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
	}

	void SetXform(UWidget* Widget, FVector2D Translation, float Scale, float AngleDeg)
	{
		if (Widget)
		{
			Widget->SetRenderTransform(FWidgetTransform(Translation, FVector2D(Scale, Scale), FVector2D::ZeroVector, AngleDeg));
		}
	}
}
