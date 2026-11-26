// Copyright Druid Mechanics


#include "AbilitySystem/AuraAttributeSet.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "GameFramework/Character.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"
#include "AuraGameplayTags.h"
#include "AbilitySystem/AuraAbilitySystemLibrary.h"
#include "AI/AIAuraThreatSubsystem.h"
#include "AI/AIAuraThreatTypes.h"
#include "Character/AuraEnemy.h"
#include "Interaction/CombatInterface.h"
#include "Interaction/PlayerInterface.h"
#include "Player/AuraPlayerController.h"


class UAuraThreatSubsystem;

UAuraAttributeSet::UAuraAttributeSet()
{
	const FAuraGameplayTags& GameplayTags = FAuraGameplayTags::Get();

	// Six Primary Attributes. Fire/Water/Earth/Air remain the internal GAS names
	// for the four schools displayed as Pyromancy/Hydromancy/Geomancy/Aeromancy.
	TagsToAttributes.Add(GameplayTags.Attributes_Primary_Vitality, GetVitalityAttribute);
	TagsToAttributes.Add(GameplayTags.Attributes_Primary_Mind, GetMindAttribute);
	TagsToAttributes.Add(GameplayTags.Attributes_Primary_Fire, GetFireAttribute);
	TagsToAttributes.Add(GameplayTags.Attributes_Primary_Water, GetWaterAttribute);
	TagsToAttributes.Add(GameplayTags.Attributes_Primary_Earth, GetEarthAttribute);
	TagsToAttributes.Add(GameplayTags.Attributes_Primary_Air, GetAirAttribute);

	// Twelve visible Secondary Attributes. Status magnitudes, regeneration,
	// DoT, AoE and CriticalHitResistance are intentionally excluded from the
	// Attribute Menu mapping, but their legacy UPROPERTYs remain temporarily
	// to avoid breaking existing GameplayEffect/Blueprint references.
	TagsToAttributes.Add(GameplayTags.Attributes_Secondary_MaxHealth, GetMaxHealthAttribute);
	TagsToAttributes.Add(GameplayTags.Attributes_Secondary_MaxMana, GetMaxManaAttribute);
	TagsToAttributes.Add(GameplayTags.Attributes_Secondary_ArmorPenetration, GetArmorPenetrationAttribute);
	TagsToAttributes.Add(GameplayTags.Attributes_Secondary_CriticalHitChance, GetCriticalHitChanceAttribute);
	TagsToAttributes.Add(GameplayTags.Attributes_Secondary_CriticalHitDamage, GetCriticalHitDamageAttribute);
	TagsToAttributes.Add(GameplayTags.Attributes_Secondary_Armor, GetArmorAttribute);
	TagsToAttributes.Add(GameplayTags.Attributes_Secondary_Speed, GetSpeedAttribute);
	TagsToAttributes.Add(GameplayTags.Attributes_Secondary_BlockChance, GetBlockChanceAttribute);

	// Elemental resistances are visible Secondary Attributes, stored under
	// their established Resistance.* tags for compatibility with ExecCalc_Damage.
	TagsToAttributes.Add(GameplayTags.Attributes_Resistance_Fire, GetFireResistanceAttribute);
	TagsToAttributes.Add(GameplayTags.Attributes_Resistance_Water, GetWaterResistanceAttribute);
	TagsToAttributes.Add(GameplayTags.Attributes_Resistance_Earth, GetEarthResistanceAttribute);
	TagsToAttributes.Add(GameplayTags.Attributes_Resistance_Air, GetAirResistanceAttribute);
}

void UAuraAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	//Primary Attributes
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Vitality, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Mind, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Fire, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Water, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Earth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Air, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Intelligence, COND_None, REPNOTIFY_Always);
	
	//Resistance Attributes
	
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, FireResistance, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, WaterResistance, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, EarthResistance, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, AirResistance, COND_None, REPNOTIFY_Always);
	
	//Secondary Attributes
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, DamageOnTime, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, AreaOfEffect , COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Armor, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, ArmorPenetration, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, BlockChance, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, CriticalHitChance, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, CriticalHitDamage, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, CriticalHitResistance, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Slow, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Knockback, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Stun, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Speed, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, HealthRegeneration, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, ManaRegeneration, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, MaxMana, COND_None, REPNOTIFY_Always);
	
	//Vital Attributes
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UAuraAttributeSet, Mana, COND_None, REPNOTIFY_Always);
	
}

void UAuraAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeBaseChange(Attribute, NewValue);
	
	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
	}
	if (Attribute == GetManaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxMana());
	}
}

void UAuraAttributeSet::SetEffectProperties(const FGameplayEffectModCallbackData& Data, FEffectProperties& Props) const
{
	// Source = causer of the effect, Target = target of the effect (owner of this AS)
	
	Props.EffectContextHandle = Data.EffectSpec.GetContext();
	Props.SourceASC = Props.EffectContextHandle.GetOriginalInstigatorAbilitySystemComponent();
	
	if (IsValid(Props.SourceASC) && Props.SourceASC->AbilityActorInfo.IsValid() && Props.SourceASC->AbilityActorInfo->AvatarActor.IsValid())
	{
		Props.SourceAvatarActor = Props.SourceASC->AbilityActorInfo->AvatarActor.Get();
		Props.SourceController = Props.SourceASC->AbilityActorInfo->PlayerController.Get();
		if (Props.SourceController == nullptr && Props.SourceAvatarActor != nullptr)
		{
			if (const APawn* Pawn = Cast<APawn>(Props.SourceAvatarActor))
			{
				Props.SourceController = Pawn->GetController();
			}
		}
		if (Props.SourceController)
		{
			Props.SourceCharacter = Cast<ACharacter>(Props.SourceController->GetPawn());
		}
	}
	
	if (Data.Target.AbilityActorInfo.IsValid() && Data.Target.AbilityActorInfo->AvatarActor.IsValid())
	{
		Props.TargetAvatarActor = Data.Target.AbilityActorInfo->AvatarActor.Get();
		Props.TargetController = Data.Target.AbilityActorInfo->PlayerController.Get();
		Props.TargetCharacter = Cast<ACharacter>(Props.TargetAvatarActor);
		Props.TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Props.TargetAvatarActor);
	}
}

