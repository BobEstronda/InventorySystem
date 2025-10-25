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
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Engine/StreamableManager.h"
#include "Engine/AssetManager.h"

void UItemInstance::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UItemInstance, InstanceRepData, COND_None, REPNOTIFY_OnChanged)
}

void UItemInstance::BeginDestroy()
{
	/*CleanupMeshComponents();

	if (MeshLoadHandle.IsValid())
	{
		MeshLoadHandle->CancelHandle();
		MeshLoadHandle.Reset();
	}

	for (TSharedPtr<FStreamableHandle>& Handle : AnimationLoadHandles)
	{
		if (Handle.IsValid())
		{
			Handle->CancelHandle();
		}
	}
	AnimationLoadHandles.Empty();

	TArray<TWeakObjectPtr<USkeletalMeshComponent>>& OwnerMeshes = GetOwnerSkeletalMeshes();
	for (const TWeakObjectPtr<USkeletalMeshComponent>& SkelMeshComp : OwnerMeshes)
	{
		if (SkelMeshComp.IsValid() && SkelMeshComp->GetAnimInstance())
		{
			SkelMeshComp->GetAnimInstance()->OnMontageStarted.RemoveAll(this);
			SkelMeshComp->GetAnimInstance()->OnMontageEnded.RemoveAll(this);
		}
	}
	CachedOwnerSkeletalMeshComponents.Empty();*/

	CleanupThisInstance();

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
	if (OldState == NewState) { return; }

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
	/*
	if (!ItemMesh.IsNull() && !ItemMesh.IsValid() && !bIsLoadingMesh)
	{
		bIsLoadingMesh = true;

		UAssetManager& AssetManager = UAssetManager::Get();
		MeshLoadHandle = AssetManager.GetStreamableManager().RequestAsyncLoad(ItemMesh.ToSoftObjectPath(),FStreamableDelegate::CreateUObject(this, &UItemInstance::OnItemMeshLoaded));
	}
	else if (ItemMesh.IsValid())
	{
		CreateItemMeshComponents();
	}
	*/
}

void UItemInstance::Equipped()
{
	UE_LOG(LogTemp, Log, TEXT("[%s] Equipped() called | HasMesh: %d | MeshValid: %d | ComponentsEmpty: %d"),
		*GetName(),
		!ItemMesh.IsNull(),
		ItemMesh.IsValid(),
		CachedItemMeshComponents.IsEmpty());

	if (!ItemMesh.IsNull() && !ItemMesh.IsValid())
	{
		RequestLoadingItemMesh();
		return;
	}

	if (CachedItemMeshComponents.IsEmpty())
	{
		CreateItemMeshComponents();
	}

	PlayAnimationForCurrentState();
	ToggleItemAttachment();

	//ToggleItemAttachment();

	//if (!IsEquipable()) { return; }

	//ToggleItemAttachment();

	//UpdateComponentsVisibility();
}

void UItemInstance::Unequipped()
{
	//if (!IsEquipable()) { return; }

	//CleanupMeshComponents();

	//ToggleItemAttachment();
	//UpdateComponentsVisibility();

	PlayAnimationForCurrentState();
}

void UItemInstance::Dropped()
{
	//if (!IsDroppable()) { return; }

	if(LastItemState == EItemState::Equipped) 
	{
		PlayAnimationForCurrentState();
	}
}

void UItemInstance::UseItem()
{
	if (IsEquipable() && GetItemState() != EItemState::Equipped) return;

	PlayAnimationForCurrentState();
}

void UItemInstance::RequestLoadingItemMesh()
{
	if (!ItemMesh.IsNull() && !ItemMesh.IsValid() && !bIsLoadingMesh)
	{
		bIsLoadingMesh = true;

		UAssetManager& AssetManager = UAssetManager::Get();
		MeshLoadHandle = AssetManager.GetStreamableManager().RequestAsyncLoad(ItemMesh.ToSoftObjectPath(), FStreamableDelegate::CreateUObject(this, &UItemInstance::OnItemMeshLoaded));
	}

	/*
	else if (ItemMesh.IsValid())
	{
		CreateItemMeshComponents();
	}
	*/
}

