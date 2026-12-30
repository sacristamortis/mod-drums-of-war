// Drums of War: standing with the Warsong Outriders and the Thorium Brotherhood. The quests carry their share themselves (quest_template), and all of
// them together lead to Revered. The rest is won by killing: with the tabard of the Outriders on, or in Blackrock Mountain. What a character had
// done before is paid once, when he logs in.
#include "drums_common.h"
#include "drums_reputation.h"
#include "Formulas.h"
#include "Item.h"
#include "ReputationMgr.h"
#include "ScriptMgr.h"
#include "World.h"

namespace
{
using namespace Drums;
constexpr uint32 Outriders = 889, Thorium = 59, Tabard = 19505, Paid = 32;      // Paid: a place of its own among the character's settings
constexpr uint32 BlackrockMountain = 25;
void Give(Player* p, uint32 faction, int32 points) { if (FactionEntry const* f = sFactionStore.LookupEntry(faction)) p->GetReputationMgr().ModifyReputation(f, float(points)); }
bool InTheMountain(Player const* p)
{
    switch (p->GetMapId()) { case 229: case 230: case 409: case 469: return true; case EasternKingdoms: return p->GetZoneId() == BlackrockMountain || p->GetAreaId() == BlackrockMountain; default: return false; }
}
class drums_reputation final : public PlayerScript
{
public:
    drums_reputation() : PlayerScript("drums_reputation", { PLAYERHOOK_ON_LOGIN, PLAYERHOOK_ON_CREATURE_KILL_CREDIT }) { }
    void OnPlayerLogin(Player* p) override
    {
        // without settings of characters nobody could remember that it has been paid
        if (p->GetTeamId(true) != TEAM_HORDE || !sWorld->getBoolConfig(CONFIG_PLAYER_SETTINGS_ENABLED) || p->GetPlayerSetting("mod-drums-of-war", Paid).value) return;
        p->UpdatePlayerSetting("mod-drums-of-war", Paid, 1); int32 outriders = 0, thorium = 0;
        for (Regard const& r : Regards) if (Done(p, r.quest)) (r.faction == Outriders ? outriders : thorium) += r.points;
        if (outriders) Give(p, Outriders, outriders);
        if (thorium) Give(p, Thorium, thorium);
    }
    void OnPlayerCreatureKillCredit(Player* p, Creature* c) override
    {
        if (!p || !c || p->GetTeamId(true) != TEAM_HORDE || c->IsPet() || c->IsTotem() || c->IsCritter() || c->IsTrigger() || c->GetLevel() <= Acore::XP::GetGrayLevel(p->GetLevel())) return;
        bool const strong = c->GetCreatureTemplate()->rank != CREATURE_ELITE_NORMAL;
        if (Item const* worn = p->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TABARD); worn && worn->GetEntry() == Tabard) Give(p, Outriders, strong ? 25 : 10);
        if (InTheMountain(p) && p->GetReputationRank(Thorium) >= REP_REVERED) Give(p, Thorium, strong ? 10 : 5);
    }
};
}
void AddSC_drums_reputation() { new drums_reputation(); }