void UAuraAttributeSet::PostGameplayEffectExecute(
    const FGameplayEffectModCallbackData& Data)
{
    Super::PostGameplayEffectExecute(Data);

    FEffectProperties Props;
    SetEffectProperties(Data, Props);

    if (Data.EvaluatedData.Attribute == GetHealthAttribute())
    {
        SetHealth(FMath::Clamp(GetHealth(), 0.0f, GetMaxHealth()));

        UE_LOG(
            LogTemp,
            Log,
            TEXT("Change Health on : %s, Health %f"),
            *Props.TargetAvatarActor->GetName(),
            GetHealth()
        );
    }

    if (Data.EvaluatedData.Attribute == GetManaAttribute())
    {
        SetMana(FMath::Clamp(GetMana(), 0.0f, GetMaxMana()));
    }

    if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
    {
        const float LocalIncomingDamage = GetIncomingDamage();
        SetIncomingDamage(0.f);

        if (LocalIncomingDamage > 0.f)
        {
            const float NewHealth = GetHealth() - LocalIncomingDamage;
            SetHealth(FMath::Clamp(NewHealth, 0.0f, GetMaxHealth()));

            const bool bFatal = NewHealth <= 0.f;

        	if (bFatal)
        	{
        		// Award XP to the actor responsible for the fatal damage.
        		if (AAuraEnemy* DeadEnemy = Cast<AAuraEnemy>(Props.TargetAvatarActor))
        		{
        			DeadEnemy->RewardXP(Props.SourceAvatarActor);
        		}

        		ICombatInterface* CombatInterface =
					Cast<ICombatInterface>(Props.TargetAvatarActor);

        		if (CombatInterface)
        		{
        			CombatInterface->Die();
        		}
        	}
            else
            {
                if (AAuraEnemy* Enemy =
                    Cast<AAuraEnemy>(Props.TargetAvatarActor))
                {
                    if (Enemy->HasAuthority())
                    {
                        if (UAuraThreatSubsystem* ThreatSubsystem =
                            Enemy->GetWorld()->GetSubsystem<UAuraThreatSubsystem>())
                        {
                            const FVector ThreatLocation =
                                IsValid(Props.SourceAvatarActor)
                                ? Props.SourceAvatarActor->GetActorLocation()
                                : Enemy->GetActorLocation();

                            ThreatSubsystem->ReportThreatForEnemy(
                                Enemy,
                                Props.SourceAvatarActor,
                                ThreatLocation,
                                EThreatType::Damage,
                                false
                            );
                        	Enemy->HandleDamageReceived(Props.SourceAvatarActor);
                        }
                    }
                }

                FGameplayTagContainer TagContainer;
                TagContainer.AddTag(FAuraGameplayTags::Get().HitReact);
                Props.TargetASC->TryActivateAbilitiesByTag(TagContainer);
            }

            const bool bBlock =
                UAuraAbilitySystemLibrary::IsBlockedHit(
                    Props.EffectContextHandle);

            const bool bCriticalHit =
                UAuraAbilitySystemLibrary::IsCriticalHit(
                    Props.EffectContextHandle);

            ShowFloatingText(
                Props,
                LocalIncomingDamage,
                bBlock,
                bCriticalHit
            );
        }
    }
	
	    if (Data.EvaluatedData.Attribute == GetIncomingXPAttribute())
    {
        const float LocalIncomingXP = GetIncomingXP();
        SetIncomingXP(0.f);

        if (LocalIncomingXP > 0.f && IsValid(Props.SourceAvatarActor))
        {
            IPlayerInterface* PlayerInterface =
                Cast<IPlayerInterface>(Props.SourceAvatarActor);

            ICombatInterface* CombatInterface =
                Cast<ICombatInterface>(Props.SourceAvatarActor);

            if (PlayerInterface && CombatInterface)
            {
                const int32 XPToAdd = FMath::RoundToInt(LocalIncomingXP);

                const int32 CurrentXP =
                    IPlayerInterface::Execute_GetXP(Props.SourceAvatarActor);

                const int32 CurrentLevel =
                    CombatInterface->GetPlayerLevel();

                const int32 NewLevel =
                    IPlayerInterface::Execute_FindLevelForXP(
                        Props.SourceAvatarActor,
                        CurrentXP + XPToAdd
                    );

                const int32 NumLevelUps = NewLevel - CurrentLevel;

                if (NumLevelUps > 0)
                {
                    int32 AttributePointsReward = 0;
                    int32 SpellPointsReward = 0;

                    for (int32 LevelIndex = CurrentLevel;
                         LevelIndex < NewLevel;
                         ++LevelIndex)
                    {
                        AttributePointsReward +=
                            IPlayerInterface::Execute_GetAttributePointsReward(
                                Props.SourceAvatarActor,
                                LevelIndex
                            );

                        SpellPointsReward +=
                            IPlayerInterface::Execute_GetSpellPointsReward(
                                Props.SourceAvatarActor,
                                LevelIndex
                            );
                    }

                    IPlayerInterface::Execute_AddToPlayerLevels(
                        Props.SourceAvatarActor,
                        NumLevelUps
                    );

                    IPlayerInterface::Execute_AddToAttributePoints(
                        Props.SourceAvatarActor,
                        AttributePointsReward
                    );

                    IPlayerInterface::Execute_AddToSpellPoints(
                        Props.SourceAvatarActor,
                        SpellPointsReward
                    );

                    IPlayerInterface::Execute_LevelUp(
                        Props.SourceAvatarActor
                    );

                    UE_LOG(
                        LogTemp,
                        Warning,
                        TEXT("ARDungeon: Player leveled up! New Level: %d"),
                        NewLevel
                    );
                }

                IPlayerInterface::Execute_AddToXP(
                    Props.SourceAvatarActor,
                    XPToAdd
                );

                UE_LOG(
                    LogTemp,
                    Log,
                    TEXT("ARDungeon: Player received %d XP. Total XP: %d"),
                    XPToAdd,
                    CurrentXP + XPToAdd
                );
            }
        }
    }
	
}

void UAuraAttributeSet::ShowFloatingText(const FEffectProperties& Props, float Damage, bool bBlockedHit, bool bCriticalHit) const 
{
	if (Props.SourceCharacter != Props.TargetCharacter)
	{
		if (AAuraPlayerController* PC = Cast<AAuraPlayerController>(Props.SourceCharacter->Controller))
		{
			PC->ShowDamageNumber(Damage, Props.TargetCharacter, bBlockedHit, bCriticalHit);
		}
	}
}

void UAuraAttributeSet::OnRep_Health(const FGameplayAttributeData& OldHealth) const

