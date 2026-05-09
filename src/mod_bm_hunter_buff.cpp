#include "Config.h"
#include "Pet.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellInfo.h"
#include "Unit.h"

namespace
{
    // WotLK Beast Mastery 51-point talent.
    // This is the talent that allows exotic pets.
    constexpr uint32 SPELL_BEAST_MASTERY = 53270;

    bool IsBmHunter(Player* player)
    {
        if (!player)
            return false;

        if (player->getClass() != CLASS_HUNTER)
            return false;

        return player->HasSpell(SPELL_BEAST_MASTERY);
    }

    bool IsBmHunterPet(Unit* unit)
    {
        if (!unit)
            return false;

        // Only affect actual pets, not temporary summons/guardians.
        if (!unit->ToPet())
            return false;

        Unit* owner = unit->GetOwner();
        if (!owner)
            return false;

        Player* player = owner->ToPlayer();

        return IsBmHunter(player);
    }

    void ApplyDamageBuff(Unit* attacker, uint32& damage)
    {
        if (!sConfigMgr->GetOption<bool>("BmHunterBuff.Enable", true))
            return;

        if (!attacker || !damage)
            return;

        // BM Hunter pet damage buff.
        if (IsBmHunterPet(attacker))
        {
            uint32 percent = sConfigMgr->GetOption<uint32>("BmHunterBuff.PetDamagePercent", 150);
            damage = damage * percent / 100;
            return;
        }

        // BM Hunter player damage buff.
        Player* player = attacker->ToPlayer();

        if (IsBmHunter(player))
        {
            uint32 percent = sConfigMgr->GetOption<uint32>("BmHunterBuff.HunterDamagePercent", 115);
            damage = damage * percent / 100;
            return;
        }
    }

    void ApplyPetHealingBuff(Unit* target, uint32& addHealth)
    {
        if (!sConfigMgr->GetOption<bool>("BmHunterBuff.Enable", true))
            return;

        if (!target || !addHealth)
            return;

        // Only buff healing received by actual pets owned by BM Hunters.
        if (!IsBmHunterPet(target))
            return;

        uint32 percent = sConfigMgr->GetOption<uint32>("BmHunterBuff.PetHealingReceivedPercent", 110);

        if (percent == 100)
            return;

        addHealth = addHealth * percent / 100;
    }
}

class BmHunterBuff_UnitScript : public UnitScript
{
public:
    BmHunterBuff_UnitScript() : UnitScript("BmHunterBuff_UnitScript") { }

    void OnDamage(Unit* attacker, Unit* /*victim*/, uint32& damage) override
    {
        ApplyDamageBuff(attacker, damage);
    }

    void ModifyHealReceived(Unit* target, Unit* /*healer*/, uint32& addHealth, SpellInfo const* /*spellInfo*/) override
    {
        ApplyPetHealingBuff(target, addHealth);
    }
};

void AddBmHunterBuffScripts()
{
    new BmHunterBuff_UnitScript();
}