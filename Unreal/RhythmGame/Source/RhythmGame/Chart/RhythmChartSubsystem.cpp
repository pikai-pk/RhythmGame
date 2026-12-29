#include "Chart/RhythmChartSubsystem.h"
#include "Data/RhythmSaveGame.h"
#include "Audio/RhythmAudioSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

void URhythmChartSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	URhythmSaveGame* Save = GetOrLoadSaveGame();
	if (Save && GetGameInstance())
	{
		if (URhythmAudioSubsystem* Audio = GetGameInstance()->GetSubsystem<URhythmAudioSubsystem>())
		{
			Audio->SetMusicVolume(Save->MusicVolume);
			Audio->SetSfxVolume(Save->SfxVolume);
		}
	}

	EnsureStarterLevelExists();
	RefreshSongList();
}

FString URhythmChartSubsystem::GetCustomSongsRootDir() const
{
	// In packaged builds, FPaths::RootDir() is the folder containing top-level RhythmGame.exe
	const FString RootSongsDir = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::RootDir(), TEXT("CustomSongs")));
	if (IFileManager::Get().DirectoryExists(*RootSongsDir))
	{
		return RootSongsDir;
	}

	const FString LaunchSongsDir = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::LaunchDir(), TEXT("CustomSongs")));
	if (IFileManager::Get().DirectoryExists(*LaunchSongsDir))
	{
		return LaunchSongsDir;
	}

	const FString ProjectSongsDir = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("CustomSongs")));
	return ProjectSongsDir;
}

