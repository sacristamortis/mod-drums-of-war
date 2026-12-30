// What the module needs from others: the shared core (mod-cornerstone), and mod-individual-progression.
// The core's table is looked up first, because a query on a table that does not exist ends the server.
//
// Experience: Individual Progression keeps the experience of quests in a table of its own and rebuilds it with its updates. So this
// module gives the experience of its quests itself, by the same rule.
#include "drums_experience.h"
#include "DatabaseEnv.h"
#include "Log.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
namespace
{
constexpr uint32 Needed = 10000;      // Cornerstone 1.0.0
class drums_core_check final : public WorldScript
{
public:
    drums_core_check() : WorldScript("drums_core_check", { WORLDHOOK_ON_STARTUP }) { }
    void OnStartup() override
    {
        QueryResult there = WorldDatabase.Query("SELECT COUNT(*) FROM information_schema.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'campaign_core'");
        if (!there || !there->Fetch()[0].Get<uint64>()) { LOG_ERROR("module", "Drums of War needs mod-cornerstone, and it is not installed."); return; }
        QueryResult r = WorldDatabase.Query("SELECT version, number FROM campaign_core");
        if (!r || r->Fetch()[1].Get<uint32>() < Needed) LOG_ERROR("module", "Drums of War needs mod-cornerstone 1.0.0 or newer. Installed: {}.", r ? r->Fetch()[0].Get<std::string>() : "none");
        else LOG_INFO("module", "Drums of War 0.7.0, on Cornerstone {}", r->Fetch()[0].Get<std::string>());
    }
};
class drums_experience final : public PlayerScript
{
public:
    drums_experience() : PlayerScript("drums_experience", { PLAYERHOOK_ON_QUEST_COMPUTE_EXP }) { }
    void OnPlayerQuestComputeXP(Player* p, Quest const* q, uint32& xp) override
    {
        if (!p || !q || !xp) return;
        for (Drums::Experience const& e : Drums::Values)
            if (e.quest == q->GetQuestId())
            {
                if (uint32 const full = q->XPValue(q->GetQuestLevel() == -1 ? p->GetLevel() : uint8(q->GetQuestLevel()))) xp = uint32(double(xp) * e.value / full);      // what the server's rates and his level have made of it stays in force
                return;
            }
    }
};
}
void AddSC_drums_core() { new drums_core_check(); new drums_experience(); }