void UItemInstance::CreateItemMeshComponents()
{

	if (!IsValidOwner() || !ItemMesh.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[%s] CreateItemMeshComponents failed | ValidOwner: %d | ValidMesh: %d"),
			*GetName(), IsValidOwner(), ItemMesh.IsValid());
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[%s] Creating mesh components..."), *GetName());

	const TArray<TWeakObjectPtr<USkeletalMeshComponent>>& OwnerMeshes = GetOwnerSkeletalMeshes();
	const bool bIsLocallyControlled = OwnerIsLocallyControlled();

	UE_LOG(LogTemp, Log, TEXT("[%s] OwnerMeshes count: %d | IsLocallyControlled: %d"),
		*GetName(), OwnerMeshes.Num(), bIsLocallyControlled);

	for (int32 i = 0; i < OwnerMeshes.Num(); i++)
	{
		const auto& OwnerMesh = OwnerMeshes[i];
		if (!OwnerMesh.IsValid())
		{
			continue;
		}

		if (OwnerMesh->FirstPersonPrimitiveType == EFirstPersonPrimitiveType::FirstPerson && !bIsLocallyControlled)
		{
			UE_LOG(LogTemp, Log, TEXT("[%s] Skipping FirstPerson mesh on non-locally controlled"), *GetName());
			continue;
		}

		UMeshComponent* NewMeshComponent = nullptr;

		if (USkeletalMesh* SkelMesh = Cast<USkeletalMesh>(ItemMesh.Get()))
		{
			bIsUsingSkeletalMesh = true;

			USkeletalMeshComponent* SkelMeshComp = NewObject<USkeletalMeshComponent>(GetOwner(),
				USkeletalMeshComponent::StaticClass(),
				*FString::Printf(TEXT("ItemSkelMesh_%d_%d"), FMath::Rand(), i));

			if (SkelMeshComp)
			{
				SkelMeshComp->SetSkeletalMeshAsset(SkelMesh);

				NewMeshComponent = SkelMeshComp;
			}
		}
		else if (UStaticMesh* StaticMesh = Cast<UStaticMesh>(ItemMesh.Get()))
		{
			UStaticMeshComponent* StaticMeshComp = NewObject<UStaticMeshComponent>(GetOwner(),
				UStaticMeshComponent::StaticClass(),
				*FString::Printf(TEXT("ItemStaticMesh_%d_%d"), FMath::Rand(), i));

			if (StaticMeshComp)
			{
				StaticMeshComp->SetStaticMesh(StaticMesh);

				NewMeshComponent = StaticMeshComp;
			}
		}

		if (NewMeshComponent)
		{
			NewMeshComponent->SetCastShadow(true);
			NewMeshComponent->SetVisibility(true, true);
			NewMeshComponent->SetHiddenInGame(false);
			NewMeshComponent->RegisterComponent();
			NewMeshComponent->AttachToComponent(GetOwner()->GetRootComponent(),FAttachmentTransformRules::SnapToTargetIncludingScale);
			NewMeshComponent->SetFirstPersonPrimitiveType(OwnerMesh->FirstPersonPrimitiveType);

			CachedItemMeshComponents.Add(NewMeshComponent);

			UE_LOG(LogTemp, Log, TEXT("[%s] Created mesh component %d | Type: %s | Visible: %d | Hidden: %d | FirstPersonType: %d"),
				*GetName(), i,
				bIsUsingSkeletalMesh ? TEXT("Skeletal") : TEXT("Static"),
				NewMeshComponent->IsVisible(),
				NewMeshComponent->bHiddenInGame,
				(int32)NewMeshComponent->FirstPersonPrimitiveType);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[%s] Total mesh components created: %d"),
		*GetName(), CachedItemMeshComponents.Num());

	/*if (!IsValidOwner() || !ItemMesh.IsValid()) { return; }

	CleanupMeshComponents();

	const TArray<TWeakObjectPtr<USkeletalMeshComponent>>& OwnerMeshes = GetOwnerSkeletalMeshes();
	const bool bIsLocallyControlled = OwnerIsLocallyControlled();

	for (int32 i = 0; i < OwnerMeshes.Num(); i++)
	{
		const auto& OwnerMesh = OwnerMeshes[i];
		if (!OwnerMesh.IsValid())
		{
			continue;
		}

		if (OwnerMesh->FirstPersonPrimitiveType == EFirstPersonPrimitiveType::FirstPerson && !bIsLocallyControlled)
		{
			continue;
		}

		UMeshComponent* NewMeshComponent = nullptr;

		if (USkeletalMesh* SkelMesh = Cast<USkeletalMesh>(ItemMesh.Get()))
		{
			bIsUsingSkeletalMesh = true;

			USkeletalMeshComponent* SkelMeshComp = NewObject<USkeletalMeshComponent>(GetOwner(),USkeletalMeshComponent::StaticClass(),*FString::Printf(TEXT("ItemSkelMesh_%d"), i));

			if (SkelMeshComp)
			{
				SkelMeshComp->SetSkeletalMeshAsset(SkelMesh);
				SkelMeshComp->RegisterComponent();
				SkelMeshComp->AttachToComponent(GetOwner()->GetRootComponent(),FAttachmentTransformRules::SnapToTargetIncludingScale);

				NewMeshComponent = SkelMeshComp;
			}
		}
		else if (UStaticMesh* StaticMesh = Cast<UStaticMesh>(ItemMesh.Get()))
		{
			UStaticMeshComponent* StaticMeshComp = NewObject<UStaticMeshComponent>(GetOwner(),UStaticMeshComponent::StaticClass(),*FString::Printf(TEXT("ItemStaticMesh_%d"), i));

			if (StaticMeshComp)
			{
				StaticMeshComp->SetStaticMesh(StaticMesh);
				StaticMeshComp->RegisterComponent();
				StaticMeshComp->AttachToComponent(GetOwner()->GetRootComponent(),FAttachmentTransformRules::SnapToTargetIncludingScale);

				NewMeshComponent = StaticMeshComp;
			}
		}

		if (NewMeshComponent)
		{
			NewMeshComponent->SetFirstPersonPrimitiveType(OwnerMesh->FirstPersonPrimitiveType);
			CachedItemMeshComponents.Add(NewMeshComponent);
		}
	}*/

}

void UItemInstance::CleanupMeshComponents()
{
	for (const TWeakObjectPtr<UMeshComponent>& MeshComp : CachedItemMeshComponents)
	{
		if (MeshComp.IsValid())
		{
			MeshComp->DestroyComponent();
		}
	}

	CachedItemMeshComponents.Empty();
	bIsUsingSkeletalMesh = false;
}

void UItemInstance::ToggleItemAttachment()
{
	/*if (CachedItemMeshComponents.IsEmpty()) { return; }

	const FAttachmentInfo& AttachmentInfo = (GetItemState() == EItemState::Equipped) ? EquippedAttachmentInfo : UnequippedAttachmentInfo;
	const TArray<TWeakObjectPtr<USkeletalMeshComponent>>& OwnerMeshes = GetOwnerSkeletalMeshes();

	for (int32 i = 0; i < CachedItemMeshComponents.Num() && i < OwnerMeshes.Num(); i++)
	{
		const TWeakObjectPtr<UMeshComponent>& CurrentItemMesh = CachedItemMeshComponents[i];
		const TWeakObjectPtr<USkeletalMeshComponent>& OwnerMesh = OwnerMeshes[i];

		if (CurrentItemMesh.IsValid() && OwnerMesh.IsValid())
		{
			CurrentItemMesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
			CurrentItemMesh->AttachToComponent(OwnerMesh.Get(),FAttachmentTransformRules::SnapToTargetIncludingScale,AttachmentInfo.Socket);
			CurrentItemMesh->SetRelativeTransform(AttachmentInfo.Transform);
		}
	}*/

	if (CachedItemMeshComponents.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[%s] ToggleItemAttachment failed - No cached mesh components"), *GetName());
		return;
	}

	const FAttachmentInfo& AttachmentInfo = (GetItemState() == EItemState::Equipped) ? EquippedAttachmentInfo : UnequippedAttachmentInfo;
	const TArray<TWeakObjectPtr<USkeletalMeshComponent>>& OwnerMeshes = GetOwnerSkeletalMeshes();

	UE_LOG(LogTemp, Log, TEXT("[%s] Toggling attachment | State: %s | Socket: %s | Components: %d | OwnerMeshes: %d"),
		*GetName(),
		*UEnum::GetValueAsString(GetItemState()),
		*AttachmentInfo.Socket.ToString(),
		CachedItemMeshComponents.Num(),
		OwnerMeshes.Num());

	for (int32 i = 0; i < CachedItemMeshComponents.Num() && i < OwnerMeshes.Num(); i++)
	{
		const TWeakObjectPtr<UMeshComponent>& CurrentItemMesh = CachedItemMeshComponents[i];
		const TWeakObjectPtr<USkeletalMeshComponent>& OwnerMesh = OwnerMeshes[i];

		if (CurrentItemMesh.IsValid() && OwnerMesh.IsValid())
		{
			CurrentItemMesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
			CurrentItemMesh->AttachToComponent(OwnerMesh.Get(),
				FAttachmentTransformRules::SnapToTargetIncludingScale,
				AttachmentInfo.Socket);
			CurrentItemMesh->SetRelativeTransform(AttachmentInfo.Transform);
			//CurrentItemMesh->SetVisibility(true, true);
			//CurrentItemMesh->SetHiddenInGame(false);
			CurrentItemMesh->MarkRenderStateDirty();

			UE_LOG(LogTemp, Log, TEXT("[%s] Attached component %d | Socket: %s | Visible: %d | Hidden: %d | Transform: %s"),
				*GetName(), i,
				*AttachmentInfo.Socket.ToString(),
				CurrentItemMesh->IsVisible(),
				CurrentItemMesh->bHiddenInGame,
				*AttachmentInfo.Transform.ToString());
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[%s] Failed to attach component %d | MeshValid: %d | OwnerValid: %d"),
				*GetName(), i, CurrentItemMesh.IsValid(), OwnerMesh.IsValid());
		}
	}
}

