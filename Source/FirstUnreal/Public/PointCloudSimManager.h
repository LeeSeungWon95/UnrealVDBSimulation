// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PointCloudSimManager.generated.h"

class UNiagaraComponent;
USTRUCT(BlueprintType)
struct FPointCloudStats
{
	GENERATED_BODY()
	int32 Count = 0;
	FVector MinPos = FVector::ZeroVector;
	FVector MaxPos = FVector::ZeroVector;
	float MinValue = 0.f;
	float MaxValue = 0.f;
};

/**
 * 
 */
UCLASS()
class FIRSTUNREAL_API UPointCloudSimManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	void AttachNiagara(UNiagaraComponent* InComp);

	bool InitializeFromCsv(const FString& FilePath, bool bAsync = true);

	void InitializeFromMemory(const TArray<FVector>& InPos, const TArray<float>& InVal, const TArray<float>& InVol);

	void SetSizeScale(float InSizeScale);

	void SetLegendRange(float InMin, float InMax);

	void Simulation();

	FPointCloudStats GetPointCloudStats() const;

private:
	TArray<FVector> Positions;
	TArray<float> Values;
	TArray<float> Volumes;

	FPointCloudStats Stats;
	float SizeScale = 50.f;
	bool bHasManualLegend = false;

	TWeakObjectPtr<UNiagaraComponent> NiagaraComp;

	void ComputeStatsAndBounds();
	void PushToNiagara_Internal();
	bool LoadCsv_Sync(const FString& FilePath);
	
};
