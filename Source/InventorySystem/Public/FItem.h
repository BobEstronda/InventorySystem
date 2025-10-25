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
#include "ItemDefinition.h"
#include "FItem.generated.h"

class UItemInstance;

USTRUCT(BlueprintType,Blueprintable)
struct FItem
{
	GENERATED_BODY()

	FItem() : ItemDefinition(nullptr), ItemInstance(nullptr), Quantity(0)
	{
	}

	FItem(UItemDefinition* InItemDef, UItemInstance* InItemInstance, int32 InQuantity) : ItemDefinition(InItemDef), ItemInstance(InItemInstance), Quantity(InQuantity)
	{
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InventorySystem|Items")
	UItemDefinition* ItemDefinition = nullptr;

	UPROPERTY(BlueprintReadWrite, Category = "InventorySystem|Items")
	UItemInstance* ItemInstance = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "InventorySystem|Items")
	int32 Quantity = 1;

	bool AddToStack(int32& AmountToAdd);
	bool RemoveToStack(int32& AmountToRemove);

	bool CanStack() const { return ItemDefinition && Quantity < ItemDefinition->GetMaxStack(); }
	uint8 GetRemainingStackSpace() const { return ItemDefinition ? ItemDefinition->GetMaxStack() - Quantity : 0; }

	bool HasItemInstance() const { return ItemInstance != nullptr; }

	bool operator==(const FItem& Other) const
	{
		return ItemDefinition->GetItemID() == Other.ItemDefinition->GetItemID();
	}
};
