// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/TestCharacter.h"

ATestCharacter::ATestCharacter()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ATestCharacter::BeginPlay()
{
	Super::BeginPlay();
	
}

void ATestCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

void ATestCharacter::Move(const FInputActionValue& InputActionValue)
{

}

