// Copyright 2025 Alessandro Cristoffer

// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at

// http://www.apache.org/licenses/LICENSE-2.0

// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.


#include "ItemInstance.h"

#include "Net/UnrealNetwork.h"
#include "GameFramework/Character.h"

#include "InventoryComponent.h"

void UItemInstance::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UItemInstance, InstanceRepData, COND_None, REPNOTIFY_OnChanged)
}

void UItemInstance::BeginDestroy()
{
	Super::BeginDestroy();
}

void UItemInstance::OnRep_InstanceData()
{
	
	OnStateChanged(LastItemState, GetItemState());
}

bool UItemInstance::CanTransitionToState(EItemState NewState) const
{
	const EItemState CurrentState = GetItemState();

	switch (NewState)
	{
	case EItemState::None:
		return false;

	case EItemState::Collected:
		return true;

	case EItemState::Equipped:
		return IsEquipable() && (CurrentState == EItemState::Collected || CurrentState == EItemState::Unequipped);

	case EItemState::Unequipped:
		return IsEquipable() && (CurrentState == EItemState::Equipped || CurrentState == EItemState::Collected);

	case EItemState::Dropped:
		return IsDroppable() && CurrentState != EItemState::None;

	default:
		return false;
	}
}

void UItemInstance::OnStateChanged(EItemState OldState, EItemState NewState)
{
	//if (OldState == NewState) { return; }

	LastItemState = OldState;

	switch (NewState)
	{
	case EItemState::Collected:
		Collected();
		break;
	case EItemState::Equipped:
		Equipped();
		break;
	case EItemState::Unequipped:
		Unequipped();
		break;
	case EItemState::Dropped:
		Dropped();
		break;
	default:
		break;
	}

	OnItemStateChanged.Broadcast(OldState, NewState);

}

void UItemInstance::Collected()
{
	CachedInventoryComponent = GetOwner()->GetComponentByClass<UInventoryComponent>();

	/*
	if (IsAutoEquipable())
	{
		ACharacter* OwnerChar = Cast<ACharacter>(GetOwner());
		if (OwnerChar && OwnerChar->IsLocallyControlled())
		{
			CachedInventoryComponent->EquipItemById(InstanceRepData.ItemID);
		}
	}
	*/
}

void UItemInstance::Equipped()
{
	//UE_LOG(LogTemp, Warning, TEXT("EQUIP"));
	//if (GetOwner() && !GetOwner()->HasAuthority())
	//{
	//	UE_LOG(LogTemp, Warning, TEXT("EQUIP. Item: %s"),*GetName());
	//	return;
	//}
}

void UItemInstance::Unequipped()
{
	//if (GetOwner() && !GetOwner()->HasAuthority())
	//{
	//	UE_LOG(LogTemp, Warning, TEXT("Unequipped"));
	//	return;
	//}
}

void UItemInstance::Dropped()
{
}

void UItemInstance::InitializeItem(FInstanceRepData& InInstanceRepData)
{
	InstanceRepData = InInstanceRepData;
	OnStateChanged(EItemState::None, InstanceRepData.ItemState);
}

void UItemInstance::SetItemState(EItemState InItemState)
{
	if (GetOwner() && !GetOwner()->HasAuthority())
	{
		UE_LOG(LogTemp, Warning, TEXT("SetItemState called on non-authority. Item: %s"), *GetName());
		return;
	}

	if (!CanTransitionToState(InItemState))
	{
		UE_LOG(LogTemp, Warning, TEXT("Invalid state transition from %s to %s for item %s"),*UEnum::GetValueAsString(GetItemState()),*UEnum::GetValueAsString(InItemState),*GetName());
		return;
	}

	const EItemState OldState = GetItemState();
	InstanceRepData.ItemState = InItemState;

	OnStateChanged(OldState, InItemState);
}
