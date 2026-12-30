// Drums of War: the Bloodfury. They fall upon Sun Rock Retreat as long as their nest stands, and Sister Riven gathers what is left of them in the Charred Vale.
#include "drums_common.h"
#include "ScriptMgr.h"

namespace
{
using namespace Drums;
Position const Camp{ 925.3f, 940.9f, 105.6f, 0.0f };
Position const Landing[] = { { 940.93866f, 913.45325f, 104.43233f, 1.5305827f }, { 945.05206f, 1052.1676f, 105.021736f, 4.2048635f } };
Position const Ring[] = { { 656.94006f, 1796.6382f, -13.272158f }, { 638.96625f, 1791.5874f, -13.229914f }, { 617.095f, 1801.6952f, -11.572793f }, { 608.40015f, 1825.0487f, -10.110825f }, { 609.3242f, 1850.5037f, -9.634444f }, { 627.61725f, 1851.9983f, -11.187872f }, { 649.1942f, 1838.9801f, -14.4704075f }, { 655.98175f, 1817.0754f, -14.328127f } };
void FlyTo(Creature* c, float x, float y, float z, float speed) { Movement::MoveSplineInit init(c); init.MoveTo(x, y, z, false); init.SetFly(); init.SetVelocity(speed); init.Launch(); }
void Aloft(Creature* c) { c->SetReactState(REACT_PASSIVE); c->SetDisableGravity(true); c->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC); }
void FlyOff(Creature* c) { c->CombatStop(true); Aloft(c); float const a = float(rand_norm()) * 6.28f; FlyTo(c, c->GetPositionX() + std::cos(a) * 90.0f, c->GetPositionY() + std::sin(a) * 90.0f, c->GetPositionZ() + 60.0f, 13.0f); c->DespawnOrUnsummon(8s); }
// Round and round over the nest, from this point of the ring on
void Circle(Creature* c, uint32 from, float up, bool back)
{
    Movement::PointsArray path; path.push_back(G3D::Vector3(c->GetPositionX(), c->GetPositionY(), c->GetPositionZ()));
    for (uint32 i = 1; i <= std::size(Ring); ++i) { Position const& a = Ring[(from + (back ? std::size(Ring) - i : i)) % std::size(Ring)]; path.push_back(G3D::Vector3(a.GetPositionX(), a.GetPositionY(), a.GetPositionZ() + up)); }
    Movement::MoveSplineInit init(c); init.MovebyPath(path); init.SetFly(); init.SetSmooth(); init.SetCyclic(); init.SetVelocity(8.0f); init.Launch();
}

