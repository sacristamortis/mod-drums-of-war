// Drums of War: what holds the endgame together. The quests that gather others, the dragon whose fire forges the seal, and Loramus
// Thalipedes, whose spell can be seen. And one thing for all people of this module: whoever has a name keeps his face.
#include "drums_common.h"
#include "AllCreatureScript.h"
#include "GameObject.h"
#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "SmartAI.h"

namespace
{
using namespace Drums;
// ================================================================ the quests that gather others
struct { uint32 gathers, wants, credit; } constexpr Gathered[] =
{
    { TwoLoudmouths, Coyotes, CoyoteCredit }, { TwoLoudmouths, AlliancesTwo, AllianceCredit },
    { AtTheBottom, SightDwarves, DwarvesCredit }, { AtTheBottom, SightOfficials, OfficialsCredit }, { AtTheBottom, KingdomsTold, GorshakCredit }, { AtTheBottom, IronLegacy, KeyCredit }
};
void Tick(Player* p) { for (auto const& g : Gathered) if (p->GetQuestStatus(g.gathers) == QUEST_STATUS_INCOMPLETE && Done(p, g.wants) && !Count(p, g.gathers, g.credit)) p->KilledMonsterCredit(g.credit); }

// ================================================================ Loramus Thalipedes: Breaking the Ward
constexpr uint32 Channel = 23017, Enlightened = 12655;
bool Enlighten(Player* p)
{
    Creature* c = p->FindNearestCreature(Loramus, 14.0f); if (!c || c->IsInCombat() || c->GetUInt32Value(UNIT_NPC_EMOTESTATE)) return false;
    ObjectGuid const who = p->GetGUID();
    c->SetFacingToObject(p); c->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_SPELL_CHANNEL_OMNI); c->CastSpell(c, Channel, true);
    for (uint32 i = 1; i <= 3; ++i) c->m_Events.AddEventAtOffset([c, who] { if (Player* p = ObjectAccessor::GetPlayer(*c, who)) if (p->GetDistance(c) < 30.0f) p->CastSpell(p, Enlightened, true); }, Milliseconds(3000 * i));
    c->m_Events.AddEventAtOffset([c, who]
    {
        c->InterruptNonMeleeSpells(false); c->RemoveAurasDueToSpell(Channel); c->SetUInt32Value(UNIT_NPC_EMOTESTATE, 0);
        Player* p = ObjectAccessor::GetPlayer(*c, who); if (!p || !p->IsAlive() || p->GetDistance(c) > 30.0f) return;      // whoever walks away has to come back for it
        c->HandleEmoteCommand(EMOTE_ONESHOT_SPELL_CAST_OMNI); p->CastSpell(p, Enlightened, true);
        if (p->GetQuestStatus(WardBroken) == QUEST_STATUS_INCOMPLETE) p->AreaExploredOrEventHappens(WardBroken);
        c->m_Events.AddEventAtOffset([c] { c->SetFacingTo(c->GetHomePosition().GetOrientation()); }, 6s);
    }, 12s);
    return true;
}

