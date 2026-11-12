#include "Core/LanText.h"
#include "Core/LanCsv.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogLanText, Log, All);

namespace
{
	struct FEntry
	{
		FText En;
		FText Es; // empty = missing
	};

	struct FState
	{
		TMap<FName, FEntry> Entries;
		TSet<FName> Warned;
		ELanLanguage Language = ELanLanguage::English; // English regardless of OS (D6)
		bool bLoaded = false;
	};

	FState& State()
	{
		static FState S;
		return S;
	}

	void EnsureLoaded()
	{
		FState& S = State();
		if (S.bLoaded)
		{
			return;
		}
		S.bLoaded = true;

		const FString Dir = FPaths::ProjectContentDir() / TEXT("_Game/Data/Text");
		TArray<FString> Files;
		IFileManager::Get().FindFilesRecursive(Files, *Dir, TEXT("*.csv"), true, false);
		Files.Sort();
		for (const FString& File : Files)
		{
			FString Text;
			LanCsv::FTable Table;
			if (!FFileHelper::LoadFileToString(Text, *File) || !LanCsv::Parse(Text, Table))
			{
				UE_LOG(LogLanText, Warning, TEXT("Cannot read text file %s"), *File);
				continue;
			}
			for (int32 R = 0; R < Table.Rows.Num(); ++R)
			{
				const FString Key = Table.Get(R, TEXT("Key")).TrimStartAndEnd();
				if (Key.IsEmpty())
				{
					continue;
				}
				const FString En = Table.Get(R, TEXT("en"));
				const FString Es = Table.Get(R, TEXT("es"));
				FEntry& E = S.Entries.FindOrAdd(FName(*Key));
				E.En = FText::FromString(En);
				E.Es = Es.IsEmpty() ? FText::GetEmpty() : FText::FromString(Es);
			}
		}
		UE_LOG(LogLanText, Log, TEXT("Loaded %d text keys from %d files"), S.Entries.Num(), Files.Num());
	}
}

namespace LanText
{
	FText T(FName Key)
	{
		EnsureLoaded();
		FState& S = State();
		const FEntry* E = S.Entries.Find(Key);
		if (!E)
		{
			return FText::FromString(FString::Printf(TEXT("[%s]"), *Key.ToString()));
		}
		if (S.Language == ELanLanguage::Spanish)
		{
			if (!E->Es.IsEmpty())
			{
				return E->Es;
			}
			bool bAlready = false;
			S.Warned.Add(Key, &bAlready);
			if (!bAlready)
			{
				UE_LOG(LogLanText, Warning, TEXT("Missing es for key '%s', using en"), *Key.ToString());
			}
		}
		return E->En;
	}

	void SetLanguage(ELanLanguage L) { State().Language = L; }
	ELanLanguage GetLanguage() { return State().Language; }

	bool HasSpanish()
	{
		EnsureLoaded();
		const FState& S = State();
		if (S.Entries.Num() == 0)
		{
			return false;
		}
		for (const TPair<FName, FEntry>& P : S.Entries)
		{
			if (P.Value.Es.IsEmpty())
			{
				return false;
			}
		}
		return true;
	}

	void AddForTest(FName Key, const FString& En, const FString& Es)
	{
		EnsureLoaded();
		FEntry& E = State().Entries.FindOrAdd(Key);
		E.En = FText::FromString(En);
		E.Es = Es.IsEmpty() ? FText::GetEmpty() : FText::FromString(Es);
	}

	void ResetForTest()
	{
		State() = FState();
	}
}
