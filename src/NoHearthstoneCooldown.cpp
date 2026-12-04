/*
 * Copyright (C) 2016+ AzerothCore <www.azerothcore.org>, released under GNU AGPL v3 license: https://github.com/azerothcore/azerothcore-wotlk/blob/master/LICENSE-AGPL3
 */

#include "ScriptMgr.h"
#include "Player.h"
#include "Config.h"
#include "Chat.h"
#include "SpellHistory.h"
#include <algorithm>
#include <array>

// Add player scripts
class NoHearthstoneCooldown : public PlayerScript, public WorldScript
{
public:
    NoHearthstoneCooldown(): PlayerScript("NoHearthstoneCooldown"), WorldScript("NoHearthstoneCooldown") {}

    bool OnPlayerBeforeTeleport(Player* player, uint32 /*mapid*/, float /*x*/, float /*y*/, float /*z*/, float /*orientation*/, uint32 /*options*/, Unit* /*target*/) override
    {
        ClearHearthstoneCooldown(player);
        return true; 
    }

    void OnPlayerLogin(Player* player) override
    {
        if (sConfigMgr->GetOption<bool>("NoHearthstoneCooldown.Announce", true))
        {
            ChatHandler(player->GetSession()).SendSysMessage("This server is running the |cff4CFF00No Hearthstone cooldown|r module.");
        }
        ClearHearthstoneCooldown(player);
    }

    void OnAfterConfigLoad(bool /*reload*/) override 
    { 
        m_bNHCModuleEnabled = sConfigMgr->GetOption<bool>("NoHearthstoneCooldown.Enable", true);
    }

private:
    void ClearHearthstoneCooldown(Player* player)
    {
        if (m_bNHCModuleEnabled)
        {
            // only clear the cooldowns if the player actually casted one of the hearthstone spells
            bool castingHearthstone = std::any_of(m_nHearthstoneSpellIDs.begin(), m_nHearthstoneSpellIDs.end(),
                [player](uint32 spellId) { return player->FindCurrentSpellBySpellId(spellId) != nullptr; });
            if (castingHearthstone)
            {
                for (uint32 spellId : m_nHearthstoneSpellIDs)
                {
                    // we remove the cooldown from the list of the player current cooldowns
                    player->GetSpellHistory()->ResetCooldown(spellId);
                    // then we clear the cooldown and send an update to the player client
                    player->SendClearCooldown(spellId, player);
                }
            }
        }
    }

    bool m_bNHCModuleEnabled = false;
    // Hearthstone and the items that share its cooldown or teleport home
    static constexpr std::array<uint32, 3> m_nHearthstoneSpellIDs = {
        8690,  // https://www.wowhead.com/wotlk/spell=8690/hearthstone
        75136, // https://www.wowhead.com/wotlk/spell=75136/ethereal-portal (same cooldown category as the Hearthstone)
        39937, // https://www.wowhead.com/wotlk/spell=39937/theres-no-place-like-home
    };
};

// Add all scripts in one
void AddNoHearthstoneCooldownScripts()
{
    new NoHearthstoneCooldown();
}