// ================================================================ the last nest
struct drums_riven : public ScriptedAI
{
    explicit drums_riven(Creature* c) : ScriptedAI(c) { }
    ObjectGuid who; std::vector<ObjectGuid> flock; bool above = false, over = false; uint32 stage = 0, time = 0, tick = 0, lash = 2000, spike = 6000;
    bool CanBeSeen(Player const* p) override { return p->IsGameMaster() || p->GetGUID() == who; }
    void Reset() override { lash = 2000; spike = 6000; }
    void MoveInLineOfSight(Unit* u) override { if (!above) ScriptedAI::MoveInLineOfSight(u); }
    void EnterEvadeMode(EvadeReason why) override { if (!above && !over) ScriptedAI::EnterEvadeMode(why); }
    void Darsok(char const* text, Milliseconds after) { me->m_Events.AddEventAtOffset([this, text] { if (Player* p = ObjectAccessor::GetPlayer(*me, who)) if (Creature* d = p->FindNearestCreature(DarsokFights, 60.0f)) Speak(d, text, 0, true); }, after); }
    void Begin(Player* p)
    {
        who = p->GetGUID(); above = true; Aloft(me); me->setActive(true); Circle(me, 0, 12.0f, false); static constexpr uint32 kinds[] = { 4024, 4022, 4023, 4027, 4026, 4024, 4022 };
        for (uint32 i = 0; i < std::size(kinds); ++i)
        {
            Position at = Ring[(i + 1) % 8]; float const up = 9.0f + 1.7f * i; at.m_positionZ += up; Creature* c = Call(me->GetMap(), kinds[i], at); if (!c) continue;
            Aloft(c); c->setActive(true); Circle(c, (i + 1) % 8, up, i % 2); flock.push_back(c->GetGUID());
        }
    }
    void Fail() { if (over) return; over = true; for (ObjectGuid const& id : flock) if (Creature* c = me->GetMap()->GetCreature(id)) FlyOff(c); if (me->IsAlive()) FlyOff(me); }
    // How many of those who came down are still alive
    uint32 Below() const { uint32 n = 0; for (uint32 e : { 4022, 4023, 4024, 4025 }) for (Creature* c : Around(me, e, 90.0f)) if (c->IsAlive() && c->IsSummon() && !c->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE)) ++n; return n; }
    void Down(Player* p, uint32 one, uint32 two, Milliseconds after)
    {
        ObjectGuid const id = p->GetGUID();
        me->m_Events.AddEventAtOffset([this, id, one, two] { Player* p = ObjectAccessor::GetPlayer(*me, id); Position at; if (over || !p || !p->IsAlive()) return; if (!Spot(p, 9.0f, p->GetOrientation() + frand(-1.2f, 1.2f), at)) at = p->GetPosition(); Dive(p, at, one, two); }, after);
    }
    void Land(Player* p)
    {
        me->Yell("I will drink your blood!", LANG_UNIVERSAL); Position at = NestAt; if (p->GetExactDist2d(&NestAt) > 28.0f) { Position b; if (Spot(p, 9.0f, p->GetAbsoluteAngle(&NestAt), b)) at = b; }
        float const z = me->GetMap()->GetHeight(1, at.GetPositionX(), at.GetPositionY(), at.GetPositionZ() + 6.0f, true, 20.0f); if (std::isfinite(z)) at.m_positionZ = z;
        me->StopMoving(); FlyTo(me, at.GetPositionX(), at.GetPositionY(), at.GetPositionZ(), 14.0f); me->SetHomePosition(at);
        me->m_Events.AddEventAtOffset([this]
        {
            if (over) return;
            above = false; me->SetDisableGravity(false); me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC); me->SetReactState(REACT_AGGRESSIVE); DoCastSelf(184, true);
            if (Player* p = ObjectAccessor::GetPlayer(*me, who)) if (p->IsAlive()) AttackStart(p);
        }, Milliseconds(uint32(me->GetExactDist(&at) / 14.0f * 1000.0f) + 200));
    }
    void JustDied(Unit*) override
    {
        if (over) return;
        over = true; me->SetCorpseDelay(600); std::vector<ObjectGuid> const all = flock; Map* m = me->GetMap(); uint32 n = 0;
        for (ObjectGuid const& id : all) if (Creature* c = m->GetCreature(id)) { c->m_Events.AddEventAtOffset([c] { FlyOff(c); }, Milliseconds(1200 + 350 * n)); ++n; }
        for (uint32 e : { 4022, 4023, 4024, 4025 }) for (Creature* c : Around(me, e, 90.0f)) if (c->IsAlive() && c->IsSummon() && !c->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE)) FlyOff(c);
        if (Player* p = ObjectAccessor::GetPlayer(*me, who)) if (Creature* d = p->FindNearestCreature(DarsokFights, 60.0f)) d->m_Events.AddEventAtOffset([d] { Speak(d, "That's right! Fly! And don't come back!", 0, true); }, 3s);
    }
    void UpdateAI(uint32 diff) override
    {
        if (over || !who) return;
        time += diff;
        if ((tick += diff) >= 1000)
        {
            tick = 0; Player* p = ObjectAccessor::GetPlayer(*me, who);
            if (!p || !p->IsInWorld() || !p->IsAlive() || !p->IsInMap(me) || p->GetExactDist2d(&NestAt) > 110.0f || p->GetQuestStatus(LastNest) != QUEST_STATUS_INCOMPLETE) { Fail(); return; }
            switch (stage)
            {
                case 0: if (time < 2000) break; ++stage; time = 0; Darsok("Come down here, you overgrown chicken!", 100ms); me->m_Events.AddEventAtOffset([this] { me->Yell("The vale is ours! Tear them to pieces, sisters!", LANG_UNIVERSAL); }, 4s); Down(p, 4024, 4022, 6s); Down(p, 4023, 4022, 11s); break;
                case 1: if (time < 16000 || (Below() && time < 70000)) break; ++stage; time = 0; Darsok("More of them? Good!", 2500ms); Down(p, 4024, 4023, 1s); Down(p, 4025, 4024, 6s); break;
                case 2: if (time < 11000 || (Below() && time < 70000)) break; ++stage; time = 0; Land(p); break;
                default: if (!above && !me->GetVictim() && !me->IsInEvadeMode()) AttackStart(p); break;
            }
        }
        if (above || !UpdateVictim()) return;
        if (me->HasUnitState(UNIT_STATE_CASTING)) return;
        if (lash <= diff) { lash = 15000; DoCastVictim(3356); } else lash -= diff;
        if (spike <= diff) { spike = 17000; DoCastVictim(6725); } else spike -= diff;
        DoMeleeAttackIfReady();
    }
};
bool Gather(Player* p)
{
    Company& k = Of(p); if (k.riven && ObjectAccessor::GetCreature(*p, k.riven)) return false;
    Position at = Ring[0]; at.m_positionZ += 12.0f; Creature* c = Call(p->GetMap(), Riven, at); drums_riven* ai = c ? dynamic_cast<drums_riven*>(c->AI()) : nullptr; if (!ai) return false;
    k.riven = c->GetGUID(); ai->Begin(p); p->UpdateObjectVisibility(); return true;
}

