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
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "ItemDefinition.generated.h"

class UItemInstance;
class AActor;

UCLASS(Blueprintable,BlueprintType)
class INVENTORYSYSTEM_API UItemDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
	/*
	UPROPERTY(EditAnywhere)
	FText DisplayName;
	*/

	UPROPERTY(EditAnywhere, Category = "InventorySystem|Setup")
	FGameplayTag ItemID;

	UPROPERTY(EditAnywhere, Category = "InventorySystem|Setup")
	int32 MaxStack = 1;

	UPROPERTY(EditAnywhere, Category = "InventorySystem|Setup")
	TSoftClassPtr<UItemInstance> ItemInstance = nullptr;

	UPROPERTY(EditAnywhere, Category = "InventorySystem|Setup")
	TSoftClassPtr<AActor> PickupActor = nullptr;

	// If true, use the function CanCollectItem for adicional condition
	UPROPERTY(EditAnywhere, Category = "InventorySystem|Setup")
	bool bUseCustomConditionToCollectItem = false;

public:
	/*
	UFUNCTION(BlueprintPure)
	FORCEINLINE FText GetDisplayName() const { return DisplayName; }
	*/

	UFUNCTION(BlueprintPure, Category = "InventorySystem|PublicAccessors")
	FORCEINLINE FGameplayTag GetItemID() const { return ItemID; }

	UFUNCTION(BlueprintPure, Category = "InventorySystem|PublicAccessors")
	FORCEINLINE int32 GetMaxStack() const { return MaxStack; }

	UFUNCTION(BlueprintPure, Category = "InventorySystem|PublicAccessors")
	TSubclassOf<UItemInstance> GetItemInstanceClass() const;

	UFUNCTION(BlueprintPure, Category = "InventorySystem|PublicAccessors")
	TSubclassOf<AActor> GetPickupActorClass() const;

	UFUNCTION(BlueprintPure, Category = "InventorySystem|PublicAccessors")
	FORCEINLINE bool CanUseCustomCondition() const { return bUseCustomConditionToCollectItem; }

	UFUNCTION(BlueprintNativeEvent, BlueprintPure, Category = "InventorySystem|PublicAccessors")
	bool CanCollectItem(AActor* PossibleOwner) const;
	virtual bool CanCollectItem_Implementation(AActor* PossibleOwner) const { return false; }
};
