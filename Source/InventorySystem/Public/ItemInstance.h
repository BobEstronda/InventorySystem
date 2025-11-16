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
#include "UObject/NoExportTypes.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Actor.h"
#include "ItemInstance.generated.h"

//class AActor;
class UInventoryComponent;

UENUM(BlueprintType)
enum class EItemState : uint8
{
	None UMETA(DisplayName = "None"),
	Collected UMETA(DisplayName = "Collected"),
	Equipped UMETA(DisplayName = "Equipped"),
	Unequipped UMETA(DisplayName = "Unequipped"),
	Dropped UMETA(DisplayName = "Dropped")
};

USTRUCT(BlueprintType, Blueprintable)
struct FInstanceRepData
{
	GENERATED_BODY()

	FInstanceRepData() : Owner(nullptr), ItemState(EItemState::None), ItemID(FGameplayTag::EmptyTag)
	{
	}

	FInstanceRepData(AActor* NewOwner, EItemState NewItemState, FGameplayTag NewItemID) : Owner(NewOwner), ItemState(NewItemState), ItemID(NewItemID)
	{
	}

	UPROPERTY()
	TWeakObjectPtr<AActor> Owner;

	UPROPERTY()
	EItemState ItemState = EItemState::None;

	UPROPERTY()
	FGameplayTag ItemID;

	bool IsValid() const
	{
		return Owner.IsValid();
	}

};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnItemStateChanged, EItemState, OldState, EItemState, NewState);

UCLASS(Abstract, Blueprintable, BlueprintType)
class INVENTORYSYSTEM_API UItemInstance : public UObject
{
	GENERATED_BODY()

	UPROPERTY(ReplicatedUsing = "OnRep_InstanceData")
	FInstanceRepData InstanceRepData;

	UPROPERTY(EditAnywhere, Category = "InventorySystem|Setup")
	bool bCanEquipable = true;

	/*
	UPROPERTY(EditAnywhere, meta = (EditCondition = "bCanEquipable"), Category = "InventorySystem|Setup")
	bool bCanAutoEquipable = false;
	*/

	UPROPERTY(EditAnywhere, Category = "InventorySystem|Setup")
	bool bCanDropped = true;
public:
	virtual bool IsSupportedForNetworking() const override { return true; }
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginDestroy() override;

protected:
	UFUNCTION()
	virtual void OnRep_InstanceData();

	// States
	bool CanTransitionToState(EItemState NewState) const;
	void OnStateChanged(EItemState OldState, EItemState NewState);

	virtual void Collected();
	virtual void Equipped();
	virtual void Unequipped();
	virtual void Dropped();

public:
	UFUNCTION(BlueprintCallable, Category = "InventorySystem|Actions")
	void InitializeItem(FInstanceRepData& InInstanceRepData);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "InventorySystem|Actions")
	void SetItemState(EItemState InItemState);

	UPROPERTY(BlueprintAssignable, Category = "InventorySystem|Callbacks")
	FOnItemStateChanged OnItemStateChanged;

	UFUNCTION(BlueprintPure, Category = "InventorySystem|PublicAccessors")
	FORCEINLINE bool IsEquipable() const { return bCanEquipable; }

	/*
	UFUNCTION(BlueprintPure, Category = "InventorySystem|PublicAccessors")
	FORCEINLINE bool IsAutoEquipable() const { return bCanAutoEquipable; }
	*/

	UFUNCTION(BlueprintPure, Category = "InventorySystem|PublicAccessors")
	FORCEINLINE bool IsDroppable() const { return bCanDropped; }

	UFUNCTION(BlueprintPure, Category = "InventorySystem|PublicAccessors")
	FORCEINLINE EItemState GetItemState() const { return InstanceRepData.ItemState; }

	UFUNCTION(BlueprintPure, Category = "InventorySystem|PublicAccessors")
	FORCEINLINE FGameplayTag GetItemID() const { return InstanceRepData.ItemID; }

	UFUNCTION(BlueprintPure, Category = "InventorySystem|PublicAccessors")
	FORCEINLINE AActor* GetOwner() const { return InstanceRepData.Owner.Get(); }

	UFUNCTION(BlueprintPure, Category = "InventorySystem|PublicAccessors")
	bool IsValidOwner() const { return InstanceRepData.IsValid(); }

private:
	UPROPERTY(Transient)
	TWeakObjectPtr<UInventoryComponent> CachedInventoryComponent = nullptr;

	UPROPERTY(Transient)
	EItemState LastItemState = EItemState::None;
};
