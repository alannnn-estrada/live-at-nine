// Tiny CSV helper shared by LanText and FLanTables (header row + keyed cells, value parsers).
#pragma once

#include "CoreMinimal.h"
#include "Serialization/Csv/CsvParser.h"
#include "UObject/Class.h"

namespace LanCsv
{
	struct FTable
	{
		TArray<FString> Header;
		TArray<TMap<FString, FString>> Rows; // header name -> cell

		/** First column is the DataTable row name. */
		FName RowName(int32 RowIdx) const
		{
			const FString* V = Header.Num() ? Rows[RowIdx].Find(Header[0]) : nullptr;
			return V ? FName(**V) : NAME_None;
		}
		FString Get(int32 RowIdx, const TCHAR* Col) const
		{
			const FString* V = Rows[RowIdx].Find(Col);
			return V ? *V : FString();
		}
	};

	/** Parses CSV text. Skips blank rows. Returns false if there is no header row. */
	inline bool Parse(const FString& Text, FTable& Out)
	{
		Out = FTable();
		const FCsvParser Parser(Text); // Text must outlive Parser (it does: same scope)
		const auto& Rows = Parser.GetRows();
		if (Rows.Num() == 0)
		{
			return false;
		}
		for (const TCHAR* Cell : Rows[0])
		{
			Out.Header.Add(FString(Cell).TrimStartAndEnd());
		}
		for (int32 R = 1; R < Rows.Num(); ++R)
		{
			const auto& Row = Rows[R];
			if (Row.Num() == 0 || (Row.Num() == 1 && FString(Row[0]).TrimStartAndEnd().IsEmpty()))
			{
				continue;
			}
			TMap<FString, FString>& Cells = Out.Rows.AddDefaulted_GetRef();
			for (int32 C = 0; C < Out.Header.Num() && C < Row.Num(); ++C)
			{
				Cells.Add(Out.Header[C], FString(Row[C]));
			}
		}
		return Out.Header.Num() > 0;
	}

	inline int32 ToInt(const FString& S, int32 Default = 0) { return S.TrimStartAndEnd().IsEmpty() ? Default : FCString::Atoi(*S); }
	inline float ToFloat(const FString& S, float Default = 0.f) { return S.TrimStartAndEnd().IsEmpty() ? Default : FCString::Atof(*S); }
	inline bool ToBool(const FString& S)
	{
		const FString T = S.TrimStartAndEnd();
		return T.Equals(TEXT("true"), ESearchCase::IgnoreCase) || T == TEXT("1") || T.Equals(TEXT("yes"), ESearchCase::IgnoreCase);
	}
	/** "(a,b)" or "a,b" or "(\"a\",\"b\")" -> names. Same format UE's DataTable importer accepts for TArray<FName>. */
	inline TArray<FName> ToNameArray(const FString& S)
	{
		FString T = S.TrimStartAndEnd();
		T.RemoveFromStart(TEXT("("));
		T.RemoveFromEnd(TEXT(")"));
		TArray<FString> Parts;
		T.ParseIntoArray(Parts, TEXT(","));
		TArray<FName> Out;
		for (FString& P : Parts)
		{
			P = P.TrimStartAndEnd().TrimQuotes();
			if (!P.IsEmpty())
			{
				Out.Add(FName(*P));
			}
		}
		return Out;
	}
	/** Enum by name; returns false if unknown. */
	template <typename TEnum>
	bool ToEnum(const FString& S, TEnum& Out)
	{
		const int64 V = StaticEnum<TEnum>()->GetValueByNameString(S.TrimStartAndEnd());
		if (V == INDEX_NONE)
		{
			return false;
		}
		Out = static_cast<TEnum>(V);
		return true;
	}
}