/*
void UItemInstance::UpdateComponentsVisibility()
{
	const bool bShouldBeVisible = GetItemState() != EItemState::Dropped;

	for (const auto& MeshComp : CachedItemMeshComponents)
	{
		if (MeshComp.IsValid())
		{
			MeshComp->SetVisibility(bShouldBeVisible);
		}
	}
}
*/

void UItemInstance::PlayAnimationForCurrentState()
{
	if (!IsValidOwner())
	{
		return;
	}

	const TArray<TWeakObjectPtr<USkeletalMeshComponent>>& OwnerMeshes = GetOwnerSkeletalMeshes();

	const TSoftObjectPtr<UAnimSequenceBase>* CharacterAnimPtr = MapToAnimationsForCharacter.Find(GetItemState());
	if (!CharacterAnimPtr || CharacterAnimPtr->IsNull())
	{
		/*if (GetItemState() == EItemState::Collected && IsAutoEquipable())
		{
			SetItemState(EItemState::Equipped);
			return;
		}*/
		return;
	}

	TSoftObjectPtr<UAnimSequenceBase> CharacterAnimation = *CharacterAnimPtr;

	if (!CharacterAnimation.IsValid())
	{
		LoadAnimationAsync(CharacterAnimation, [this, CharacterAnimation, OwnerMeshes]()
			{
				PlayCharacterAnimation(CharacterAnimation, OwnerMeshes);
			});
	}
	else
	{
		PlayCharacterAnimation(CharacterAnimation, OwnerMeshes);
	}
}