void URhythmChartSubsystem::EnsureStarterLevelExists() const
{
	const FString RootDir = GetCustomSongsRootDir();
	const FString Level1Dir = FPaths::Combine(RootDir, TEXT("01_LowBatteryGirl"));
	IFileManager::Get().MakeDirectory(*Level1Dir, true);

	const FString MetaPath = FPaths::Combine(Level1Dir, TEXT("meta.json"));
	if (!FPaths::FileExists(MetaPath))
	{
		const FString MetaJson = TEXT("{\n")
			TEXT("  \"songId\": \"01_LowBatteryGirl\",\n")
			TEXT("  \"title\": \"1% Low Battery Girl (I Need a Charge)\",\n")
			TEXT("  \"artist\": \"Custom Level 01\",\n")
			TEXT("  \"audioFile\": \"audio.mp3\",\n")
			TEXT("  \"coverFile\": \"cover.png\",\n")
			TEXT("  \"bpm\": 124.0,\n")
			TEXT("  \"durationSec\": 78.0,\n")
			TEXT("  \"easyStars\": 2,\n")
			TEXT("  \"hardStars\": 5\n")
			TEXT("}\n");
		FFileHelper::SaveStringToFile(MetaJson, *MetaPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	const FString EasyPath = FPaths::Combine(Level1Dir, TEXT("chart_easy.json"));
	if (!FPaths::FileExists(EasyPath))
	{
		FRhythmChart EasyChart;
		EasyChart.SongId = TEXT("01_LowBatteryGirl");
		EasyChart.Difficulty = ERhythmDifficulty::Easy;
		EasyChart.Stars = 2;
		EasyChart.Bpm = 124.0;
		EasyChart.FirstBeatOffsetSec = 0.0;
		EasyChart.PerfectWindowMs = 95.0;

		auto AddPhrase = [&EasyChart](int32 Id, double StartBeat, double Speed, ERhythmPhraseType Type, double HoldBeats,
			std::initializer_list<bool> Mask, const FString& Warning = TEXT(""), double LeadBeats = 2.0)
		{
			FRhythmPhrase P;
			P.Id = Id;
			P.StartBeat = StartBeat;
			P.SpeedMult = Speed;
			P.Type = Type;
			P.HoldBeats = HoldBeats;
			P.SlotMask = TArray<bool>(Mask);
			P.WarningText = Warning;
			P.WarningLeadBeats = LeadBeats;
			EasyChart.Phrases.Add(P);
		};

		// Intro warm-up + Verse 1 (1.0x normal 7-beat phrases)
		AddPhrase(1, 8.0,  1.0, ERhythmPhraseType::Tap,  0.0, { true, true, true, true, true, true });
		AddPhrase(2, 16.0, 1.0, ERhythmPhraseType::Tap,  0.0, { true, true, true, true, true, true });
		AddPhrase(3, 24.0, 1.0, ERhythmPhraseType::Tap,  0.0, { true, true, false, true, true, true });
		AddPhrase(4, 32.0, 1.0, ERhythmPhraseType::Tap,  0.0, { true, true, true, true, true, true });
		// Chorus 1: Hold & Release showcase
		AddPhrase(5, 40.0, 1.0, ERhythmPhraseType::Hold, 2.0, { true, true, true, true, true, true }, TEXT("! 长按! 进度条充满就松手!"), 2.0);
		AddPhrase(6, 52.0, 1.0, ERhythmPhraseType::Tap,  0.0, { true, false, true, false, true, true });
		AddPhrase(7, 60.0, 1.0, ERhythmPhraseType::Hold, 2.0, { true, true, true, true, true, true }, TEXT("! 长按! 进度条充满就松手!"), 2.0);
		// Speed-up section
		AddPhrase(8, 72.0, 2.0, ERhythmPhraseType::Tap,  0.0, { true, true, true, true, true, true }, TEXT("! 即将加速"), 4.0);
		AddPhrase(9, 78.0, 2.0, ERhythmPhraseType::Tap,  0.0, { true, true, true, true, true, true });
		AddPhrase(10, 84.0, 2.0, ERhythmPhraseType::Tap, 0.0, { true, true, false, true, true, true });
		AddPhrase(11, 92.0, 1.0, ERhythmPhraseType::Tap, 0.0, { true, false, true, false, true, false });
		// Finale Hold + Tap
		AddPhrase(12, 104.0, 1.0, ERhythmPhraseType::Hold, 3.0, { true, true, true, true, true, true }, TEXT("! 长按! 进度条充满就松手!"), 2.0);
		AddPhrase(13, 120.0, 1.0, ERhythmPhraseType::Tap,  0.0, { true, true, true, true, true, true });
		AddPhrase(14, 132.0, 2.0, ERhythmPhraseType::Tap,  0.0, { true, true, true, true, true, true }, TEXT("! 即将加速"), 3.0);
		AddPhrase(15, 140.0, 1.0, ERhythmPhraseType::Hold, 2.0, { true, true, true, true, true, true }, TEXT("! 长按! 进度条充满就松手!"), 2.0);

		FString Err;
		SaveChartToJson(EasyPath, EasyChart, Err);
	}

	const FString HardPath = FPaths::Combine(Level1Dir, TEXT("chart_hard.json"));
	if (!FPaths::FileExists(HardPath))
	{
		FRhythmChart HardChart;
		HardChart.SongId = TEXT("01_LowBatteryGirl");
		HardChart.Difficulty = ERhythmDifficulty::Hard;
		HardChart.Stars = 5;
		HardChart.Bpm = 124.0;
		HardChart.FirstBeatOffsetSec = 0.0;
		HardChart.PerfectWindowMs = 75.0;

		auto AddPhrase = [&HardChart](int32 Id, double StartBeat, double Speed, ERhythmPhraseType Type, double HoldBeats,
			std::initializer_list<bool> Mask, const FString& Warning = TEXT(""), double LeadBeats = 2.0)
		{
			FRhythmPhrase P;
			P.Id = Id;
			P.StartBeat = StartBeat;
			P.SpeedMult = Speed;
			P.Type = Type;
			P.HoldBeats = HoldBeats;
			P.SlotMask = TArray<bool>(Mask);
			P.WarningText = Warning;
			P.WarningLeadBeats = LeadBeats;
			HardChart.Phrases.Add(P);
		};

		// Dense Triple-Threat style chart: syncopated X masks, fast taps, fast holds, speed shifts
		AddPhrase(1,  8.0,  1.0, ERhythmPhraseType::Tap,  0.0, { true, true, false, true, true, true });
		AddPhrase(2,  16.0, 2.0, ERhythmPhraseType::Tap,  0.0, { true, true, true, true, true, true }, TEXT("! 即将加速"), 2.0);
		AddPhrase(3,  20.0, 2.0, ERhythmPhraseType::Tap,  0.0, { true, false, true, false, true, true });
		AddPhrase(4,  26.0, 1.0, ERhythmPhraseType::Tap,  0.0, { true, false, true, false, true, false });
		AddPhrase(5,  34.0, 2.0, ERhythmPhraseType::Hold, 2.0, { true, true, true, true, true, true }, TEXT("! 长按! 进度条充满就松手!"), 2.0);
		AddPhrase(6,  42.0, 2.0, ERhythmPhraseType::Tap,  0.0, { true, true, false, true, true, true });
		AddPhrase(7,  48.0, 1.0, ERhythmPhraseType::Hold, 2.0, { true, false, true, false, true, false }, TEXT("! 长按! 进度条充满就松手!"), 2.0);
		AddPhrase(8,  58.0, 2.0, ERhythmPhraseType::Tap,  0.0, { true, true, true, false, true, true });
		AddPhrase(9,  64.0, 2.0, ERhythmPhraseType::Hold, 3.0, { true, true, true, true, true, true }, TEXT("! 长按! 进度条充满就松手!"), 2.0);
		// Bridge hyper speed
		AddPhrase(10, 74.0, 2.0, ERhythmPhraseType::Tap,  0.0, { true, true, true, true, true, true }, TEXT("! 即将加速"), 4.0);
		AddPhrase(11, 78.0, 2.0, ERhythmPhraseType::Tap,  0.0, { true, true, false, true, true, true });
		AddPhrase(12, 82.0, 4.0, ERhythmPhraseType::Tap,  0.0, { true, true, true, true, true, true }, TEXT("! 即将加速"), 2.0);
		AddPhrase(13, 86.0, 4.0, ERhythmPhraseType::Tap,  0.0, { true, true, true, true, true, true });
		AddPhrase(14, 90.0, 2.0, ERhythmPhraseType::Hold, 2.0, { true, false, true, false, true, true }, TEXT("! 长按! 进度条充满就松手!"), 2.0);
		AddPhrase(15, 98.0, 2.0, ERhythmPhraseType::Tap,  0.0, { true, true, true, false, false, false });
		AddPhrase(16, 106.0, 1.0, ERhythmPhraseType::Tap, 0.0, { true, true, true, false, false, false });
		// Final sprint
		AddPhrase(17, 118.0, 2.0, ERhythmPhraseType::Tap, 0.0, { true, false, true, false, true, false }, TEXT("! 即将加速"), 3.0);
		AddPhrase(18, 124.0, 2.0, ERhythmPhraseType::Hold, 2.0, { true, true, true, true, true, true }, TEXT("! 长按! 进度条充满就松手!"), 2.0);
		AddPhrase(19, 132.0, 2.0, ERhythmPhraseType::Tap, 0.0, { true, true, true, true, true, true });
		AddPhrase(20, 138.0, 2.0, ERhythmPhraseType::Hold, 3.0, { true, false, true, false, true, true }, TEXT("! 长按! 进度条充满就松手!"), 2.0);

		// Add dynamic mask reveal demo on Phrase 4
		FRhythmDynamicMaskChange Reveal;
		Reveal.AtStep = 2;
		Reveal.SlotIndex = 3;
		Reveal.bVisible = true;
		HardChart.Phrases[3].DynamicMaskChanges.Add(Reveal);

		FString Err;
		SaveChartToJson(HardPath, HardChart, Err);
	}
}

void URhythmChartSubsystem::RefreshSongList()
{
	Songs.Reset();

	const FString RootDir = GetCustomSongsRootDir();
	if (!IFileManager::Get().DirectoryExists(*RootDir))
	{
		return;
	}

	TArray<FString> SubDirs;
	IFileManager::Get().FindFiles(SubDirs, *FPaths::Combine(RootDir, TEXT("*")), false, true);
	SubDirs.Sort();

	for (const FString& DirName : SubDirs)
	{
		const FString FullFolder = FPaths::Combine(RootDir, DirName);
		FRhythmSongMeta Meta;
		if (ParseMetaFile(FullFolder, Meta))
		{
			Songs.Add(Meta);
		}
	}
}

bool URhythmChartSubsystem::ParseMetaFile(const FString& SongFolder, FRhythmSongMeta& OutMeta) const
{
	OutMeta = FRhythmSongMeta();
	OutMeta.FolderPath = SongFolder;
	OutMeta.SongId = FPaths::GetCleanFilename(SongFolder);
	OutMeta.Title = OutMeta.SongId;

	const FString MetaPath = FPaths::Combine(SongFolder, TEXT("meta.json"));
	if (FPaths::FileExists(MetaPath))
	{
		FString JsonStr;
		if (FFileHelper::LoadFileToString(JsonStr, *MetaPath))
		{
			TSharedPtr<FJsonObject> RootObj;
			TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonStr);
			if (FJsonSerializer::Deserialize(Reader, RootObj) && RootObj.IsValid())
			{
				RootObj->TryGetStringField(TEXT("songId"), OutMeta.SongId);
				RootObj->TryGetStringField(TEXT("title"), OutMeta.Title);
				RootObj->TryGetStringField(TEXT("artist"), OutMeta.Artist);

				FString AudioRel = TEXT("audio.mp3");
				RootObj->TryGetStringField(TEXT("audioFile"), AudioRel);
				OutMeta.AudioFilePath = FPaths::Combine(SongFolder, AudioRel);

				FString CoverRel = TEXT("cover.png");
				RootObj->TryGetStringField(TEXT("coverFile"), CoverRel);
				OutMeta.CoverFilePath = FPaths::Combine(SongFolder, CoverRel);

				RootObj->TryGetNumberField(TEXT("bpm"), OutMeta.Bpm);
				RootObj->TryGetNumberField(TEXT("durationSec"), OutMeta.DurationSec);
				RootObj->TryGetNumberField(TEXT("easyStars"), OutMeta.EasyStars);
				RootObj->TryGetNumberField(TEXT("hardStars"), OutMeta.HardStars);
			}
		}
	}

	// Auto-detect audio.mp3, audio.wav, or any *.mp3 / *.wav in the song folder
	if (OutMeta.AudioFilePath.IsEmpty() || !FPaths::FileExists(OutMeta.AudioFilePath))
	{
		const FString Mp3Path = FPaths::Combine(SongFolder, TEXT("audio.mp3"));
		const FString WavPath = FPaths::Combine(SongFolder, TEXT("audio.wav"));
		if (FPaths::FileExists(Mp3Path))
		{
			OutMeta.AudioFilePath = Mp3Path;
		}
		else if (FPaths::FileExists(WavPath))
		{
			OutMeta.AudioFilePath = WavPath;
		}
		else
		{
			TArray<FString> FoundAudio;
			IFileManager::Get().FindFiles(FoundAudio, *FPaths::Combine(SongFolder, TEXT("*.mp3")), true, false);
			if (FoundAudio.Num() == 0)
			{
				IFileManager::Get().FindFiles(FoundAudio, *FPaths::Combine(SongFolder, TEXT("*.wav")), true, false);
			}
			if (FoundAudio.Num() > 0)
			{
				OutMeta.AudioFilePath = FPaths::Combine(SongFolder, FoundAudio[0]);
			}
		}
	}
	OutMeta.bAudioFileExists = !OutMeta.AudioFilePath.IsEmpty() && FPaths::FileExists(OutMeta.AudioFilePath);

	OutMeta.EasyChartPath = FPaths::Combine(SongFolder, TEXT("chart_easy.json"));
	OutMeta.HardChartPath = FPaths::Combine(SongFolder, TEXT("chart_hard.json"));
	OutMeta.bHasEasy = FPaths::FileExists(OutMeta.EasyChartPath);
	OutMeta.bHasHard = FPaths::FileExists(OutMeta.HardChartPath);

	return OutMeta.bHasEasy || OutMeta.bHasHard || OutMeta.bAudioFileExists;
}

bool URhythmChartSubsystem::LoadChart(const FRhythmSongMeta& SongMeta, ERhythmDifficulty Difficulty, FRhythmChart& OutChart, FString& OutError) const
{
	OutChart = FRhythmChart();
	FString ChartPath = (Difficulty == ERhythmDifficulty::Hard) ? SongMeta.HardChartPath : SongMeta.EasyChartPath;
	if (!FPaths::FileExists(ChartPath))
	{
		// Fallback to whichever difficulty chart exists
		ChartPath = SongMeta.bHasEasy ? SongMeta.EasyChartPath : SongMeta.HardChartPath;
	}

	if (!FPaths::FileExists(ChartPath))
	{
		// Return empty valid chart ready for recording
		OutChart.SongId = SongMeta.SongId;
		OutChart.Difficulty = Difficulty;
		OutChart.Bpm = SongMeta.Bpm;
		OutChart.Stars = (Difficulty == ERhythmDifficulty::Hard) ? SongMeta.HardStars : SongMeta.EasyStars;
		OutError = TEXT("Chart file not found; created empty chart.");
		return false;
	}

	FString JsonStr;
	if (!FFileHelper::LoadFileToString(JsonStr, *ChartPath))
	{
		OutError = FString::Printf(TEXT("Failed to read chart: %s"), *ChartPath);
		return false;
	}

	TSharedPtr<FJsonObject> RootObj;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonStr);
	if (!FJsonSerializer::Deserialize(Reader, RootObj) || !RootObj.IsValid())
	{
		OutError = FString::Printf(TEXT("Invalid JSON in chart: %s"), *ChartPath);
		return false;
	}

	RootObj->TryGetStringField(TEXT("version"), OutChart.Version);
	RootObj->TryGetStringField(TEXT("songId"), OutChart.SongId);
	FString DiffStr;
	if (RootObj->TryGetStringField(TEXT("difficulty"), DiffStr))
	{
		OutChart.Difficulty = DiffStr.Equals(TEXT("Hard"), ESearchCase::IgnoreCase) ? ERhythmDifficulty::Hard : ERhythmDifficulty::Easy;
	}
	else
	{
		OutChart.Difficulty = Difficulty;
	}

	RootObj->TryGetNumberField(TEXT("stars"), OutChart.Stars);
	RootObj->TryGetNumberField(TEXT("bpm"), OutChart.Bpm);
	RootObj->TryGetNumberField(TEXT("firstBeatOffsetSec"), OutChart.FirstBeatOffsetSec);
	RootObj->TryGetNumberField(TEXT("perfectWindowMs"), OutChart.PerfectWindowMs);

	const TArray<TSharedPtr<FJsonValue>>* BpmArr = nullptr;
	if (RootObj->TryGetArrayField(TEXT("bpmChanges"), BpmArr))
	{
		for (const TSharedPtr<FJsonValue>& Val : *BpmArr)
		{
			const TSharedPtr<FJsonObject>* ObjPtr = nullptr;
			if (Val->TryGetObject(ObjPtr) && ObjPtr->IsValid())
			{
				FRhythmBpmChange Change;
				(*ObjPtr)->TryGetNumberField(TEXT("beat"), Change.Beat);
				(*ObjPtr)->TryGetNumberField(TEXT("bpm"), Change.Bpm);
				OutChart.BpmChanges.Add(Change);
			}
		}
	}

	const TArray<TSharedPtr<FJsonValue>>* PhraseArr = nullptr;
	if (RootObj->TryGetArrayField(TEXT("phrases"), PhraseArr))
	{
		int32 AutoId = 1;
		for (const TSharedPtr<FJsonValue>& Val : *PhraseArr)
		{
			const TSharedPtr<FJsonObject>* ObjPtr = nullptr;
			if (!Val->TryGetObject(ObjPtr) || !ObjPtr->IsValid())
			{
				continue;
			}
			const TSharedPtr<FJsonObject>& Obj = *ObjPtr;

			FRhythmPhrase Phrase;
			Phrase.Id = AutoId++;
			Obj->TryGetNumberField(TEXT("id"), Phrase.Id);
			Obj->TryGetNumberField(TEXT("startBeat"), Phrase.StartBeat);
			Obj->TryGetNumberField(TEXT("speedMult"), Phrase.SpeedMult);
			Phrase.SpeedMult = FMath::Max(0.25, Phrase.SpeedMult);

			FString TypeStr = TEXT("Tap");
			Obj->TryGetStringField(TEXT("type"), TypeStr);
			Phrase.Type = TypeStr.Equals(TEXT("Hold"), ESearchCase::IgnoreCase) ? ERhythmPhraseType::Hold : ERhythmPhraseType::Tap;

			Obj->TryGetNumberField(TEXT("holdBeats"), Phrase.HoldBeats);
			Obj->TryGetStringField(TEXT("warningText"), Phrase.WarningText);
			Obj->TryGetNumberField(TEXT("warningLeadBeats"), Phrase.WarningLeadBeats);

			Phrase.SlotMask.Init(true, 6);
			const TArray<TSharedPtr<FJsonValue>>* MaskArr = nullptr;
			if (Obj->TryGetArrayField(TEXT("slotMask"), MaskArr))
			{
				for (int32 i = 0; i < FMath::Min(6, MaskArr->Num()); ++i)
				{
					int32 MaskInt = 1;
					if ((*MaskArr)[i]->TryGetNumber(MaskInt))
					{
						Phrase.SlotMask[i] = (MaskInt != 0);
					}
					else
					{
						bool MaskBool = true;
						if ((*MaskArr)[i]->TryGetBool(MaskBool))
						{
							Phrase.SlotMask[i] = MaskBool;
						}
					}
				}
			}

			const TArray<TSharedPtr<FJsonValue>>* DynArr = nullptr;
			if (Obj->TryGetArrayField(TEXT("dynamicMaskChanges"), DynArr))
			{
				for (const TSharedPtr<FJsonValue>& DynVal : *DynArr)
				{
					const TSharedPtr<FJsonObject>* DynObjPtr = nullptr;
					if (DynVal->TryGetObject(DynObjPtr) && DynObjPtr->IsValid())
					{
						FRhythmDynamicMaskChange Change;
						(*DynObjPtr)->TryGetNumberField(TEXT("atStep"), Change.AtStep);
						(*DynObjPtr)->TryGetNumberField(TEXT("slotIndex"), Change.SlotIndex);
						(*DynObjPtr)->TryGetBoolField(TEXT("visible"), Change.bVisible);
						Phrase.DynamicMaskChanges.Add(Change);
					}
				}
			}

			OutChart.Phrases.Add(Phrase);
		}
	}

	OutChart.Phrases.Sort([](const FRhythmPhrase& A, const FRhythmPhrase& B)
	{
		return A.StartBeat < B.StartBeat;
	});

	return true;
}

