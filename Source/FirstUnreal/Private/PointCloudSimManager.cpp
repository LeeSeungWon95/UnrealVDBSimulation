// Fill out your copyright notice in the Description page of Project Settings.


#include "PointCloudSimManager.h"
#include "NiagaraComponent.h"
#include "NiagaraDataInterfaceArrayFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"

#include <fstream>
#include <string>

void UPointCloudSimManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UE_LOG(LogTemp, Warning, TEXT("UPointCloudManager Initialized!"));
}

void UPointCloudSimManager::AttachNiagara(UNiagaraComponent* InComp)
{
	NiagaraComp = InComp;	
}

bool UPointCloudSimManager::InitializeFromCsv(const FString& FilePath, bool bAsync)
{
	if (bAsync)
	{
		Async(EAsyncExecution::ThreadPool, [this, FilePath]()
			{
				const bool bOk = LoadCsv_Sync(FilePath);
				if (bOk)
				{
					ComputeStatsAndBounds();
					AsyncTask(ENamedThreads::GameThread, [this]()
						{
							Simulation();
						});
				}
			});
		return true;
	}
	else
	{
		const bool bOk = LoadCsv_Sync(FilePath);
		if (bOk) { ComputeStatsAndBounds(); }
		return bOk;
	}
}

void UPointCloudSimManager::InitializeFromMemory(const TArray<FVector>& InPos, const TArray<float>& InVal, const TArray<float>& InVol)
{
	Positions = InPos;
	Values = InVal;
	Volumes = InVol;
	ComputeStatsAndBounds();
}

void UPointCloudSimManager::SetSizeScale(float InSizeScale)
{
	SizeScale = InSizeScale;
}

void UPointCloudSimManager::SetLegendRange(float InMin, float InMax)
{
	bHasManualLegend = true;
	Stats.MinValue = InMin;
	Stats.MaxValue = InMax;
}

void UPointCloudSimManager::Simulation()
{
	if (!NiagaraComp.IsValid()) return;
	PushToNiagara_Internal();
	NiagaraComp->ReinitializeSystem();
}

FPointCloudStats UPointCloudSimManager::GetPointCloudStats() const
{
	return Stats;
}

void UPointCloudSimManager::ComputeStatsAndBounds()
{
	Stats.Count = Positions.Num();
	if (Stats.Count == 0)
	{
		Stats.MinValue = 0.f;
		Stats.MaxValue = 1.f;
		return;
	}

	FVector MinP(FLT_MAX), MaxP(-FLT_MAX);
	float MinV = FLT_MAX, MaxV = -FLT_MAX;

	for (int32 i = 0; i < Stats.Count; ++i)
	{
		const FVector& P = Positions[i];

		MinP.X = FMath::Min(MinP.X, P.X);
		MinP.Y = FMath::Min(MinP.Y, P.Y);
		MinP.Z = FMath::Min(MinP.Z, P.Z);

		MaxP.X = FMath::Max(MaxP.X, P.X);
		MaxP.Y = FMath::Max(MaxP.Y, P.Y);
		MaxP.Z = FMath::Max(MaxP.Z, P.Z);

		const float Val = Values.IsValidIndex(i) ? Values[i] : 0.f;
		MinV = FMath::Min(MinV, Val);
		MaxV = FMath::Max(MaxV, Val);
	}

	Stats.MinPos = MinP;
	Stats.MaxPos = MaxP;

	if (!bHasManualLegend)
	{
		Stats.MinValue = (MinV == FLT_MAX ? 0.f : MinV);
		Stats.MaxValue = (MaxV == -FLT_MAX ? 1.f : MaxV);
		if (FMath::IsNearlyEqual(Stats.MinValue, Stats.MaxValue))
		{
			Stats.MaxValue = Stats.MinValue + 1.f;
		}
	}
}

void UPointCloudSimManager::PushToNiagara_Internal()
{
	if (!NiagaraComp.IsValid())
		return;
	using NArrayLib = UNiagaraDataInterfaceArrayFunctionLibrary;
	NArrayLib::SetNiagaraArrayPosition(NiagaraComp.Get(), TEXT("Positions"), Positions);
	NArrayLib::SetNiagaraArrayFloat(NiagaraComp.Get(), TEXT("Values"), Values);
	if (Volumes.Num() == Positions.Num())
	{
		NArrayLib::SetNiagaraArrayFloat(NiagaraComp.Get(), TEXT("CellVolumes"), Volumes);
	}

	NiagaraComp->SetVariableFloat(TEXT("MinValue"), Stats.MinValue);
	NiagaraComp->SetVariableFloat(TEXT("MaxValue"), Stats.MaxValue);
	NiagaraComp->SetVariableFloat(TEXT("SizeScale"), SizeScale);

	NiagaraComp->SetVariableVec3(TEXT("BoundsMin"), Stats.MinPos);
	NiagaraComp->SetVariableVec3(TEXT("BoundsMax"), Stats.MaxPos);
}

