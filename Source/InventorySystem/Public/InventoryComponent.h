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

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FItem.h"
#include "GameplayTagContainer.h"
#include "InventoryComponent.generated.h"

class APickupActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCollectItemResult, const FItem&, ItemResult);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class INVENTORYSYSTEM_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, Replicated, Category = "InventorySystem|Items")
	TArray<FItem> Inventory;

	UPROPERTY(EditDefaultsOnly, Replicated, Category = "InventorySystem|Setup")
	int32 MaxSlots = 20;

	UPROPERTY(EditDefaultsOnly, Category = "InventorySystem|Setup")
	int32 MaxEquippedItems = 1;

public:
	UInventoryComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "InventorySystem|PublicAccessors")
	const TArray<FItem>& GetInventory() const { return Inventory; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "InventorySystem|PublicAccessors")
	const int32 GetMaxSlotsInInventory() const { return MaxSlots; }

	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "InventorySystem|Actions")
	virtual void ServerTryCollectItem(FItem NewItem);

	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "InventorySystem|Actions")
	virtual void ServerTryCollectItems(const TArray<FItem>& NewItems);

	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "InventorySystem|Actions")
	virtual void ServerTryCollectItemFromWorld(APickupActor* InPickupActor);

	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "InventorySystem|Actions")
	virtual void ServerConsumeItem(const FItem& InItem, const int32 Quantity);

	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "InventorySystem|Actions|States")
	virtual void ServerDropItem(const FItem& InItem);

	UFUNCTION(BlueprintCallable, Category = "InventorySystem|Actions|States")
	bool EquipItemById(const FGameplayTag& ItemId);

	UFUNCTION(BlueprintCallable, Category = "InventorySystem|Actions|States")
	bool UnequipItemById(const FGameplayTag& ItemId);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "InventorySystem|PublicAccessors")
	const TArray<int32>& GetEquippedItemIndices() const { return EquippedItemIndices; }

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "InventorySystem|PublicAccessors")
	TArray<int32> GetEquippedItems() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "InventorySystem|PublicAccessors")
	FItem& GetEquippedItemById(const FGameplayTag& ItemId);

	bool HasItemInInventory(const FItem& InItem) const;
	bool HasItemInInventory(const FGameplayTag& InId) const;
	int32 FindInventoryIndexByItemId(const FGameplayTag& ItemId, bool bOnlyEquipped = false) const;

	/*UFUNCTION(BlueprintCallable, Category = "Inventory|Client")
	virtual void ConsumeItem(const FGameplayTag ItemID, const int32 Quantity);*/

protected:
	UFUNCTION(Client, Reliable, Category = "InventorySystem|Client")
	virtual void ClientItemCollected(const FItem& InItem, const int32 IndexToItem);

	// Quantity == 0 Success, Quantity > 0 Failed, has Remaining Item
	UFUNCTION(Client, Reliable, Category = "InventorySystem|Client")
	virtual void ClientCollectItemResult(const FItem& InItem);

	UFUNCTION(Client, Reliable, Category = "InventorySystem|Client")
	virtual void ClientItemStacked(const FItem& InItem);

	UFUNCTION(/*BlueprintCallable, */ Server, Reliable /*, Category = "InventorySystem|Server"*/)
	void ServerEquipItemById(const FGameplayTag& ItemId);

	UFUNCTION(/*BlueprintCallable, */ Server, Reliable /*, Category = "InventorySystem|Server" */ )
	void ServerUnequipItemById(const FGameplayTag& ItemId);

public:
	UPROPERTY(BlueprintAssignable, BlueprintReadOnly, Category = "InventorySystem|Callbacks")
	FOnCollectItemResult OnNewItemCollected;

	UPROPERTY(BlueprintAssignable, BlueprintReadOnly, Category = "InventorySystem|Callbacks")
	FOnCollectItemResult OnItemStacked;

	// Quantity == 0 Success, Quantity > 0 Failed, has Remaining Item
	UPROPERTY(BlueprintAssignable, BlueprintReadOnly, Category = "InventorySystem|Callbacks")
	FOnCollectItemResult OnCollectItemResult;

private:
	FItem& CollectItem(FItem NewItem);
	void ConsumeItem(const FItem& InItem, const int32 Quantity);

	UPROPERTY(Transient)
	TArray<int32> EquippedItemIndices;

	bool EquipItemAtIndex(int32 Index);
	bool UnequipItemAtIndex(int32 Index);
};
