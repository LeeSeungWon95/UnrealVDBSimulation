// Fill out your copyright notice in the Description page of Project Settings.


#include "PointCloudVisActor.h"
#include "NiagaraComponent.h"
#include "PointCloudSimManager.h"
#include "NiagaraSystem.h"


APointCloudVisActor::APointCloudVisActor()
{
	NiagaraComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("NiagaraComp"));
	SetRootComponent(NiagaraComp);
}

void APointCloudVisActor::BeginPlay()
{
	Super::BeginPlay();
	
	if (NiagaraSystem)
	{
		NiagaraComp->SetAsset(NiagaraSystem);
		NiagaraComp->Activate();
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UPointCloudSimManager* Mgr = GI->GetSubsystem<UPointCloudSimManager>())
		{
			Mgr->AttachNiagara(NiagaraComp);

			if (!CsvPath.IsEmpty())
			{
				if (Mgr->InitializeFromCsv(CsvPath, bAsyncLoad))
				{
					if (!bAsyncLoad)
					{
						Mgr->Simulation();
					}
				}
			}
		}
	}
}