static inline void StripBOM(std::string& s)
{
	if (s.size() >= 3 && (unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF)
		s.erase(0, 3);
}

static inline void TokenizeCsvLine(std::string& line, TArray<FString>& out)
{
	out.Reset();
	std::string cur;
	cur.reserve(128);
	bool inQ = false;

	for (size_t i = 0; i < line.size(); ++i)
	{
		char c = line[i];
		if (c == '"')
		{
			if (inQ && i + 1 < line.size() && line[i + 1] == '"')
			{
				cur.push_back('"');
				++i;
			}
			else
			{
				inQ = !inQ;
			}
		}
		else if (c == ',' && !inQ)
		{
			out.Add(FString(UTF8_TO_TCHAR(cur.c_str())));
			cur.clear();
		}
		else
		{
			cur.push_back(c);
		}
	}
	out.Add(FString(UTF8_TO_TCHAR(cur.c_str())));
}

bool UPointCloudSimManager::LoadCsv_Sync(const FString& FilePath)
{
	/*FString All;
	if (!FFileHelper::LoadFileToString(All, *FilePath)) return false;

	TArray<FString> Lines;
	All.ParseIntoArrayLines(Lines, true);

	if (Lines.Num() <= 1) return false;

	TMap<FString, int32> Col;
	{
		TArray<FString> H;
		Lines[0].ParseIntoArray(H, TEXT(","), true);
		for (int32 i = 0; i < H.Num(); ++i)
		{
			Col.Add(H[i].TrimStartAndEnd(), i);
		}
	}

	auto idx = [&](const TCHAR* Key) -> int32
		{
			return Col.Contains(Key) ? Col[Key] : -1;
		};
	const int32 PMV	= idx(TEXT("PMV"));
	const int32 Xc = idx(TEXT("Points:0"));
	const int32 Yc = idx(TEXT("Points:1"));
	const int32 Zc = idx(TEXT("Points:2"));
	const int32 VolC = idx(TEXT("CellVolume(§©)"));

	Positions.Reset();
	Values.Reset();
	Volumes.Reset();

	Positions.Reserve(Lines.Num() - 1);
	Values.Reserve(Lines.Num() - 1);
	if (VolC >= 0)
	{
		Volumes.Reserve(Lines.Num() - 1);
	}

	for (int32 li = 1; li < Lines.Num(); ++li)
	{
		TArray<FString> Toks;
		Lines[li].ParseIntoArray(Toks, TEXT(","), true);
		if (Toks.Num() == 0) continue;

		auto F = [&](int32 c) -> float
			{
				return (c >= 0 && Toks.Num()) ? FCString::Atof(*Toks[c]) : 0.f;
			};

		FVector3f P(F(Xc), F(Yc), F(Zc));
		float V = F(PMV);
		Positions.Add(P);
		Values.Add(V);
		if (VolC >= 0)
			Volumes.Add(F(VolC));
	}
	return true;*/

	Positions.Reset(); Values.Reset(); Volumes.Reset();

	const FString Path = FPaths::Combine(FPlatformMisc::ProjectDir(), FilePath);

	std::ifstream ifs(TCHAR_TO_UTF8(*Path));
	if (!ifs.is_open()) return false;

	std::string line;
	if (!std::getline(ifs, line)) return false;
	StripBOM(line);

	TArray<FString> header;
	TokenizeCsvLine(line, header);
	if (header.Num() == 0) return false;

	TMap<FString, int32> Col;
	for (int32 i = 0; i < header.Num(); ++i)
	{
		Col.Add(header[i].TrimStartAndEnd(), i);
	}
	auto idx = [&](const TCHAR* Key) -> int32
		{
			if (const int32* p = Col.Find(Key))
				return *p;
			return -1;
		};

	const int32 PMV = idx(TEXT("PMV"));
	const int32 Xc = idx(TEXT("Points:0"));
	const int32 Yc = idx(TEXT("Points:1"));
	const int32 Zc = idx(TEXT("Points:2"));
	const int32 VolC = idx(TEXT("CellVolume(§©)"));

	TArray<FString> toks;
	toks.Reserve(16);

	while (std::getline(ifs, line))
	{
		if (line.empty())
			continue;

		TokenizeCsvLine(line, toks);
		if (toks.Num() == 0)
			continue;

		auto F = [&](int32 c) -> float
			{
				return (c >= 0 && c < toks.Num()) ? FCString::Atof(*toks[c]) : 0.f;
			};

		const FVector P(F(Xc), F(Yc), F(Zc));
		const float V = F(PMV);
		Positions.Add(P);
		Values.Add(V);
		if (VolC >= 0)
			Volumes.Add(F(VolC));
	}
	return true;
}