void UItemInstance::LoadAnimationAsync(TSoftObjectPtr<UAnimSequenceBase>& Animation, TFunction<void()> OnLoadComplete)
{
	if (Animation.IsNull())
	{
		return;
	}

	UAssetManager& AssetManager = UAssetManager::Get();
	TSharedPtr<FStreamableHandle> Handle = AssetManager.GetStreamableManager().RequestAsyncLoad(
		Animation.ToSoftObjectPath(),
		[OnLoadComplete]()
		{
			if (OnLoadComplete)
			{
				OnLoadComplete();
			}
		}
	);

	AnimationLoadHandles.Add(Handle);
}

void UItemInstance::PlayCharacterAnimation(const TSoftObjectPtr<UAnimSequenceBase>& Animation, const TArray<TWeakObjectPtr<USkeletalMeshComponent>>& OwnerMeshes)
{
	if (!Animation.IsValid())
	{
		return;
	}

	for (const TWeakObjectPtr<USkeletalMeshComponent>& SkelMeshComp : OwnerMeshes)
	{
		if (!SkelMeshComp.IsValid() || !SkelMeshComp->GetAnimInstance())
		{
			continue;
		}

		UAnimInstance* AnimInstance = SkelMeshComp->GetAnimInstance();

		if (UAnimMontage* Montage = Cast<UAnimMontage>(Animation.Get()))
		{
			/*
			if (GetItemState() == EItemState::Collected && IsAutoEquipable())
			{
				AnimInstance->OnMontageEnded.AddDynamic(this, &UItemInstance::OnMontageEndedCallback);
			}
			*/

			//AnimInstance->OnMontageStarted.AddUniqueDynamic(this, &UItemInstance::OnMontageStartedCallback);
			//AnimInstance->OnMontageEnded.AddUniqueDynamic(this, &UItemInstance::OnMontageEndedCallback);

			AnimInstance->OnMontageStarted.AddDynamic(this, &UItemInstance::OnMontageStartedCallback);
			AnimInstance->OnMontageEnded.AddDynamic(this, &UItemInstance::OnMontageEndedCallback);

			AnimInstance->Montage_Play(Montage);
		}
		else if (UAnimSequenceBase* AnimSequence = Animation.Get())
		{
			SkelMeshComp->PlayAnimation(AnimSequence, false);
		}
	}

	// Play item animation if using skeletal mesh
	if (bIsUsingSkeletalMesh)
	{
		PlayItemAnimation();
	}
}