bool URhythmChartSubsystem::SaveChartToJson(const FString& FilePath, const FRhythmChart& Chart, FString& OutError) const
{
	TSharedRef<FJsonObject> RootObj = MakeShared<FJsonObject>();
	RootObj->SetStringField(TEXT("version"), Chart.Version);
	RootObj->SetStringField(TEXT("songId"), Chart.SongId);
	RootObj->SetStringField(TEXT("difficulty"), Chart.Difficulty == ERhythmDifficulty::Hard ? TEXT("Hard") : TEXT("Easy"));
	RootObj->SetNumberField(TEXT("stars"), Chart.Stars);
	RootObj->SetNumberField(TEXT("bpm"), Chart.Bpm);
	RootObj->SetNumberField(TEXT("firstBeatOffsetSec"), Chart.FirstBeatOffsetSec);
	RootObj->SetNumberField(TEXT("perfectWindowMs"), Chart.PerfectWindowMs);

	TArray<TSharedPtr<FJsonValue>> BpmArr;
	for (const FRhythmBpmChange& Change : Chart.BpmChanges)
	{
		TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
		Obj->SetNumberField(TEXT("beat"), Change.Beat);
		Obj->SetNumberField(TEXT("bpm"), Change.Bpm);
		BpmArr.Add(MakeShared<FJsonValueObject>(Obj));
	}
	RootObj->SetArrayField(TEXT("bpmChanges"), BpmArr);

	TArray<TSharedPtr<FJsonValue>> PhraseArr;
	for (const FRhythmPhrase& P : Chart.Phrases)
	{
		TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
		Obj->SetNumberField(TEXT("id"), P.Id);
		Obj->SetNumberField(TEXT("startBeat"), P.StartBeat);
		Obj->SetNumberField(TEXT("speedMult"), P.SpeedMult);
		Obj->SetStringField(TEXT("type"), P.Type == ERhythmPhraseType::Hold ? TEXT("Hold") : TEXT("Tap"));
		Obj->SetNumberField(TEXT("holdBeats"), P.HoldBeats);

		TArray<TSharedPtr<FJsonValue>> MaskArr;
		for (int32 i = 0; i < 6; ++i)
		{
			const bool bVis = P.SlotMask.IsValidIndex(i) ? P.SlotMask[i] : true;
			MaskArr.Add(MakeShared<FJsonValueNumber>(bVis ? 1 : 0));
		}
		Obj->SetArrayField(TEXT("slotMask"), MaskArr);

		TArray<TSharedPtr<FJsonValue>> DynArr;
		for (const FRhythmDynamicMaskChange& Dyn : P.DynamicMaskChanges)
		{
			TSharedRef<FJsonObject> DObj = MakeShared<FJsonObject>();
			DObj->SetNumberField(TEXT("atStep"), Dyn.AtStep);
			DObj->SetNumberField(TEXT("slotIndex"), Dyn.SlotIndex);
			DObj->SetBoolField(TEXT("visible"), Dyn.bVisible);
			DynArr.Add(MakeShared<FJsonValueObject>(DObj));
		}
		Obj->SetArrayField(TEXT("dynamicMaskChanges"), DynArr);

		Obj->SetStringField(TEXT("warningText"), P.WarningText);
		Obj->SetNumberField(TEXT("warningLeadBeats"), P.WarningLeadBeats);
		PhraseArr.Add(MakeShared<FJsonValueObject>(Obj));
	}
	RootObj->SetArrayField(TEXT("phrases"), PhraseArr);

	FString OutputStr;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutputStr);
	if (!FJsonSerializer::Serialize(RootObj, Writer))
	{
		OutError = TEXT("Failed to serialize chart JSON.");
		return false;
	}

	IFileManager::Get().MakeDirectory(*FPaths::GetPath(FilePath), true);
	if (!FFileHelper::SaveStringToFile(OutputStr, *FilePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		OutError = FString::Printf(TEXT("Failed to save chart file: %s"), *FilePath);
		return false;
	}
	return true;
}