{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Health, OldHealth);
}

void UAuraAttributeSet::OnRep_Mana(const FGameplayAttributeData& OldMana) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Mana, OldMana);
}

void UAuraAttributeSet::OnRep_Fire(const FGameplayAttributeData& OldFire) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Fire, OldFire);
}

void UAuraAttributeSet::OnRep_Vitality(const FGameplayAttributeData& OldVitality) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Vitality, OldVitality);
}

void UAuraAttributeSet::OnRep_Mind(const FGameplayAttributeData& OldMind) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Mind, OldMind);
}

void UAuraAttributeSet::OnRep_Water(const FGameplayAttributeData& OldWater) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Water, OldWater);
}

void UAuraAttributeSet::OnRep_Earth(const FGameplayAttributeData& OldEarth) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Earth, OldEarth);
}

void UAuraAttributeSet::OnRep_Air(const FGameplayAttributeData& OldAir) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Air, OldAir);
}

void UAuraAttributeSet::OnRep_FireResistance(const FGameplayAttributeData& OldFireResistance) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, FireResistance, OldFireResistance);
}

void UAuraAttributeSet::OnRep_WaterResistance(const FGameplayAttributeData& OldWaterResistance) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, WaterResistance, OldWaterResistance);
}

void UAuraAttributeSet::OnRep_EarthResistance(const FGameplayAttributeData& OldEarthResistance) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, EarthResistance, OldEarthResistance);
}

void UAuraAttributeSet::OnRep_AirResistance(const FGameplayAttributeData& OldAirResistance) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, AirResistance, OldAirResistance);
}

void UAuraAttributeSet::OnRep_Intelligence(const FGameplayAttributeData& OldIntelligence) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Intelligence, OldIntelligence);
}

void UAuraAttributeSet::OnRep_DamageOnTime(const FGameplayAttributeData& OldDamageOnTime) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, DamageOnTime, OldDamageOnTime)
}

void UAuraAttributeSet::OnRep_AreaOfEffect(const FGameplayAttributeData& OldAreaOfEffect) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, AreaOfEffect , OldAreaOfEffect );
}

void UAuraAttributeSet::OnRep_Armor(const FGameplayAttributeData& OldArmor) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Armor, OldArmor);
}

void UAuraAttributeSet::OnRep_ArmorPenetration(const FGameplayAttributeData& OldArmorPenetration) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, ArmorPenetration, OldArmorPenetration);
}

void UAuraAttributeSet::OnRep_BlockChance(const FGameplayAttributeData& OldBlockChance) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, BlockChance, OldBlockChance);
}

void UAuraAttributeSet::OnRep_CriticalHitChance(const FGameplayAttributeData& OldCriticalHitChance) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, CriticalHitChance, OldCriticalHitChance);
}

void UAuraAttributeSet::OnRep_CriticalHitDamage(const FGameplayAttributeData& OldCriticalHitDamage) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, CriticalHitDamage, OldCriticalHitDamage);
}

void UAuraAttributeSet::OnRep_CriticalHitResistance(const FGameplayAttributeData& OldCriticalHitResistance) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, CriticalHitResistance, OldCriticalHitResistance);
}

void UAuraAttributeSet::OnRep_Slow(const FGameplayAttributeData& OldSlow) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Slow, OldSlow);
}

void UAuraAttributeSet::OnRep_Knockback(const FGameplayAttributeData& OldKnockback) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Knockback, OldKnockback);
}

void UAuraAttributeSet::OnRep_Stun(const FGameplayAttributeData& OldStun) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Stun, OldStun);
}

void UAuraAttributeSet::OnRep_Speed(const FGameplayAttributeData& OldSpeed) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, Speed, OldSpeed);
}

void UAuraAttributeSet::OnRep_HealthRegeneration(const FGameplayAttributeData& OldHealthRegeneration) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, HealthRegeneration, OldHealthRegeneration);
}

void UAuraAttributeSet::OnRep_ManaRegeneration(const FGameplayAttributeData& OldManaRegeneration) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, ManaRegeneration, OldManaRegeneration);
}

void UAuraAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, MaxHealth, OldMaxHealth);
}

void UAuraAttributeSet::OnRep_MaxMana(const FGameplayAttributeData& OldMaxMana) const
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UAuraAttributeSet, MaxMana, OldMaxMana);
}