void UItemInstance::PlayItemAnimation()
{
	const TSoftObjectPtr<UAnimSequenceBase>* ItemAnimPtr = MapToAnimationsForItem.Find(GetItemState());
	if (!ItemAnimPtr || ItemAnimPtr->IsNull())
	{
		return;
	}

	TSoftObjectPtr<UAnimSequenceBase> ItemAnimation = *ItemAnimPtr;

	if (!ItemAnimation.IsValid())
	{
		LoadAnimationAsync(ItemAnimation, [this, ItemAnimation]()
			{
				for (const TWeakObjectPtr<UMeshComponent>& MeshComp : CachedItemMeshComponents)
				{
					if (USkeletalMeshComponent* SkelMeshComp = Cast<USkeletalMeshComponent>(MeshComp.Get()))
					{
						if (ItemAnimation.IsValid())
						{
							SkelMeshComp->PlayAnimation(ItemAnimation.Get(), false);
						}
					}
				}
			});
	}
	else
	{
		for (const TWeakObjectPtr<UMeshComponent>& MeshComp : CachedItemMeshComponents)
		{
			if (USkeletalMeshComponent* SkelMeshComp = Cast<USkeletalMeshComponent>(MeshComp.Get()))
			{
				SkelMeshComp->PlayAnimation(ItemAnimation.Get(), false);
			}
		}
	}
}

TArray<TWeakObjectPtr<USkeletalMeshComponent>>& UItemInstance::GetOwnerSkeletalMeshes()
{
	if (CachedOwnerSkeletalMeshComponents.IsEmpty() && IsValidOwner())
	{
		for (const FName& ComponentTag : TagsToSkeletalMeshComponents)
		{
			if (USkeletalMeshComponent* SkelMeshComp = GetOwner()->FindComponentByTag<USkeletalMeshComponent>(ComponentTag))
			{
				CachedOwnerSkeletalMeshComponents.AddUnique(SkelMeshComp);
			}
		}
	}

	CachedOwnerSkeletalMeshComponents.RemoveAll([](const TWeakObjectPtr<USkeletalMeshComponent>& WeakPtr)
		{
			return !WeakPtr.IsValid();
		});

	return CachedOwnerSkeletalMeshComponents;
}