UTexture2D* URhythmChartSubsystem::LoadCoverTexture(const FString& CoverFilePath)
{
	if (CoverFilePath.IsEmpty() || !FPaths::FileExists(CoverFilePath))
	{
		return nullptr;
	}

	if (TObjectPtr<UTexture2D>* Existing = CoverCache.Find(CoverFilePath))
	{
		if (IsValid(Existing->Get()))
		{
			return Existing->Get();
		}
	}

	TArray<uint8> FileData;
	if (!FFileHelper::LoadFileToArray(FileData, *CoverFilePath))
	{
		return nullptr;
	}

	IImageWrapperModule& ImageWrapperModule = FModuleManager::LoadModuleChecked<IImageWrapperModule>(FName("ImageWrapper"));
	const EImageFormat Format = ImageWrapperModule.DetectImageFormat(FileData.GetData(), FileData.Num());
	if (Format == EImageFormat::Invalid)
	{
		return nullptr;
	}

	TSharedPtr<IImageWrapper> ImageWrapper = ImageWrapperModule.CreateImageWrapper(Format);
	if (!ImageWrapper.IsValid() || !ImageWrapper->SetCompressed(FileData.GetData(), FileData.Num()))
	{
		return nullptr;
	}

	TArray<uint8> RawBGRA;
	if (!ImageWrapper->GetRaw(ERGBFormat::BGRA, 8, RawBGRA))
	{
		return nullptr;
	}

	UTexture2D* Texture = UTexture2D::CreateTransient(ImageWrapper->GetWidth(), ImageWrapper->GetHeight(), PF_B8G8R8A8);
	if (!Texture)
	{
		return nullptr;
	}

	void* TextureData = Texture->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
	FMemory::Memcpy(TextureData, RawBGRA.GetData(), RawBGRA.Num());
	Texture->GetPlatformData()->Mips[0].BulkData.Unlock();
	Texture->UpdateResource();

	CoverCache.Add(CoverFilePath, Texture);
	return Texture;
}

