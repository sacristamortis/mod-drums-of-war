// Drums of War: what flies over the Burning Steppes. It hunts whoever walks there in the open, for a little while, and burns whatever stands around him.
// Nobody can kill it. One can only keep moving. It does the burning itself, without fighting anybody, so that whoever runs from it can still mount.
#include "drums_common.h"
#include "CellImpl.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "ScriptMgr.h"

namespace
{
using namespace Drums;
constexpr uint32 Chance = 8, Roar = 7274, Shriek = 3525, BreathKit = 4450, Flames = 2121;
constexpr float Burst = 5.0f, Singe = 9.0f;
constexpr uint32 HuntFor = 40000;

// In the open. Not in the mountain, in a cave, in Flame Crest, at Morgan's Vigil or in the Stronghold.
bool Open(Player const* p)
{
    if (!p->IsInWorld() || p->GetMapId() != EasternKingdoms || p->GetZoneId() != BurningSteppes) return false;
    switch (p->GetAreaId()) { case 251: case 252: case 254: case 2418: return false; default: break; }
    return p->IsOutdoors() && !p->IsInFlight() && !p->IsInWater() && !p->IsUnderWater() && !p->IsBeingTeleported() && !p->GetTransport();
}
bool Prey(Player const* p)
{
    if (p->GetTeamId() != TEAM_HORDE || !p->IsAlive() || p->IsGameMaster() || p->HealthBelowPct(20) || Done(p, LordOfBlackrock) || p->GetQuestStatus(GrarkLed) == QUEST_STATUS_INCOMPLETE || !Open(p)) return false;
    Company const* k = p->CustomData.Get<Company>("drums_company"); return !k || (!k->known && !k->alarm && Now() > k->talked + 45 * Second);
}
struct drums_wings : public ScriptedAI
{
    explicit drums_wings(Creature* c) : ScriptedAI(c) { me->SetReactState(REACT_PASSIVE); }
    ObjectGuid prey; uint32 time = 0, fly = 0, breath = 3500, tick = 0; float around = 0.0f; bool leaving = false; Position last;
    struct Patch { Position at; uint32 burst, end; }; std::vector<Patch> patches; GuidSet scorched;
    void AttackStart(Unit*) override { }
    void MoveInLineOfSight(Unit*) override { }
    void EnterEvadeMode(EvadeReason) override { }
    bool CanAIAttack(Unit const*) const override { return false; }
    void DamageTaken(Unit*, uint32& damage, DamageEffectType, SpellSchoolMask) override { if (me->HealthBelowPct(60)) damage = 0; }
    void FlyTo(float x, float y, float z, float speed) { Movement::MoveSplineInit init(me); init.MoveTo(x, y, z, false); init.SetFly(); init.SetVelocity(speed); init.Launch(); }
    float Ground(float x, float y, float z) const { float const g = me->GetMap()->GetHeight(me->GetPhaseMask(), x, y, z + 25.0f, true, 90.0f); return std::isfinite(g) && std::abs(g - z) < 60.0f ? g : z; }
    void Leave()
    {
        if (leaving) return;
        leaving = true; float const o = me->GetOrientation(); FlyTo(me->GetPositionX() + std::cos(o) * 130.0f, me->GetPositionY() + std::sin(o) * 130.0f, me->GetPositionZ() + 75.0f, 24.0f); me->DespawnOrUnsummon(9s);
    }
    void Breathe(Player* p)
    {
        me->SendPlaySpellVisual(BreathKit); Position at = p->GetPosition(); at.m_positionZ = Ground(at.GetPositionX(), at.GetPositionY(), at.GetPositionZ() - 20.0f); if (std::abs(at.GetPositionZ() - p->GetPositionZ()) > 8.0f) at.m_positionZ = p->GetPositionZ();
        patches.push_back({ at, time + 900, time + 8900 });
        if (Creature* fire = Call(me->GetMap(), BurningGround, at))
        {
            fire->DespawnOrUnsummon(11s);
            fire->m_Events.AddEventAtOffset([fire] { fire->CastSpell(fire->GetPositionX(), fire->GetPositionY(), fire->GetPositionZ(), Flames, true); }, 700ms);
        }
    }
    // Percent of his life. A beast loses more of it than the player does.
    void Burn(Unit* u, float share)
    {
        if (Player* p = u->ToPlayer()) { if (!p->IsGameMaster()) p->EnvironmentalDamage(DAMAGE_FIRE, std::max<uint32>(1, uint32(p->GetMaxHealth() * share))); return; }
        Creature* c = u->ToCreature(); if (!c || c == me || c->IsPet() || c->IsTotem() || c->IsTrigger() || c->IsInEvadeMode() || c->GetCreatureTemplate()->rank >= 2 || c->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_NPC)) return;
        if (c->GetUInt32Value(UNIT_NPC_FLAGS) || c->GetCharmerOrOwnerGUID() || (c->ToTempSummon() && c->ToTempSummon()->GetSummonerGUID().IsPlayer())) return;
        Unit::DealDamage(c, c, std::max<uint32>(1, uint32(c->GetMaxHealth() * share * (c->GetCreatureTemplate()->rank ? 0.8f : 1.8f))), nullptr, SELF_DAMAGE, SPELL_SCHOOL_MASK_FIRE, nullptr, false);
    }
    void Fire(Position const& at, float range, float share, float outer, float less, bool once)
    {
        std::list<Unit*> all; Acore::AnyUnitInObjectRangeCheck check(me, 120.0f); Acore::UnitListSearcher<Acore::AnyUnitInObjectRangeCheck> search(me, all, check); Cell::VisitObjects(me, search, 120.0f);
        for (Unit* u : all) if (u->IsAlive() && (!once || !scorched.count(u->GetGUID())) && std::abs(u->GetPositionZ() - at.GetPositionZ()) < 7.0f) { float const d = u->GetExactDist2d(&at); if (d <= range) { if (once) scorched.insert(u->GetGUID()); Burn(u, share); } else if (d <= outer) Burn(u, less); }
    }
    void UpdateAI(uint32 diff) override
    {
        if (!prey) return;
        time += diff;
        // what is burning burns on, also when it has left
        for (Patch& f : patches) if (f.burst && time >= f.burst) { f.burst = 0; Fire(f.at, Burst, 0.14f, Singe, 0.03f, false); }
        if ((tick += diff) >= 1000)
        {
            tick = 0; std::erase_if(patches, [this](Patch const& f) { return time >= f.end; });
            scorched.clear(); for (Patch const& f : patches) if (!f.burst) Fire(f.at, 4.5f, 0.04f, 0.0f, 0.0f, true);
        }
        if (leaving) return;
        Player* p = ObjectAccessor::GetPlayer(*me, prey);
        if (!p || !p->IsInMap(me) || !p->IsAlive() || !Open(p) || p->GetDistance(me) > 200.0f || time >= HuntFor) { Leave(); return; }
        if (fly > diff) fly -= diff;
        else
        {
            // behind him while he runs, around him when he stands
            fly = 450; float const dx = p->GetPositionX() - last.GetPositionX(), dy = p->GetPositionY() - last.GetPositionY(), step = std::sqrt(dx * dx + dy * dy); last = p->GetPosition();
            float const pace = step < 25.0f ? step / 0.45f : 0.0f;
            if (pace > 2.0f) around = std::atan2(dy, dx) + float(M_PI); else around = Position::NormalizeOrientation(around + 0.38f);
            float const x = p->GetPositionX() + (pace > 2.0f ? dx / step * pace : 0.0f) + std::cos(around) * 13.0f, y = p->GetPositionY() + (pace > 2.0f ? dy / step * pace : 0.0f) + std::sin(around) * 13.0f;
            float const z = std::max({ p->GetPositionZ(), Ground(x, y, p->GetPositionZ()), Ground(me->GetPositionX(), me->GetPositionY(), p->GetPositionZ()) }) + 12.0f, far = me->GetExactDist(x, y, z);
            if (far > 1.5f) FlyTo(x, y, z, std::clamp(far / 0.9f, 7.0f, 38.0f));
        }
        if (breath > diff) { breath -= diff; return; }
        if (me->GetExactDist2d(p) > 45.0f) { breath = 500; return; }
        breath = urand(4200, 5000); Breathe(p);
    }
};
class drums_wings_script : public CreatureScript { public: drums_wings_script() : CreatureScript("drums_wings") { } CreatureAI* GetAI(Creature* c) const override { return new drums_wings(c); } };
bool Hunting(Player* p) { Company& k = Of(p); if (k.wings && ObjectAccessor::GetCreature(*p, k.wings)) return true; k.wings.Clear(); return false; }
void Come(Player* p)
{
    float const a = p->GetOrientation() + float(M_PI) + frand(-0.6f, 0.6f);
    Creature* c = Call(p->GetMap(), Umbrion, { p->GetPositionX() + std::cos(a) * 85.0f, p->GetPositionY() + std::sin(a) * 85.0f, p->GetPositionZ() + 48.0f, Position::NormalizeOrientation(a + float(M_PI)) }); drums_wings* ai = c ? dynamic_cast<drums_wings*>(c->AI()) : nullptr;
    if (!ai) { if (c) c->DespawnOrUnsummon(); return; }
    c->setActive(true); c->SetVisibilityDistanceOverride(VisibilityDistanceType::Large); c->SetCanFly(true); c->SetDisableGravity(true); c->DespawnOrUnsummon(75s);
    ai->last = p->GetPosition(); ai->prey = p->GetGUID(); Of(p).wings = c->GetGUID(); c->PlayDirectSound(Shriek, p);
}
class drums_wings_player : public PlayerScript
{
public:
    drums_wings_player() : PlayerScript("drums_wings_player", { PLAYERHOOK_ON_UPDATE }) { }
    struct Clock : DataMap::Base { uint32 timer = 0; };
    void OnPlayerUpdate(Player* p, uint32 diff) override
    {
        if (p->GetMapId() != EasternKingdoms || !p->IsInWorld()) return;
        Clock& t = *p->CustomData.GetDefault<Clock>("drums_wings"); if ((t.timer += diff) < 1000) return;
        t.timer = 0; if (p->GetZoneId() != BurningSteppes) return;
        uint64 const now = Now(); Company& k = Of(p);
        if (k.roar) { if (now < k.roar) return; k.roar = 0; if (p->IsAlive() && Open(p)) Come(p); return; }
        if (Hunting(p)) { k.calm = now + 10 * Minute; return; }
        if (!Prey(p)) return;
        if (!k.calm) k.calm = now + 3 * Minute;      // whoever has just come gets a moment to look around
        if (now < k.calm || now < k.next) return;
        k.next = now + Minute; if (urand(1, 100) > Chance) return;
        p->PlayDirectSound(Roar, p); k.roar = now + urand(4500, 6500); k.calm = now + 10 * Minute;
    }
};
}
namespace Drums::Test { bool Wings(Player* p) { if (p->GetMapId() != EasternKingdoms || !p->IsAlive() || !Open(p) || Hunting(p)) return false; p->PlayDirectSound(Roar, p); Of(p).roar = Now() + 5 * Second; return true; } }
void AddSC_drums_wings() { new drums_wings_script(); new drums_wings_player(); }
