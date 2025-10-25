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
#include "Engine/StreamableManager.h"
#include "ItemInstance.generated.h"

class AActor;
class UItemDefinition;
class UAnimSequenceBase;
class USkeletalMeshComponent;
class UStreamableRenderAsset;
class UMeshComponent;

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

	FInstanceRepData() : Owner(nullptr), ItemState(EItemState::None)
	{
	}

	FInstanceRepData(AActor* NewOwner, EItemState NewItemState) : Owner(NewOwner), ItemState(NewItemState)
	{
	}

	UPROPERTY()
	TWeakObjectPtr<AActor> Owner = nullptr;

	UPROPERTY()
	EItemState ItemState = EItemState::None;

	bool IsValid() const
	{
		return Owner.IsValid();
	}

};

USTRUCT(BlueprintType, Blueprintable)
struct FAttachmentInfo
{
	GENERATED_BODY()

	FAttachmentInfo() : Socket(NAME_None), Transform(FTransform::Identity)
	{
	}

	UPROPERTY(EditAnywhere)
	FName Socket;

	UPROPERTY(EditAnywhere)
	FTransform Transform;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnItemStateChanged, EItemState, OldState, EItemState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnUnequippedMontageEnded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDroppedMontageEnded);

//DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnItemInstanceStateChanged, UItemInstance*, Instance, EItemState, OldState, EItemState, NewState);

UCLASS(Abstract, Blueprintable, BlueprintType)
class INVENTORYSYSTEM_API UItemInstance : public UObject
{
	GENERATED_BODY()

	UPROPERTY(ReplicatedUsing = "OnRep_InstanceData")
	FInstanceRepData InstanceRepData;

	UPROPERTY(EditAnywhere)
	TSoftObjectPtr<UStreamableRenderAsset> ItemMesh = nullptr;

	UPROPERTY(EditAnywhere, Category = "InventorySystem|Setup")
	bool bCanEquipable = true;

	UPROPERTY(EditAnywhere, meta = (EditCondition = "bCanEquipable"), Category = "InventorySystem|Setup")
	bool bCanAutoEquipable = true;

	UPROPERTY(EditAnywhere, meta = (EditCondition = "bCanEquipable"), Category = "InventorySystem|Setup")
	FAttachmentInfo EquippedAttachmentInfo;

	UPROPERTY(EditAnywhere, meta = (EditCondition = "bCanEquipable"), Category = "InventorySystem|Setup")
	FAttachmentInfo UnequippedAttachmentInfo;

	UPROPERTY(EditAnywhere, Category = "InventorySystem|Setup")
	bool bCanDropped = true;

	UPROPERTY(EditAnywhere, Category = "InventorySystem|Setup")
	TMap<EItemState, TSoftObjectPtr<UAnimSequenceBase>> MapToAnimationsForCharacter;

	UPROPERTY(EditAnywhere, Category = "InventorySystem|Setup")
	TMap<EItemState, TSoftObjectPtr<UAnimSequenceBase>> MapToAnimationsForItem;

	UPROPERTY(EditAnywhere, Category = "InventorySystem|Setup")
	TArray<FName> TagsToSkeletalMeshComponents;

public:
	virtual bool IsSupportedForNetworking() const override { return true; }
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginDestroy() override;

protected:
	UFUNCTION()
	virtual void OnRep_InstanceData();

	// States
	/*virtual*/ bool CanTransitionToState(EItemState NewState) const;
	/*virtual*/ void OnStateChanged(EItemState OldState, EItemState NewState);

	virtual void Collected();
	virtual void Equipped();
	virtual void Unequipped();
	virtual void Dropped();
	virtual void UseItem();

	// Component Management
	void RequestLoadingItemMesh();
	/*virtual*/ void CreateItemMeshComponents();
	/*virtual*/ void CleanupMeshComponents();
	/*virtual*/ void ToggleItemAttachment();

	//virtual void UpdateComponentsVisibility();

	// Animation
	/*virtual*/ void PlayAnimationForCurrentState();
	/*virtual*/ void LoadAnimationAsync(TSoftObjectPtr<UAnimSequenceBase>& Animation, TFunction<void()> OnLoadComplete = nullptr);
	/*virtual*/ void PlayCharacterAnimation(const TSoftObjectPtr<UAnimSequenceBase>& Animation, const TArray<TWeakObjectPtr<USkeletalMeshComponent>>& OwnerMeshes);
	/*virtual*/ void PlayItemAnimation();

	// Helper Functions
	/*virtual*/ TArray<TWeakObjectPtr<USkeletalMeshComponent>>& GetOwnerSkeletalMeshes();
	/*virtual*/ bool OwnerIsLocallyControlled() const;

	// Callbacks
	UFUNCTION()
	virtual void OnMontageStartedCallback(UAnimMontage* Montage);
	UFUNCTION()
	virtual void OnMontageEndedCallback(UAnimMontage* Montage, bool bInterrupted);
	UFUNCTION()
	virtual void OnItemMeshLoaded();

public:
	UFUNCTION(BlueprintCallable, Category = "InventorySystem|Actions")
	void InitializeItem(FInstanceRepData& InInstanceRepData);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "InventorySystem|Actions")
	void SetItemState(EItemState InItemState);

	UPROPERTY(BlueprintAssignable, Category = "InventorySystem|Callbacks")
	FOnItemStateChanged OnItemStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "InventorySystem|Callbacks")
	FOnUnequippedMontageEnded OnUnequippedMontageEnded;

	UPROPERTY(BlueprintAssignable, Category = "InventorySystem|Callbacks")
	FOnDroppedMontageEnded OnDroppedMontageEnded;

	//UPROPERTY(BlueprintAssignable)
	//FOnItemInstanceStateChanged OnInstanceStateChanged;

	UFUNCTION(BlueprintPure, Category = "InventorySystem|PublicAccessors")
	FORCEINLINE bool IsEquipable() const { return bCanEquipable; }

	UFUNCTION(BlueprintPure, Category = "InventorySystem|PublicAccessors")
	FORCEINLINE bool IsAutoEquipable() const { return bCanAutoEquipable; }

	UFUNCTION(BlueprintPure, Category = "InventorySystem|PublicAccessors")
	FORCEINLINE bool IsDroppable() const { return bCanDropped; }

	UFUNCTION(BlueprintPure, Category = "InventorySystem|PublicAccessors")
	FORCEINLINE EItemState GetItemState() const { return InstanceRepData.ItemState; }

	UFUNCTION(BlueprintPure, Category = "InventorySystem|PublicAccessors")
	FORCEINLINE AActor* GetOwner() const { return InstanceRepData.Owner.Get(); }

	UFUNCTION(BlueprintPure, Category = "InventorySystem|PublicAccessors")
	bool IsValidOwner() const { return InstanceRepData.IsValid(); }

private:
	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<USkeletalMeshComponent>> CachedOwnerSkeletalMeshComponents;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<UMeshComponent>> CachedItemMeshComponents;

	UPROPERTY(Transient)
	EItemState LastItemState = EItemState::None;

	UPROPERTY(Transient)
	bool bIsInitialized = false;

	UPROPERTY(Transient)
	bool bIsLoadingMesh = false;

	UPROPERTY(Transient)
	bool bIsUsingSkeletalMesh = false;

	TSharedPtr<FStreamableHandle> MeshLoadHandle;
	TArray<TSharedPtr<FStreamableHandle>> AnimationLoadHandles;

	void CleanupThisInstance();
};
