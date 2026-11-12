#include "Core/LanEventRow.h"
#include "Core/LanText.h"

FLanEventRow FLanEventRow::Resolved() const
{
	auto Resolve = [](const FText& KeyText)
	{
		const FString Key = KeyText.ToString();
		return Key.IsEmpty() ? FText::GetEmpty() : LanText::T(FName(*Key));
	};

	FLanEventRow Out = *this;
	Out.Name = Resolve(Name);
	Out.FactLine = Resolve(FactLine);
	Out.AnchorLine = Resolve(AnchorLine);
	return Out;
}