bool UItemInstance::OwnerIsLocallyControlled() const
{
	return GetOwner() && GetOwner()->GetInstigatorController() && GetOwner()->GetInstigatorController()->IsLocalPlayerController();
}

void UItemInstance::OnMontageStartedCallback(UAnimMontage* Montage)
{
	//...
}

void UItemInstance::OnMontageEndedCallback(UAnimMontage* Montage, bool bInterrupted)
{
	if (!Montage || bInterrupted)
	{
		return;
	}

	const TArray<TWeakObjectPtr<USkeletalMeshComponent>>& OwnerMeshes = GetOwnerSkeletalMeshes();
	for (const TWeakObjectPtr<USkeletalMeshComponent>& SkelMeshComp : OwnerMeshes)
	{
		if (SkelMeshComp.IsValid() && SkelMeshComp->GetAnimInstance())
		{
			SkelMeshComp->GetAnimInstance()->OnMontageEnded.RemoveDynamic(this, &UItemInstance::OnMontageEndedCallback);
		}
	}

	if (GetItemState() == EItemState::Collected && IsAutoEquipable())
	{
		//SetItemState(EItemState::Equipped);
	}
	else if (GetItemState() == EItemState::Dropped)
	{
		OnDroppedMontageEnded.Broadcast();

		//CleanupThisInstance();
		CleanupMeshComponents();
	}
	else if (GetItemState() == EItemState::Unequipped)
	{
		OnUnequippedMontageEnded.Broadcast();

		CleanupMeshComponents();
	}
}

void UItemInstance::OnItemMeshLoaded()
{
	bIsLoadingMesh = false;

	/*if (ItemMesh.IsValid() && GetItemState() == EItemState::Collected)
	{
		CreateItemMeshComponents();
	}*/

	if (GetItemState() == EItemState::Equipped)
	{
		CreateItemMeshComponents();
		PlayAnimationForCurrentState();
		ToggleItemAttachment();
	}
}

void UItemInstance::InitializeItem(FInstanceRepData& InInstanceRepData)
{
	InstanceRepData = InInstanceRepData;
	OnStateChanged(EItemState::None, InstanceRepData.ItemState);

	/*
	if (bIsInitialized || !InInstanceRepData.IsValid())
	{
		return;
	}
	*/
	//bIsInitialized = true;
	//SetItemState(InstanceRepData.ItemState);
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

	UE_LOG(LogTemp, Log, TEXT("[%s] SetItemState: %s -> %s | HasAuthority: %d | IsLocallyControlled: %d"),*GetName(),*UEnum::GetValueAsString(OldState),*UEnum::GetValueAsString(InItemState),
		GetOwner() ? GetOwner()->HasAuthority() : false,
		OwnerIsLocallyControlled());

	OnStateChanged(OldState, InItemState);

	if (GetOwner())
	{
		//GetOwner()->ForceNetUpdate();
	}
}

void UItemInstance::CleanupThisInstance()
{
	CleanupMeshComponents();

	if (MeshLoadHandle.IsValid())
	{
		MeshLoadHandle->CancelHandle();
		MeshLoadHandle.Reset();
	}

	for (TSharedPtr<FStreamableHandle>& Handle : AnimationLoadHandles)
	{
		if (Handle.IsValid())
		{
			Handle->CancelHandle();
		}
	}
	AnimationLoadHandles.Empty();

	TArray<TWeakObjectPtr<USkeletalMeshComponent>>& OwnerMeshes = GetOwnerSkeletalMeshes();
	for (const TWeakObjectPtr<USkeletalMeshComponent>& SkelMeshComp : OwnerMeshes)
	{
		if (SkelMeshComp.IsValid() && SkelMeshComp->GetAnimInstance())
		{
			SkelMeshComp->GetAnimInstance()->OnMontageStarted.RemoveAll(this);
			SkelMeshComp->GetAnimInstance()->OnMontageEnded.RemoveAll(this);
		}
	}
	CachedOwnerSkeletalMeshComponents.Empty();
}