URhythmSaveGame* URhythmChartSubsystem::GetOrLoadSaveGame()
{
	if (CachedSaveGame && IsValid(CachedSaveGame))
	{
		return CachedSaveGame;
	}

	if (UGameplayStatics::DoesSaveGameExist(URhythmSaveGame::SlotName, URhythmSaveGame::UserIndex))
	{
		CachedSaveGame = Cast<URhythmSaveGame>(UGameplayStatics::LoadGameFromSlot(URhythmSaveGame::SlotName, URhythmSaveGame::UserIndex));
	}

	if (!CachedSaveGame)
	{
		CachedSaveGame = Cast<URhythmSaveGame>(UGameplayStatics::CreateSaveGameObject(URhythmSaveGame::StaticClass()));
	}

	return CachedSaveGame;
}

void URhythmChartSubsystem::SaveProfile()
{
	if (URhythmSaveGame* Save = GetOrLoadSaveGame())
	{
		UGameplayStatics::SaveGameToSlot(Save, URhythmSaveGame::SlotName, URhythmSaveGame::UserIndex);
	}
}

void URhythmChartSubsystem::RecordResult(const FRhythmResultSummary& Summary)
{
	URhythmSaveGame* Save = GetOrLoadSaveGame();
	if (!Save || Summary.SongId.IsEmpty())
	{
		return;
	}

	FRhythmSongRecord& Rec = Save->SongRecords.FindOrAdd(Summary.SongId);
	if (Summary.Difficulty == ERhythmDifficulty::Hard)
	{
		if (static_cast<uint8>(Summary.Rank) > static_cast<uint8>(Rec.BestHardRank))
		{
			Rec.BestHardRank = Summary.Rank;
		}
		Rec.BestHardPerfect = FMath::Max(Rec.BestHardPerfect, Summary.PerfectCount);
	}
	else
	{
		if (static_cast<uint8>(Summary.Rank) > static_cast<uint8>(Rec.BestEasyRank))
		{
			Rec.BestEasyRank = Summary.Rank;
		}
		Rec.BestEasyPerfect = FMath::Max(Rec.BestEasyPerfect, Summary.PerfectCount);
	}

	SaveProfile();
}

ERhythmRank URhythmChartSubsystem::GetBestRank(const FString& SongId, ERhythmDifficulty Difficulty) const
{
	if (!CachedSaveGame)
	{
		return ERhythmRank::None;
	}
	if (const FRhythmSongRecord* Rec = CachedSaveGame->SongRecords.Find(SongId))
	{
		return (Difficulty == ERhythmDifficulty::Hard) ? Rec->BestHardRank : Rec->BestEasyRank;
	}
	return ERhythmRank::None;
}