// ================================================================ Emberstrife. When she is almost dead, her fire forges whatever lies before her
constexpr uint32 SealLies = 175321, BlackFlames = 16054;
struct drums_emberstrife : public SmartAI
{
    explicit drums_emberstrife(Creature* c) : SmartAI(c) { }
    uint32 tick = 0, wait = 0;
    bool Needed() const { for (auto const& r : me->GetMap()->GetPlayers()) if (Player const* p = r.GetSource(); p && p->GetDistance(me) < 100.0f && p->GetQuestStatus(SealAscension) == QUEST_STATUS_INCOMPLETE) return true; return false; }
    void DamageTaken(Unit* by, uint32& damage, DamageEffectType type, SpellSchoolMask school) override
    {
        SmartAI::DamageTaken(by, damage, type, school); uint32 const floor = me->CountPctFromMaxHealth(4);
        if (damage && me->GetHealth() < damage + floor && Needed()) damage = me->GetHealth() > floor ? me->GetHealth() - floor : 0;      // as long as somebody needs her fire
    }
    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff); wait = wait > diff ? wait - diff : 0;
        if ((tick += diff) < 500) return;
        tick = 0; if (wait || !me->IsInCombat() || !me->HealthBelowPct(13) || me->HasUnitState(UNIT_STATE_CASTING)) return;
        GameObject* seal = me->FindNearestGameObject(SealLies, 30.0f); if (!seal) return;
        wait = 12000; me->CastSpell(seal->GetPositionX(), seal->GetPositionY(), seal->GetPositionZ(), BlackFlames, true);
        ObjectGuid const id = seal->GetGUID(); Position const at = seal->GetPosition();
        me->m_Events.AddEventAtOffset([this, id, at]      // the forged one takes its place, should the spell itself not have put it there
        {
            if (!me->FindNearestGameObject(175322, 45.0f)) me->SummonGameObject(175322, at.GetPositionX(), at.GetPositionY(), at.GetPositionZ(), at.GetOrientation(), 0, 0, 0, 0, 180);
            if (GameObject* old = me->GetMap()->GetGameObject(id)) old->DespawnOrUnsummon();
        }, 2500ms);
    }
};
class drums_chain_creatures final : public AllCreatureScript
{
public:
    drums_chain_creatures() : AllCreatureScript("drums_chain_creatures") { }
    CreatureAI* GetCreatureAI(Creature* c) const override { return c->GetEntry() == Emberstrife && c->GetMapId() == Kalimdor && c->GetAIName() == "SmartAI" ? new drums_emberstrife(c) : nullptr; }
    // Some faces have a counterpart of the other sex, and the core throws dice for one of the two. Whoever has a single face here is somebody in particular
    void OnCreatureAddWorld(Creature* c) override
    {
        if (c->GetEntry() < 9800000 || c->GetEntry() > 9809999) return;
        auto const& models = c->GetCreatureTemplate()->Models; if (models.size() != 1 || c->GetNativeDisplayId() == models[0].CreatureDisplayID) return;
        c->SetDisplayId(models[0].CreatureDisplayID, models[0].DisplayScale); c->SetNativeDisplayId(models[0].CreatureDisplayID);
        if (CreatureModelInfo const* m = sObjectMgr->GetCreatureModelInfo(models[0].CreatureDisplayID)) c->SetByteValue(UNIT_FIELD_BYTES_0, 2, m->gender);
    }
};
class drums_chain_player final : public PlayerScript
{
public:
    drums_chain_player() : PlayerScript("drums_chain_player", { PLAYERHOOK_ON_UPDATE, PLAYERHOOK_ON_PLAYER_COMPLETE_QUEST, PLAYERHOOK_ON_PLAYER_QUEST_ACCEPT, PLAYERHOOK_ON_QUEST_ABANDON }) { }
    static bool Ours(uint32 q) { return (q >= FlyingGrunt && q <= 130099) || q == Bloodline || q == SealAscension || q == AtTheBottom || q == TwoLoudmouths || q == StonardsSeal; }
    void OnPlayerQuestAccept(Player* p, Quest const* q) override { if (Ours(q->GetQuestId())) p->UpdateObjectVisibility(); }
    void OnPlayerQuestAbandon(Player* p, uint32 q) override { if (Ours(q)) p->UpdateObjectVisibility(); }
    void OnPlayerCompleteQuest(Player* p, Quest const* q) override { if (Ours(q->GetQuestId())) p->UpdateObjectVisibility(); }
    struct Clock : DataMap::Base { uint32 timer = 0; };
    void OnPlayerUpdate(Player* p, uint32 diff) override
    {
        Clock& t = *p->CustomData.GetDefault<Clock>("drums_chain"); if ((t.timer += diff) < 1000) return;
        t.timer = 0; if (!p->IsInWorld() || p->IsBeingTeleported()) return;
        Tick(p);
        if (p->GetMapId() == Kalimdor && p->IsAlive() && !p->IsInCombat() && p->GetQuestStatus(WardBroken) == QUEST_STATUS_INCOMPLETE) Enlighten(p);
    }
};
}
void AddSC_drums_chain() { new drums_chain_creatures(); new drums_chain_player(); }