// ================================================================ Sun Rock Retreat
struct { std::vector<ObjectGuid> foes; uint64 next = 0, began = 0, over = 0; bool running = false; } Raid;
bool Fall(Player* p)
{
    if (Raid.running) return false;
    Map* m = p->GetMap(); Raid.foes.clear(); static constexpr uint32 kinds[] = { 4024, 4022, 4025, 4023 }; uint32 n = 0;
    for (Position const& a : Landing) for (uint32 i = 0; i < 3; ++i)
    {
        float const away = Camp.GetAbsoluteAngle(&a), x = a.GetPositionX() + std::cos(2.1f * i) * 3.0f, y = a.GetPositionY() + std::sin(2.1f * i) * 3.0f; float z = m->GetHeight(1, x, y, a.GetPositionZ() + 4.0f, true, 10.0f); if (!std::isfinite(z)) z = a.GetPositionZ();
        Creature* c = Call(m, kinds[n % 4], { x + std::cos(away) * (24.0f + 4.0f * i), y + std::sin(away) * (24.0f + 4.0f * i), z + 21.0f + 2.0f * i, Position::NormalizeOrientation(away + float(M_PI)) }); if (!c) continue;
        Raise(c, std::clamp<uint8>(p->GetLevel(), 26, 32)); c->SetReactState(REACT_PASSIVE); c->SetDisableGravity(true); c->setActive(true); c->SetCorpseDelay(75); Limit(c, 150s, true); Raid.foes.push_back(c->GetGUID());
        c->m_Events.AddEventAtOffset([c, x, y, z]
        {
            Movement::MoveSplineInit init(c); init.MoveTo(x, y, z, false); init.SetFly(); init.SetVelocity(14.0f); int32 const time = init.Launch();
            c->m_Events.AddEventAtOffset([c] { if (!c->IsAlive()) return; c->SetDisableGravity(false); c->SetHomePosition(c->GetPosition()); c->SetReactState(REACT_AGGRESSIVE); }, Milliseconds(std::max<int32>(time, 200) + 100));
        }, Milliseconds(200 + 450 * n)); ++n;
    }
    Raid.running = !Raid.foes.empty(); Raid.began = Now(); Raid.over = 0;
    if (Creature* c = p->FindNearestCreature(Maggran, 150.0f)) { c->SetFacingTo(c->GetAbsoluteAngle(&Landing[0])); Speak(c, "The Bloodfury! Defend the camp!", EMOTE_ONESHOT_POINT, true); }
    return Raid.running;
}
void Fight(Player* p)
{
    uint32 alive = 0; uint64 const now = Now();
    for (ObjectGuid const& id : Raid.foes)
    {
        Creature* c = p->GetMap()->GetCreature(id); if (!c || !c->IsAlive()) continue;
        ++alive; if (c->GetVictim() || !c->HasReactState(REACT_AGGRESSIVE)) continue;
        Creature* foe = nullptr; float far = 60.0f; for (Creature* g : Around(c, SunRockGrunt, far)) if (g->IsAlive() && c->GetDistance(g) < far) { far = c->GetDistance(g); foe = g; }
        if (foe) Engage(c, foe); else if (p->IsAlive() && p->GetDistance(c) < 50.0f) c->AI()->AttackStart(p);
    }
    if (alive && now - Raid.began < 4 * Minute) return;
    if (!Raid.over) { Raid.over = now; return; }
    if (now - Raid.over < 3000) return;
    if (Creature* c = p->FindNearestCreature(Maggran, 150.0f)) { Speak(c, "They are gone. See to the wounded.", EMOTE_ONESHOT_TALK); c->m_Events.AddEventAtOffset([c] { if (!c->GetVictim()) c->SetFacingTo(c->GetHomePosition().GetOrientation()); }, 6s); }
    Raid.running = false; Raid.next = In(25 * Minute, 40 * Minute);
}
class drums_harpies_player final : public PlayerScript
{
public:
    drums_harpies_player() : PlayerScript("drums_harpies_player", { PLAYERHOOK_ON_UPDATE }) { }
    struct Clock : DataMap::Base { uint32 timer = 0; uint64 again = 0; };
    void OnPlayerUpdate(Player* p, uint32 diff) override
    {
        if (p->GetMapId() != Kalimdor || !p->IsInWorld() || p->IsBeingTeleported()) return;
        Clock& t = *p->CustomData.GetDefault<Clock>("drums_harpies"); if ((t.timer += diff) < 1000) return;
        t.timer = 0; uint64 const now = Now();
        if (Raid.running && (Close(p, Camp, 250.0f, 120.0f) || now - Raid.began > 5 * Minute)) Fight(p);
        if (!p->IsAlive() || p->IsInFlight()) return;
        if (p->GetQuestStatus(LastNest) == QUEST_STATUS_INCOMPLETE && now > t.again && Close(p, NestAt, 48.0f, 25.0f) && With(p, DarsokFights)) { t.again = now + 12 * Second; Gather(p); }
        if (!Close(p, Camp, 95.0f, 40.0f) || !(Held(p, HarpiesThreaten) || Done(p, HarpiesThreaten)) || Done(p, LastNest)) return;
        if (!Raid.next) Raid.next = In(2 * Minute, 8 * Minute);
        if (now > Raid.next) Fall(p);
    }
};
class drums_riven_script final : public CreatureScript { public: drums_riven_script() : CreatureScript("drums_riven") { } CreatureAI* GetAI(Creature* c) const override { return new drums_riven(c); } };
}
namespace Drums::Test { bool Harpies(Player* p) { return p->GetMapId() == Kalimdor && Close(p, Camp, 200.0f, 80.0f) && Fall(p); } }
void AddSC_drums_harpies() { new drums_riven_script(); new drums_harpies_player(); }
