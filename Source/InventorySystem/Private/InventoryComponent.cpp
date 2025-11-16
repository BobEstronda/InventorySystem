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


#include "InventoryComponent.h"
#include "ItemInstance.h"
#include "PickupActor.h"

#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"

UInventoryComponent::UInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	SetIsReplicatedByDefault(true);
	bReplicateUsingRegisteredSubObjectList = true;
}

void UInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(UInventoryComponent, Inventory, COND_OwnerOnly)
	DOREPLIFETIME_CONDITION(UInventoryComponent, MaxSlots, COND_OwnerOnly)
	DOREPLIFETIME_CONDITION(UInventoryComponent, EquippedItemIndices, COND_OwnerOnly)
}

void UInventoryComponent::ServerTryCollectItems_Implementation(const TArray<FItem>& NewItems)
{
	FItem* LastItem = nullptr;
	for (FItem NewItem : NewItems)
	{
		if (!NewItem.ItemDefinition)
		{
			continue;
		}

		LastItem = &CollectItem(NewItem);
	}

	OnLastItemCollectInBundle.Broadcast(*LastItem);
	ClientLastItemCollectResult(*LastItem);
}

void UInventoryComponent::ServerDropItem_Implementation(const FItem& InItem)
{
	if (!InItem.ItemDefinition) return;

	if (!Inventory.Contains(InItem)) return;

	if (!InItem.ItemDefinition->GetPickupActorClass()) return;

	FTransform SpawnTransform;
	FVector Loc = GetOwner()->GetActorLocation() + (GetOwner()->GetActorForwardVector() * 50);
	SpawnTransform.SetLocation(Loc);
	SpawnTransform.SetRotation(GetOwner()->GetActorRotation().Quaternion());
	APawn* SpawnInstigator = Cast<APawn>(GetOwner());
	//APickupActor* PickupActor = GetWorld()->SpawnActor<APickupActor>(InItem.ItemDefinition->GetPickupActorClass(), SpawnTransform);
	APickupActor* PickupActor = GetWorld()->SpawnActorDeferred<APickupActor>(InItem.ItemDefinition->GetPickupActorClass(), SpawnTransform, nullptr, SpawnInstigator, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (PickupActor)
	{
		PickupActor->Item = InItem;

		if (PickupActor->Item.HasItemInstance())
		{
			RemoveReplicatedSubObject(InItem.ItemInstance);

			PickupActor->AddReplicatedSubObject(PickupActor->Item.ItemInstance);

			/*if (PickupActor->Item.ItemInstance->GetItemState() == EItemState::Equipped)
			{
				PickupActor->Item.ItemInstance->SetItemState(EItemState::Dropped);
			}*/
			PickupActor->Item.ItemInstance->SetItemState(EItemState::Dropped);
		}

		UGameplayStatics::FinishSpawningActor(PickupActor, SpawnTransform);
	}

	ServerConsumeItem(InItem, InItem.Quantity);
}

bool UInventoryComponent::HasItemInInventory(const FItem& InItem) const
{
	return Inventory.Contains(InItem);
}

bool UInventoryComponent::HasItemInInventory(const FGameplayTag& InId) const
{
	for (const FItem& Item : Inventory)
	{
		if (Item.ItemDefinition->GetItemID() == InId)
		{
			return true;
		}
	}

	return false;
}

void UInventoryComponent::ServerEquipItemById_Implementation(const FGameplayTag& ItemId)
{
	EquipItemById(ItemId);
}

void UInventoryComponent::ServerTryCollectItemFromWorld_Implementation(APickupActor* InPickupActor)
{
	if (!InPickupActor) return;

	InPickupActor->SetOwner(GetOwner());

	const FItem& NewItem = CollectItem(InPickupActor->Item);

	if (NewItem.Quantity == 0)
	{
		InPickupActor->Destroy();
	}
	else
	{
		InPickupActor->Item = NewItem;
		InPickupActor->SetOwner(nullptr);
	}
}

void UInventoryComponent::ServerUnequipItemById_Implementation(const FGameplayTag& ItemId)
{
	UnequipItemById(ItemId);
}

FItem& UInventoryComponent::CollectItem(FItem& NewItem)
{
	int32 RemainingStack = NewItem.Quantity;

	for (FItem& ItemData : Inventory)
	{
		if (ItemData == NewItem)
		{
			if (ItemData.AddToStack(RemainingStack))
			{
				
				NewItem.Quantity = RemainingStack;
				ClientItemStacked(ItemData);
				ClientCollectItemResult(NewItem);
				return NewItem;
			}
		}
	}

	while (RemainingStack > 0 && Inventory.Num() < MaxSlots)
	{
		if (NewItem.ItemDefinition->CanUseCustomCondition())
		{
			const bool bCanCollectItem = NewItem.ItemDefinition->CanCollectItem(GetOwner());
			if (!bCanCollectItem)
			{
				return NewItem;
			}
		}

		UItemInstance* NewItemInstance = nullptr;

		if (!NewItem.HasItemInstance())
		{
			if (NewItem.ItemDefinition->GetItemInstanceClass())
			{
				NewItemInstance = NewObject<UItemInstance>(this, NewItem.ItemDefinition->GetItemInstanceClass());
			}
		}
		else
		{
			NewItemInstance = NewItem.ItemInstance;
		}
		if (NewItemInstance)
		{
			FInstanceRepData IntanceRepData = FInstanceRepData(GetOwner(), EItemState::Collected, NewItem.ItemDefinition->GetItemID());
			AddReplicatedSubObject(NewItemInstance);
			NewItemInstance->InitializeItem(IntanceRepData);
		}

		const int32 ValueToAdd = FMath::Min(NewItem.ItemDefinition->GetMaxStack(), RemainingStack);
		const int32 IndexForNewItem = Inventory.Emplace(NewItem.ItemDefinition, NewItemInstance, ValueToAdd);
		RemainingStack -= ValueToAdd;

		ClientItemCollected(Inventory[IndexForNewItem], IndexForNewItem);
	}

	NewItem.Quantity = RemainingStack;
	ClientCollectItemResult(NewItem);

	return NewItem;
}

void UInventoryComponent::ConsumeItem(const FItem& InItem, const int32 Quantity)
{
	if (!Inventory.Contains(InItem)) return;

	
	int32 Remaining = Quantity;
	TArray<UItemInstance*> Instances;

	for (int32 i = Inventory.Num() - 1; i >= 0; --i)
	{
		FItem& ConsumeItem = Inventory[i];
		if (ConsumeItem == InItem)
		{
			if (ConsumeItem.Quantity > Remaining)
			{
				ConsumeItem.Quantity -= Remaining;
				Instances.Add(ConsumeItem.ItemInstance);
				break;
			}

			Remaining -= ConsumeItem.Quantity;
			Instances.Add(ConsumeItem.ItemInstance);
			Inventory.RemoveAt(i);

			if (Remaining == 0) break;
		}
	}

	for (UItemInstance* Instance : Instances)
	{
		if (Instance)
		{
			RemoveReplicatedSubObject(Instance);
		}
	}

	Instances.Empty();
}

bool UInventoryComponent::EquipItemAtIndex(int32 Index)
{
	if (EquippedItemIndices.Contains(Index))
	{
		return false;
	}

	FItem& Item = Inventory[Index];
	Item.ItemInstance->SetItemState(EItemState::Equipped);
	EquippedItemIndices.AddUnique(Index);

	//if (!Inventory.IsValidIndex(Index)) return false;
	//if (!Item.HasItemInstance()) return false;
	//if (!Item.ItemInstance->IsEquipable()) return false;
	//if (EquippedItemIndices.Contains(Index)) return true;

	return true;
}

bool UInventoryComponent::UnequipItemAtIndex(int32 Index)
{
	if (!EquippedItemIndices.Contains(Index))
	{
		return false;
	}

	FItem& Item = Inventory[Index];
	Item.ItemInstance->SetItemState(EItemState::Unequipped);
	EquippedItemIndices.Remove(Index);

	//if (!Inventory.IsValidIndex(Index)) return false;
	//if (!Item.HasItemInstance()) return false;
	//   (!EquippedItemIndices.Contains(Index)) return true;

	return true;
}

/*
void UInventoryComponent::OnRep_Equipped()
{
	FItem& Item = Inventory[EquippedItemIndices[0]];
	if (Item.ItemInstance)
	{
		Item.ItemInstance->SetItemState(EItemState::Equipped);
	}
}
*/

int32 UInventoryComponent::FindInventoryIndexByItemId(const FGameplayTag& ItemId, bool bOnlyEquipped) const
{
	for (int32 i = 0; i < Inventory.Num(); ++i)
	{
		const FItem& Item = Inventory[i];
		if (Item.ItemDefinition && Item.ItemDefinition->GetItemID() == ItemId)
		{
			if (bOnlyEquipped)
			{
				if (EquippedItemIndices.Contains(i))
				{
					return i;
				}
			}
			else
			{
				return i;
			}
		}
	}
	return INDEX_NONE;
}

void UInventoryComponent::ClientLastItemCollectResult_Implementation(const FItem& InItem)
{
	//OnCollectItemsResult.Broadcast(InItems);
	OnLastItemCollectInBundle.Broadcast(InItem);
}

void UInventoryComponent::ClientItemCollected_Implementation(const FItem& InItem, const int32 IndexToItem)
{
	OnNewItemCollected.Broadcast(InItem);

	if (InItem.HasItemInstance() && InItem.ItemInstance->GetItemState() == EItemState::Equipped)
	{
		EquippedItemIndices.AddUnique(IndexToItem);
	}
}

void UInventoryComponent::ClientItemStacked_Implementation(const FItem& InItem)
{
	OnItemStacked.Broadcast(InItem);
}

void UInventoryComponent::ClientCollectItemResult_Implementation(const FItem& InItem)
{
	OnCollectItemResult.Broadcast(InItem);
}

void UInventoryComponent::ServerConsumeItem_Implementation(const FItem& InItem, const int32 Quantity)
{
	ConsumeItem(InItem, Quantity);
}

void UInventoryComponent::ServerTryCollectItem_Implementation(FItem NewItem)
{
	CollectItem(NewItem);
}

bool UInventoryComponent::EquipItemById(const FGameplayTag& ItemId)
{
	int32 Index = FindInventoryIndexByItemId(ItemId, false);
	if (Index == INDEX_NONE)
	{
		return false;
	}

	if (!GetOwner()->HasAuthority())
	{
		ServerEquipItemById(ItemId);
	}

	FItem& Item = Inventory[Index];
	if (Item.HasItemInstance() && Item.ItemInstance->IsEquipable())
	{
		//EquippedItemIndices.AddUnique(Index);

		return EquipItemAtIndex(Index);
	}

	return false;
}

bool UInventoryComponent::UnequipItemById(const FGameplayTag& ItemId)
{
	int32 Index = FindInventoryIndexByItemId(ItemId, false);
	if (Index == INDEX_NONE)
	{
		return false;
	}

	if (!GetOwner()->HasAuthority())
	{
		ServerUnequipItemById(ItemId);
	}

	//int32 Index = FindInventoryIndexByItemId(ItemId, false);

	FItem& Item = Inventory[Index];
	if (Item.HasItemInstance() && Item.ItemInstance->IsEquipable())
	{
		//EquippedItemIndices.Remove(Index);

		return UnequipItemAtIndex(Index);
	}

	return false;
}

TArray<int32> UInventoryComponent::GetEquippedItems() const
{
	return EquippedItemIndices;
}

FItem& UInventoryComponent::GetEquippedItemById(const FGameplayTag& ItemId)
{
	const int32 Index = FindInventoryIndexByItemId(ItemId, true);
	return Inventory[Index];
}

/*
void UInventoryComponent::OnRep_Inventory()
{
}
*/