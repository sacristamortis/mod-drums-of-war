// Drums of War: the Sentinels hunt whoever of the Horde walks through Ashenvale. Always one alone, always two levels above him.
// No quest ends it.
#include "drums_common.h"
#include "ScriptMgr.h"

namespace
{
using namespace Drums;
constexpr uint32 Ashenvale = 331, Chance = 8;
constexpr uint32 Strike = 11976, Hamstring = 9080;
char const* const Calls[] = { "Blood for Ashenvale!", "You will answer for Cenarius!", "No $r leaves these woods alive!", "The moon has found you!", "Run, $r! I enjoy the chase!", "This forest will be your grave!", "Elune, guide my glaive!", "Your axe has sung its last, $r!" };
char const* const Kills[] = { "Feed the roots, $r.", "The forest is clean again." };
char const* const Falls[] = { "My sisters... will hunt you...", "Elune... I come..." };

struct drums_sentinel : public ScriptedAI
{
    drums_sentinel(Creature* c) : ScriptedAI(c) { }
    ObjectGuid prey; uint32 lost = 0, strike = 5000, hamstring = 9000, look = 0; bool gone = false;
    void MoveInLineOfSight(Unit*) override { }
    bool CanAIAttack(Unit const* who) const override { return !prey || who->GetGUID() == prey || who->GetCharmerOrOwnerGUID() == prey || who->GetVictim() == me; }
    void Vanish(Milliseconds after) { if (gone) return; gone = true; me->SetReactState(REACT_PASSIVE); me->CombatStop(true); me->GetThreatMgr().ClearAllThreat(); me->DespawnOrUnsummon(after); }
    void EnterEvadeMode(EvadeReason) override      // she doesn't walk home. She has none here
    {
        if (gone) return;
        me->CombatStop(true); me->GetThreatMgr().ClearAllThreat(); if (IsEngaged()) EngagementOver(); me->GetMotionMaster()->Clear(); me->GetMotionMaster()->MoveIdle();
    }
    void KilledUnit(Unit* v) override
    {
        if (gone || v->GetGUID() != prey) return;
        if (Player* p = v->ToPlayer()) me->Say(Fill(Kills[urand(0, 1)], p), LANG_UNIVERSAL);
        Vanish(3500ms);
    }
    void JustDied(Unit*) override { me->Say(Falls[urand(0, 1)], LANG_UNIVERSAL); }
    void UpdateAI(uint32 diff) override
    {
        if (gone || !prey) return;
        Player* p = ObjectAccessor::GetPlayer(*me, prey);
        if (!p || !p->IsInWorld() || !p->IsInMap(me)) { Vanish(0ms); return; }
        if (!p->IsAlive()) { Vanish(3500ms); return; }
        if (me->GetVictim() && UpdateVictim())
        {
            lost = 0;
            if (hamstring > diff) hamstring -= diff; else if (me->IsWithinMeleeRange(me->GetVictim())) { DoCastVictim(Hamstring, true); hamstring = urand(14000, 20000); }
            if (strike > diff) strike -= diff; else if (me->IsWithinMeleeRange(me->GetVictim())) { DoCastVictim(Strike, true); strike = urand(7000, 11000); }
            DoMeleeAttackIfReady();
            return;
        }
        // she has lost him
        lost += diff;
        if (lost >= 30000) { std::string const s = Fill("I will find you again, $r.", p); if (p->GetDistance(me) < 150.0f) Tell(p, me, s.c_str(), true); Vanish(1500ms); return; }
        if (look > diff) { look -= diff; return; }
        look = 1000;
        if (me->GetDistance(p) < 45.0f && !p->IsInFlight() && me->CanSeeOrDetect(p) && me->IsWithinLOSInMap(p)) AttackStart(p);
    }
};
class drums_sentinel_script : public CreatureScript { public: drums_sentinel_script() : CreatureScript("drums_sentinel") { } CreatureAI* GetAI(Creature* c) const override { return new drums_sentinel(c); } };

// Not among the Horde's walls, and not in the caves.
bool Hunted(Player* p)
{
    if (p->GetZoneId() != Ashenvale) return false;
    switch (p->GetAreaId()) { case 431: case 2897: case 437: case 2797: case 3177: case 2637: return false; default: break; }
    return p->GetTeamId() == TEAM_HORDE && p->IsAlive() && !p->IsInFlight() && !p->IsUnderWater() && !p->IsInWater() && !p->IsGameMaster() && !p->IsBeingTeleported() && !p->GetTransport() && !p->HealthBelowPct(20);
}
// The quests that begin with their acceptance: whoever has one open is leading somebody.
bool Leading(Player const* p) { for (uint32 q : { Ruul, Torek, Vorsha }) if (p->GetQuestStatus(q) == QUEST_STATUS_INCOMPLETE) return true; return false; }
bool Hunting(Player* p) { Company& k = Of(p); Creature* c = k.huntress ? ObjectAccessor::GetCreature(*p, k.huntress) : nullptr; if (c && c->IsAlive()) return true; k.huntress.Clear(); return false; }
bool Come(Player* p)
{
    Position at; if (Hunting(p) || !Spot(p, frand(15.0f, 20.0f), p->GetOrientation() + float(M_PI), at)) return false;
    Creature* c = Call(p->GetMap(), Huntress, at); drums_sentinel* ai = c ? dynamic_cast<drums_sentinel*>(c->AI()) : nullptr;
    if (!ai) { if (c) c->DespawnOrUnsummon(); return false; }
    Raise(c, uint8(p->GetLevel() + 2)); c->setActive(true); c->SetCorpseDelay(120); c->SetFacingToObject(p); c->SetReactState(REACT_AGGRESSIVE);
    ObjectGuid const prey = p->GetGUID(); Of(p).huntress = c->GetGUID();
    c->Yell(Fill(Calls[urand(0, uint32(std::size(Calls)) - 1)], p), LANG_UNIVERSAL);
    c->m_Events.AddEventAtOffset([c, ai, prey] { ai->prey = prey; Player* p = ObjectAccessor::GetPlayer(*c, prey); if (p && p->IsAlive() && c->IsAlive()) ai->AttackStart(p); }, 900ms);
    return true;
}
class drums_sentinel_player : public PlayerScript
{
public:
    drums_sentinel_player() : PlayerScript("drums_sentinel_player", { PLAYERHOOK_ON_UPDATE }) { }
    struct Clock : DataMap::Base { uint32 timer = 0; };
    void OnPlayerUpdate(Player* p, uint32 diff) override
    {
        if (p->GetMapId() != Kalimdor || !p->IsInWorld()) return;
        Clock& t = *p->CustomData.GetDefault<Clock>("drums_sentinel"); if ((t.timer += diff) < 2000) return;
        t.timer = 0; uint64 const now = Now(); Company& k = Of(p);
        if (Hunting(p)) { k.quiet = now + 10 * Minute; return; }
        if (!Hunted(p)) return;
        if (!k.quiet) k.quiet = now + 3 * Minute;      // whoever has just come gets a moment to look around
        if (now < k.quiet || now < k.minute) return;
        k.minute = now + Minute;
        if (!k.due && urand(1, 100) > Chance) return;
        k.due = Leading(p) || !Come(p);      // no ground to come from here, or he is leading somebody: as soon as she can
        if (k.due) k.minute = now + 5 * Second; else k.quiet = now + 10 * Minute;
    }
};
}
namespace Drums::Test { bool Hunt(Player* p) { return p->GetMapId() == Kalimdor && p->GetZoneId() == Ashenvale && Come(p); } }
void AddSC_drums_sentinel() { new drums_sentinel_script(); new drums_sentinel_player(); }
