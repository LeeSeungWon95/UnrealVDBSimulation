// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PointCloudVisActor.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;

UCLASS()
class FIRSTUNREAL_API APointCloudVisActor : public AActor
{
	GENERATED_BODY()
	
public:	
	APointCloudVisActor();

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UNiagaraComponent> NiagaraComp;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UNiagaraSystem> NiagaraSystem;

	UPROPERTY(EditAnywhere)
	FString CsvPath;

	UPROPERTY(EditAnywhere)
	bool bAsyncLoad = true;
};
