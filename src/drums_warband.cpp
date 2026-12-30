// Drums of War: who follows the player into Blackrock Spire, the Molten Core and Blackwing Lair. Each people sends the one who has fought beside
// him: if the last of that one's quests is done, and if his people revere the player. Nobody of them ever starts a fight. The healer only heals.
#include "drums_common.h"
#include "ObjectMgr.h"
#include "ReputationMgr.h"
#include "ScriptMgr.h"

namespace
{
using namespace Drums;
// quest: the last one. theirs: the last one, if the mod that goes on telling about them is installed. away, side: where he walks
struct Member { uint32 entry, faction, quest, theirs; float away, side; char const* greets; };
Member const Members[BandSize] =
{
    { 9800134, 76, NewAllies, 0, 2.6f, 2.0f, "You didn't think that I'd let you go in there without me, did you?" },
    { 9800135, 81, 880, 0, 5.0f, 3.1f, "The earth beneath this mountain cries out, $n. I will walk with you, and I will keep you on your feet." },
    { 9800136, 530, 3822, 0, 2.6f, 4.3f, "I haven't hit anything since Dreadmaul Rock. Get me in there!" },
    { 9800137, 68, 430, 99682, 4.0f, 3.7f, "Go on, $n. By the time they notice me, it won't matter to them anymore." },
    { 9800138, 911, 9255, 121172, 5.0f, 2.5f, "I came to see what grows in a place like this. Nothing so far!" },
};
constexpr uint32 Tonga60 = 9800135, Quinn60 = 9800137, Mirveda60 = 9800138;
constexpr uint32 HealingTouch = 25297, Regrowth = 9858, Rejuvenation = 25299, Wrath = 9912;
constexpr TriggerCastFlags Free = TRIGGERED_IGNORE_POWER_AND_REAGENT_COST;      // nobody here runs out of mana
bool Goes(uint32 map) { return map == SpireMap || map == 409 || map == 469; }
bool Sends(Player const* p, Member const& m)
{
    uint32 const last = m.theirs && sObjectMgr->GetQuestTemplate(m.theirs) ? m.theirs : m.quest;
    return Done(p, last) && p->GetReputationRank(m.faction) >= REP_REVERED;
}
struct drums_warband : public ScriptedAI
{
    explicit drums_warband(Creature* c) : ScriptedAI(c) { OneOfHis(c); me->SetReactState(REACT_DEFENSIVE); for (uint32 i = 0; i < BandSize; ++i) if (Members[i].entry == c->GetEntry()) mine = i; }
    uint32 mine = 0, away = 0, rest = 0, look = 0, wait = 0, calm = 0; bool gone = false, down = false;
    bool Healer() const { return me->GetEntry() == Tonga60; }
    Player* Master() const { TempSummon* t = me->ToTempSummon(); return t && t->GetSummonerGUID().IsPlayer() ? ObjectAccessor::GetPlayer(*me, t->GetSummonerGUID()) : nullptr; }
    void Vanish() { if (gone) return; gone = true; if (Player* p = Master()) if (Of(p).band[mine] == me->GetGUID()) Of(p).band[mine].Clear(); me->DespawnOrUnsummon(); }
    void AttackStart(Unit* who) override
    {
        if (down || Healer() || !who) return;
        me->SetHomePosition(me->GetPosition()); if (!me->Attack(who, me->GetEntry() != Mirveda60)) return;
        if (me->GetEntry() == Mirveda60) me->GetMotionMaster()->MoveChase(who, ChaseRange(5.0f, 26.0f)); else if (me->GetEntry() == Quinn60) me->GetMotionMaster()->MoveChase(who, std::nullopt, ChaseAngle(float(M_PI), 0.8f)); else me->GetMotionMaster()->MoveChase(who);
    }
    void MoveInLineOfSight(Unit*) override { }
    void EnterEvadeMode(EvadeReason) override { Leave(); }
    void Leave() { me->CombatStop(true); me->GetThreatMgr().ClearAllThreat(); if (IsEngaged()) EngagementOver(); }
    // Whoever falls lies there until the fight is over.
    void DamageTaken(Unit*, uint32& damage, DamageEffectType, SpellSchoolMask) override
    {
        if (down) { damage = 0; return; }
        if (damage < me->GetHealth()) return;
        damage = me->GetHealth() - 1; down = true;
        me->m_Events.AddEventAtOffset([this]
        {
            if (!down) return;
            me->InterruptNonMeleeSpells(true); me->RemoveAllAuras(); Leave(); me->GetMotionMaster()->Clear(); me->GetMotionMaster()->MoveIdle(); me->StopMoving(); me->SetImmuneToAll(true, true); me->SetStandState(UNIT_STAND_STATE_DEAD);
        }, 1ms);
    }
    void Rise() { down = false; calm = 0; me->SetImmuneToAll(false); me->SetStandState(UNIT_STAND_STATE_STAND); me->SetHealth(me->CountPctFromMaxHealth(50)); me->SetReactState(REACT_DEFENSIVE); }
    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType, SpellSchoolMask) override      // what they kill is his
    {
        Creature* c = victim ? victim->ToCreature() : nullptr; Player* p = Master(); if (!c || !p || !damage || !p->IsInMap(c)) return;
        if (!c->hasLootRecipient()) c->SetLootRecipient(p);
        if (c->isTappedBy(p)) c->LowerPlayerDamageReq(std::min(damage, c->GetHealth()));
    }
    bool Foe(Unit* u) const
    {
        Creature* c = u ? u->ToCreature() : nullptr;
        return c && c->IsAlive() && c->GetEntry() != DorgunBridge && !c->IsInEvadeMode() && !c->IsImmuneToNPC() && !c->HasUnitFlag(UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE) && me->GetDistance(c) < 60.0f && c->IsInCombat() && !c->HasBreakableByDamageCrowdControlAura() && me->IsValidAttackTarget(c);
    }
    // What the player strikes. If he strikes nobody, whoever strikes him, and last whoever strikes one of us.
    Unit* Next(Player* p) const
    {
        if (Unit* v = p->GetVictim()) if (Foe(v)) return v;
        if (Unit* v = ObjectAccessor::GetUnit(*p, p->GetTarget())) if (p->IsHostileTo(v) && v->IsInCombatWith(p) && Foe(v)) return v;
        Unit* mine = me->GetVictim(); if (mine && Foe(mine) && mine->IsInCombatWith(p)) return mine;
        for (auto const& [guid, ref] : p->GetCombatManager().GetPvECombatRefs()) { Unit* u = ref->GetOther(p); if (u->GetVictim() == p && Foe(u)) return u; }
        for (ObjectGuid const& g : Of(p).band) if (g) if (Creature* c = ObjectAccessor::GetCreature(*me, g)) for (Unit* u : c->getAttackers()) if (Foe(u)) return u;
        return nullptr;
    }
    void Strike(uint32 diff)
    {
        Unit* v = me->GetVictim(); if (!v || me->HasUnitState(UNIT_STATE_CASTING | UNIT_STATE_LOST_CONTROL)) return;
        if (me->GetEntry() == Mirveda60)
        {
            wait = wait > diff ? wait - diff : 0; if (wait || !me->IsWithinDistInMap(v, 30.0f) || !me->IsWithinLOSInMap(v)) return;
            wait = 3600; if (me->isMoving()) me->StopMoving(); me->CastSpell(v, Wrath, Free); return;
        }
        if (!me->IsWithinMeleeRange(v)) { if (me->isMoving()) { away = 0; return; } if ((away += diff) >= 1500) { away = 0; me->GetMotionMaster()->Clear(); me->GetMotionMaster()->MoveChase(v); } return; }
        away = 0; if (!me->isAttackReady()) return;
        if (!me->HasInArc(2.4f, v)) me->SetInFront(v);
        me->AttackerStateUpdate(v); me->resetAttackTimer();
    }
    // True while he is busy with it
    bool Heal(Player* p, uint32 diff)
    {
        if (me->HasUnitState(UNIT_STATE_CASTING)) return true;
        wait = wait > diff ? wait - diff : 0; if (wait || me->HasUnitState(UNIT_STATE_LOST_CONTROL)) return false;
        Unit* who = p->GetHealthPct() < 88.0f ? static_cast<Unit*>(p) : nullptr; float worst = who ? p->GetHealthPct() - 12.0f : 75.0f;      // the player first
        for (ObjectGuid const& g : Of(p).band) if (g) if (Creature* c = ObjectAccessor::GetCreature(*me, g)) if (c->IsAlive() && c->getStandState() != UNIT_STAND_STATE_DEAD && c->GetHealthPct() < worst) { who = c; worst = c->GetHealthPct(); }
        if (!who) return false;
        if (me->GetDistance(who) > 38.0f || !me->IsWithinLOSInMap(who)) return false;      // he has to come closer first
        bool const has = who->HasAura(Rejuvenation, me->GetGUID()); uint32 const spell = !has ? Rejuvenation : who->GetHealthPct() > 70.0f ? 0 : who->GetHealthPct() < 40.0f ? Regrowth : HealingTouch;
        if (!spell) { wait = 500; return false; }
        if (spell != Rejuvenation) { me->GetMotionMaster()->Clear(); me->GetMotionMaster()->MoveIdle(); me->StopMoving(); }
        me->SetFacingToObject(who); me->CastSpell(who, spell, Free); wait = 1600; return spell != Rejuvenation;
    }
    void Follow(Player* p)
    {
        Member const& m = Members[mine];
        float const speed = std::max(1.15f, p->GetSpeed(MOVE_RUN) / 7.0f * 1.05f) * (p->GetDistance(me) > 14.0f ? 1.35f : 1.0f); if (std::abs(me->GetSpeedRate(MOVE_RUN) - speed) > 0.05f) me->SetSpeed(MOVE_RUN, speed);
        if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE) { me->SetWalk(false); me->GetMotionMaster()->Clear(); me->GetMotionMaster()->MoveFollow(p, m.away, m.side); }
    }
    void UpdateAI(uint32 diff) override
    {
        if (gone) return;
        Player* p = Master(); if (!p || !p->IsInWorld() || !p->IsInMap(me) || !p->IsAlive() || !Goes(p->GetMapId())) { Vanish(); return; }
        bool const fight = p->IsInCombat();
        if (down) { if (fight) { calm = 0; return; } if ((calm += diff) >= 3000) Rise(); return; }
        // the bridge is a matter between two
        if (Creature* d = me->FindNearestCreature(DorgunBridge, 70.0f)) if (d->IsInCombat()) { if (me->GetVictim() || me->HasUnitState(UNIT_STATE_CASTING)) { me->InterruptNonMeleeSpells(true); Leave(); } if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != IDLE_MOTION_TYPE) { me->GetMotionMaster()->Clear(); me->GetMotionMaster()->MoveIdle(); me->StopMoving(); me->SetFacingToObject(d); } return; }
        if (!fight && (rest += diff) >= 2000) { rest = 0; if (me->GetHealth() < me->GetMaxHealth()) me->ModifyHealth(int32(me->CountPctFromMaxHealth(8))); }
        if (Healer())
        {
            if (Heal(p, diff)) return;
            if (!fight && me->IsInCombat() && me->GetThreatMgr().IsThreatListEmpty(true)) Leave();
        }
        else
        {
            if ((look += diff) >= 700 || !me->GetVictim()) { look = 0; Unit* u = p->GetDistance(me) < 55.0f ? Next(p) : nullptr; if (!u) { if (me->GetVictim() || (me->IsInCombat() && me->GetThreatMgr().IsThreatListEmpty(true))) Leave(); } else if (u != me->GetVictim()) AttackStart(u); }
            if (me->GetVictim()) { Strike(diff); return; }
        }
        if (p->GetDistance(me) > 50.0f && !p->IsFalling()) { me->NearTeleportTo(p->GetPositionX(), p->GetPositionY(), p->GetPositionZ(), p->GetOrientation()); me->GetMotionMaster()->Clear(); return; }
        Follow(p);
    }
};
class drums_warband_script : public CreatureScript { public: drums_warband_script() : CreatureScript("drums_warband") { } CreatureAI* GetAI(Creature* c) const override { return new drums_warband(c); } };
class drums_warband_player : public PlayerScript
{
public:
    drums_warband_player() : PlayerScript("drums_warband_player", { PLAYERHOOK_ON_UPDATE }) { }
    struct Clock : DataMap::Base { uint32 timer = 0; };
    void OnPlayerUpdate(Player* p, uint32 diff) override
    {
        if (!Goes(p->GetMapId()) || !p->IsInWorld() || p->IsBeingTeleported() || p->GetTeamId() != TEAM_HORDE) return;
        Clock& t = *p->CustomData.GetDefault<Clock>("drums_warband"); if ((t.timer += diff) < 1500) return;
        t.timer = 0; if (!p->IsAlive() || p->IsGameMaster() || p->IsFalling()) return;
        Company& k = Of(p); if (k.greeted != p->GetInstanceId()) { k.greeted = p->GetInstanceId(); k.spoken = 0; }
        uint32 n = 0;
        for (uint32 i = 0; i < BandSize; ++i)
        {
            Member const& m = Members[i]; if (k.band[i]) { Creature* c = ObjectAccessor::GetCreature(*p, k.band[i]); if (c) { if (p->GetDistance(c) > 90.0f && !p->IsInCombat()) c->NearTeleportTo(p->GetPositionX(), p->GetPositionY(), p->GetPositionZ(), p->GetOrientation()); continue; } k.band[i].Clear(); }
            if (p->IsInCombat() || !Sends(p, m)) continue;
            float const a = p->GetOrientation() + m.side; float x = p->GetPositionX(), y = p->GetPositionY(), z = p->GetPositionZ(); p->GetNearPoint(p, x, y, z, 0.5f, 2.5f, a); if (std::abs(z - p->GetPositionZ()) > 3.0f) { x = p->GetPositionX(); y = p->GetPositionY(); z = p->GetPositionZ(); }
            Creature* c = p->SummonCreature(m.entry, x, y, z, p->GetOrientation(), TEMPSUMMON_MANUAL_DESPAWN); if (!c) continue;
            CreatureTemplate const* tpl = c->GetCreatureTemplate(); Raise(c, std::clamp<uint8>(p->GetLevel(), tpl->minlevel, tpl->minlevel + 5)); k.band[i] = c->GetGUID();
            if (k.spoken >> i & 1) continue;
            k.spoken |= 1u << i; ObjectGuid const who = p->GetGUID(); c->m_Events.AddEventAtOffset([c, who, i] { if (Player* p = ObjectAccessor::GetPlayer(*c, who)) if (!c->IsInCombat()) { c->SetFacingToObject(p); Speak(c, Fill(Members[i].greets, p).c_str(), EMOTE_ONESHOT_TALK); } }, Milliseconds(1500 + 4200 * n++));
        }
    }
};
}
void AddSC_drums_warband() { new drums_warband_script(); new drums_warband_player(); }
