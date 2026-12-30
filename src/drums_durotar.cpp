// Drums of War, Durotar: the scene with Margoz, the recruits in Razor Hill and at Far Watch Post, the quilboar at the gate, the
// harpies on the road, and what becomes of the Razormane.
//
// All of it happens on one map, and the core updates a map in one thread, so the few things that belong to nobody in particular
// (when the next event may start) need no lock.
#include "drums_common.h"
#include "AllCreatureScript.h"
#include "CellImpl.h"
#include "Chat.h"
#include "CommandScript.h"
#include "GameTime.h"
#include "GossipDef.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "ObjectMgr.h"
#include "PassiveAI.h"
#include "ScriptMgr.h"
#include "SmartAI.h"
#include "WorldSession.h"

namespace
{
using namespace Drums;

// ================================================================ the recruits
struct Line { bool chief; char const* text; uint32 emote; uint32 wait; };
struct Tour
{
    uint32 chief; Position from; std::vector<Position> in, out; std::vector<Line> lines; Milliseconds longest{};
    ObjectGuid who{}; uint64 next = 0; bool seen = false;
};
Tour RazorHill{ Takrin, { 206.51392f, -4745.2925f, 10.536104f, 0.24892798f },
    { { 244.8176f, -4736.827f, 10.102857f, 0.21751204f }, { 265.04205f, -4746.8096f, 9.938603f, 5.825255f }, { 303.85733f, -4732.832f, 9.375541f, 0.3353203f }, { 303.87766f, -4711.3955f, 11.264241f, 1.5683955f },
      { 294.1489f, -4686.4224f, 11.413311f, 1.9336058f }, { 274.51807f, -4661.3955f, 11.644555f, 2.235984f }, { 272.45197f, -4654.478f, 11.673456f, 1.8079419f } },
    { { 259.53265f, -4639.76f, 11.823684f, 2.287035f }, { 243.57765f, -4598.8975f, 13.60842f, 1.9336057f }, { 234.72322f, -4554.6987f, 14.330114f, 1.772599f } },
    { { true, "Stand up straight! You're going to the Barrens, not to a feast.", EMOTE_ONESHOT_EXCLAMATION, 5500 }, { false, "What's out there?", EMOTE_ONESHOT_QUESTION, 3500 },
      { true, "Quilboar, centaurs and raptors. And Kargal, and he's worse. Follow the road over the bridge, and don't stop before Far Watch. Now move!", EMOTE_ONESHOT_POINT, 8000 } }, 5min };
Tour FarWatch{ Kargal, { 312.5373f, -3725.3713f, 26.438805f, 1.6846125f }, { { 304.64423f, -3690.9128f, 26.832201f, 1.7984953f } },
    { { 316.98886f, -3667.6384f, 27.183786f, 1.0759287f }, { 321.16504f, -3599.5046f, 27.17883f, 1.5275328f }, { 293.17642f, -3568.8887f, 26.985538f, 2.3129313f }, { 281.40955f, -3530.6196f, 25.332062f, 1.8613272f } },
    { { true, "Another one from Takrin? You're all bones.", EMOTE_ONESHOT_QUESTION, 4500 }, { false, "I can fight!", EMOTE_ONESHOT_EXCLAMATION, 3500 },
      { true, "You'll have to. Report to Sergra at the Crossroads. Stay on the road, and if a stranger wants to talk to you, hit him first.", EMOTE_ONESHOT_POINT, 7500 } }, 4min };

struct drums_recruit : public ScriptedAI
{
    drums_recruit(Creature* c) : ScriptedAI(c) { me->SetReactState(REACT_PASSIVE); }
    Tour const* tour = nullptr; std::size_t line = 0; uint32 wait = 0; enum { Coming, Talking, Leaving } now = Coming; float before = 0.0f;
    void AttackStart(Unit*) override { }
    void MoveInLineOfSight(Unit*) override { }
    void EnterEvadeMode(EvadeReason) override { }
    Creature* Chief() const { Creature* c = me->FindNearestCreature(tour->chief, 12.0f); return c && !c->IsInCombat() ? c : nullptr; }
    void Begin(Tour const* t)
    {
        tour = t; Limit(me, t->longest);
        Walk(me, t->in, [this](Creature*) { now = Talking; wait = 900; if (Creature* c = Chief()) { me->SetFacingToObject(c); before = c->GetHomePosition().GetOrientation(); } });
    }
    void Go()
    {
        now = Leaving; if (Creature* c = Chief()) c->SetFacingTo(before);
        Walk(me, tour->out, [](Creature* c) { c->DespawnOrUnsummon(); });
    }
    void UpdateAI(uint32 diff) override
    {
        if (now != Talking) return;
        if (wait > diff) { wait -= diff; return; }
        Creature* c = Chief();
        if (!c || line > tour->lines.size()) { Go(); return; }      // nobody there to talk to: he knows where he has to go
        if (line == tour->lines.size()) { Gesture(me, EMOTE_ONESHOT_SALUTE); wait = 2200; ++line; return; }
        Line const& l = tour->lines[line++]; if (line == 1) c->SetFacingToObject(me);
        Speak(l.chief ? c : me, l.text, l.emote); wait = l.wait;
    }
};
class drums_recruit_script : public CreatureScript { public: drums_recruit_script() : CreatureScript("drums_recruit") { } CreatureAI* GetAI(Creature* c) const override { return new drums_recruit(c); } };

bool Under(Map* m, Tour const& t) { return t.who && m->GetCreature(t.who); }
bool Send(Map* m, Tour& t)
{
    if (Under(m, t)) return false;
    Creature* c = Call(m, urand(0, 2) ? RecruitOrc : RecruitTroll, t.from);
    drums_recruit* ai = c ? dynamic_cast<drums_recruit*>(c->AI()) : nullptr;
    if (!ai) { if (c) c->DespawnOrUnsummon(); return false; }
    t.who = c->GetGUID(); ai->Begin(&t);
    return true;
}

// ================================================================ the quilboar at the gate
Position const GateFrom{ 218.38019f, -4593.307f, 16.551643f, 5.3932805f }, GateTo{ 252.13397f, -4634.2056f, 11.912563f, 5.4207683f }, Town{ 285.0f, -4680.0f, 12.0f, 0.0f };
struct Attack
{
    std::vector<ObjectGuid> pigs; uint64 next = 0, began = 0, tick = 0, over = 0; bool running = false, seen = false, shouted = false;
    Creature* Speaker(Map* m) const
    {
        Creature* best = nullptr; float far = 45.0f;
        auto const& all = m->GetCreatureBySpawnIdStore();
        for (auto const& i : all) if (Creature* c = i.second) if (c->GetEntry() == Grunt && c->IsAlive() && !c->GetVictim() && c->GetExactDist2d(&GateTo) < far) { far = c->GetExactDist2d(&GateTo); best = c; }
        return best;
    }
};
Attack Gate;
bool Charge(Map* m)
{
    if (Gate.running) return false;
    Gate.pigs.clear();
    struct One { uint32 entry; float x, y; }; static constexpr One band[] = { { Quilboar, 0.0f, 0.0f }, { Battleguard, 3.1f, -1.9f }, { Dustrunner, -2.6f, 2.8f }, { Quilboar, -4.4f, -1.5f }, { Scout, -1.2f, 6.1f } };
    uint32 const n = urand(4, 5);
    for (uint32 i = 0; i < n; ++i)
    {
        Position a = GateFrom, b = GateTo; a.m_positionX += band[i].x; a.m_positionY += band[i].y; b.m_positionX += band[i].x * 0.8f; b.m_positionY += band[i].y * 0.8f;
        for (Position* q : { &a, &b }) { float const z = m->GetHeight(1, q->GetPositionX(), q->GetPositionY(), q->GetPositionZ() + 4.0f, true, 12.0f); if (std::isfinite(z) && std::abs(z - q->GetPositionZ()) < 6.0f) q->m_positionZ = z; }
        Creature* c = Call(m, band[i].entry, a);
        if (!c) continue;
        c->SetHomePosition(b); c->SetCorpseDelay(75); c->SetWalk(false); Limit(c, 2min, true);
        c->m_Events.AddEventAtOffset([c, b] { if (c->IsAlive() && !c->GetVictim()) c->GetMotionMaster()->MovePoint(1, b, FORCED_MOVEMENT_RUN); }, Milliseconds(100 + 350 * i));
        Gate.pigs.push_back(c->GetGUID());
    }
    Gate.running = !Gate.pigs.empty(); Gate.shouted = false; Gate.began = Now(); Gate.over = 0; Gate.tick = 0;
    return Gate.running;
}
void Fight(Map* m)
{
    uint64 const now = Now();
    if (!Gate.running || now - Gate.tick < 500) return;
    Gate.tick = now; uint32 alive = 0;
    if (!Gate.shouted && now - Gate.began > 1200) { Gate.shouted = true; if (Creature* g = Gate.Speaker(m)) { if (Creature* c = m->GetCreature(Gate.pigs.front())) g->SetFacingToObject(c); Speak(g, "Quilboar at the gate!", EMOTE_ONESHOT_POINT, true); } }
    for (ObjectGuid const& id : Gate.pigs)
    {
        Creature* c = m->GetCreature(id);
        if (!c || !c->IsAlive()) continue;
        ++alive;
        if (c->GetVictim() || c->GetExactDist2d(&GateTo) > 14.0f) continue;
        Creature* foe = nullptr; float far = 40.0f;
        for (Creature* g : Around(c, Grunt, far)) if (g->IsAlive() && c->GetDistance(g) < far) { far = c->GetDistance(g); foe = g; }
        if (foe) Engage(c, foe);
    }
    if (alive && now - Gate.began < 4 * Minute) return;
    if (!Gate.over) { Gate.over = now; return; }
    if (now - Gate.over < 2500) return;
    Creature* g = Gate.Speaker(m);
    if (!g && now - Gate.over < 15 * Second) return;
    if (g && now - Gate.began < 3 * Minute) Speak(g, "Is that all? I didn't even get to swing twice.", EMOTE_ONESHOT_LAUGH);
    Gate.running = false; Gate.next = In(30 * Minute, 45 * Minute);
}

// ================================================================ the harpies on the road
Position const Ambush[] = { { 706.90314f, -4671.6216f, -6.7533264f, 0.8167567f }, { 778.841f, -4577.026f, 3.2548141f, 0.8442457f } };

// ================================================================ the Razormane
bool SeesLiving(Player const* p) { return p->IsGameMaster() || !Done(p, Encroachment); }
bool SeesGeomancer(Player const* p) { return p->IsGameMaster() || Held(p, Encroachment); }
// Blizzard's own Razormane of Durotar with Blizzard's own scripts. Once a player has driven them out, they are neither seen by him nor do they attack him.
struct Razormane : public SmartAI
{
    explicit Razormane(Creature* c) : SmartAI(c) { }
    virtual bool There(Player const* p) const { return SeesLiving(p); }
    bool CanBeSeen(Player const* p) override { return There(p); }
    bool CanAIAttack(Unit const* who) const override { Player const* p = who->GetCharmerOrOwnerPlayerOrPlayerItself(); return !p || There(p); }
};
// The Geomancer, who has come to stir them up.
struct GeomancerAI : public Razormane
{
    explicit GeomancerAI(Creature* c) : Razormane(c) { }
    uint32 wait = 4000, answer = 0;
    bool There(Player const* p) const override { return SeesGeomancer(p); }
    bool Heard(char const* text, bool loud)
    {
        bool any = false;
        for (auto const& i : me->GetMap()->GetPlayers()) if (Player* p = i.GetSource()) if (There(p) && p->IsWithinDist(me, 60.0f) && p->InSamePhase(me)) { Tell(p, me, text, loud); any = true; }
        return any;
    }
    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        if (me->IsInCombat() || !me->IsAlive()) return;
        if (answer) { if (answer > diff) answer -= diff; else { answer = 0; Answer(); } }
        if (wait > diff) { wait -= diff; return; }
        wait = 5000;
        if (!Heard("Kreenig calls the Razormane! The orcs sleep behind wooden walls! Burn them!", true)) return;
        Gesture(me, EMOTE_ONESHOT_SHOUT); wait = urand(45000, 70000); answer = 3200;
    }
    void Answer()
    {
        uint32 n = 0;
        for (uint32 e : { uint32(Quilboar), uint32(Scout) }) for (Creature* c : Around(me, e, 28.0f))
        {
            if (n >= 4 || !c->IsAlive() || c->IsInCombat()) continue;
            c->SetFacingToObject(me); c->m_Events.AddEventAtOffset([c, n] { Gesture(c, n % 2 ? EMOTE_ONESHOT_CHEER : EMOTE_ONESHOT_ROAR); }, Milliseconds(300 + 350 * n)); ++n;
        }
    }
    void JustDied(Unit* killer) override { Heard("Kreenig... will send... more...", false); SmartAI::JustDied(killer); }
};
// The dead at their places.
struct drums_fallen : public NullCreatureAI { drums_fallen(Creature* c) : NullCreatureAI(c) { } bool CanBeSeen(Player const* p) override { return p->IsGameMaster() || (me->GetEntry() < 9800070 ? Done(p, Encroachment) : me->GetEntry() < 9800090 ? !CampLives(p) : me->GetEntry() < 9800100 ? Done(p, Master) : Done(p, LastNest)); } };
class drums_fallen_script : public CreatureScript { public: drums_fallen_script() : CreatureScript("drums_fallen") { } CreatureAI* GetAI(Creature* c) const override { return new drums_fallen(c); } };
class drums_razormane : public AllCreatureScript
{
public:
    drums_razormane() : AllCreatureScript("drums_razormane") { }
    // Only those whom the database puts into the world: whoever attacks the gate is seen by everybody.
    CreatureAI* GetCreatureAI(Creature* c) const override
    {
        uint32 const e = c->GetEntry();
        if (c->GetMapId() != Kalimdor || !c->GetSpawnId() || c->GetAIName() != "SmartAI") return nullptr;
        if (e == Geomancer) return new GeomancerAI(c);
        return e == Quilboar || e == Scout || e == Dustrunner || e == Battleguard ? new Razormane(c) : nullptr;
    }
};

// ================================================================ Margoz
uint64 Burning = 0;      // until when he is busy with it
void Offer(Creature* m, ObjectGuid const& who)
{
    m->SetNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
    Player* p = ObjectAccessor::GetPlayer(*m, who); Quest const* q = sObjectMgr->GetQuestTemplate(NeeruFireblade);
    if (!p || !q) return;
    p->PlayerTalkClass->SendQuestGiverStatus(p->GetQuestDialogStatus(m), m->GetGUID());      // the mark over his head
    if (p->IsAlive() && !p->IsInCombat() && p->IsWithinDistInMap(m, INTERACTION_DISTANCE) && p->CanTakeQuest(q, false) && p->CanAddQuest(q, false))
        p->PlayerTalkClass->SendQuestGiverQuestDetails(q, m->GetGUID(), true);
}
bool Burn(Player* p)
{
    Creature* m = p->FindNearestCreature(Margoz, 30.0f);
    if (!m || !m->IsAlive() || m->IsInCombat() || Now() < Burning) return false;
    // He offers nothing while he is at work. The mark comes back with his last words, and with every respawn.
    Burning = Now() + 17 * Second; m->RemoveNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
    ObjectGuid const who = p->GetGUID();
    auto at = [m](Milliseconds t, auto f) { m->m_Events.AddEventAtOffset([m, f] { if (m->IsAlive() && !m->GetVictim()) f(m); }, t); };
    at(700ms, [](Creature* c) { c->SetFacingTo(c->GetHomePosition().GetOrientation()); c->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_USE_STANDING_NO_SHEATHE); });
    m->m_Events.AddEventAtOffset([m] { m->SetUInt32Value(UNIT_NPC_EMOTESTATE, 0); }, 5700ms);
    at(5800ms, [](Creature* c) { Speak(c, "Argh! Still hot!", EMOTE_ONESHOT_WOUND, true); });
    at(8800ms, [](Creature* c) { Speak(c, "The elements want nothing to do with this. It's demon work.", EMOTE_ONESHOT_NO); });
    at(13000ms, [who](Creature* c) { if (Player* p = ObjectAccessor::GetPlayer(*c, who)) if (p->IsWithinDist(c, 25.0f)) c->SetFacingToObject(p); Speak(c, "We need a warlock for it, and I don't like that one bit.", EMOTE_ONESHOT_TALK); });
    m->m_Events.AddEventAtOffset([m, who] { Offer(m, who); }, 16500ms);
    m->m_Events.AddEventAtOffset([m] { if (m->IsAlive() && !m->GetVictim()) m->SetFacingTo(m->GetHomePosition().GetOrientation()); }, 32s);
    return true;
}

// ================================================================ whoever plays here sets it all off
struct Traveler : DataMap::Base { uint32 timer = 0; bool near[2] = { true, true }; };
void Watch(Player* p, Traveler& s)
{
    Map* m = p->GetMap(); uint64 const now = Now();
    Fight(m);
    if (!p->IsAlive() || p->IsInFlight()) return;
    // Razor Hill: a recruit about once an hour, an attack every 30 to 45 minutes, never both at once
    if (Close(p, Town, 110.0f))
    {
        if (!RazorHill.seen) { RazorHill.seen = true; RazorHill.next = In(1 * Minute, 4 * Minute); }
        if (!Gate.seen) { Gate.seen = true; Gate.next = In(6 * Minute, 15 * Minute); }
        bool const walking = Under(m, RazorHill);
        if (!walking && !Gate.running && now >= RazorHill.next && Send(m, RazorHill)) { RazorHill.next = In(50 * Minute, 70 * Minute); Gate.next = std::max(Gate.next, now + 4 * Minute); }
        else if (!walking && !Gate.running && now >= Gate.next && Close(p, GateTo, 85.0f) && !Done(p, Encroachment) && Charge(m)) RazorHill.next = std::max(RazorHill.next, now + 4 * Minute);
    }
    // Far Watch Post
    else if (now >= FarWatch.next && Close(p, FarWatch.in.back(), 35.0f, 15.0f) && Send(m, FarWatch)) FarWatch.next = now + 30 * Minute;
    // The road to Orgrimmar: a chance each time somebody comes to one of the two places
    else for (int i = 0; i < 2; ++i)
    {
        bool const near = Close(p, Ambush[i], 22.0f, 12.0f), came = near && !s.near[i]; s.near[i] = near;
        if (!came || now < Of(p).ambush || p->GetLevel() < 6 || p->GetLevel() > 12 || p->IsInCombat() || p->IsGameMaster() || urand(1, 100) > 15) continue;
        if (Dive(p, Ambush[i], Harpy, Pillager)) Of(p).ambush = now + 30 * Minute;
    }
}
class drums_durotar_player : public PlayerScript
{
public:
    drums_durotar_player() : PlayerScript("drums_durotar_player", { PLAYERHOOK_ON_UPDATE, PLAYERHOOK_ON_PLAYER_COMPLETE_QUEST }) { }
    void OnPlayerUpdate(Player* p, uint32 diff) override
    {
        if (p->GetMapId() != Kalimdor || !p->IsInWorld() || p->IsBeingTeleported()) return;
        Traveler& s = *p->CustomData.GetDefault<Traveler>("drums_durotar");
        if ((s.timer += diff) < 1000) return;
        s.timer = 0;
        if (p->GetPositionX() > -200.0f && p->GetPositionX() < 1000.0f && p->GetPositionY() > -5000.0f && p->GetPositionY() < -3400.0f) Watch(p, s);
    }
    void OnPlayerCompleteQuest(Player* p, Quest const* q) override
    {
        if (q->GetQuestId() == SkullRock) Burn(p);
        if (q->GetQuestId() == Encroachment) p->UpdateObjectVisibility();      // the living go, the dead lie where they stood
    }
};

// ================================================================ for testing: nobody wants to wait an hour
bool Here(Player* p, Position const& a, float r) { return p && p->GetMapId() == Kalimdor && Close(p, a, r, 60.0f); }
}
namespace Drums::Test
{
bool Recruit(Player* p) { return Here(p, Town, 150.0f) && Send(p->GetMap(), RazorHill); }
bool TheGate(Player* p) { return Here(p, GateTo, 110.0f) && Charge(p->GetMap()); }
bool AtKargal(Player* p) { return Here(p, FarWatch.in.back(), 100.0f) && Send(p->GetMap(), FarWatch); }
bool Road(Player* p) { for (Position const& a : Ambush) if (Here(p, a, 45.0f)) return Dive(p, a, Harpy, Pillager); return false; }
bool AtMargoz(Player* p) { return p && Burn(p); }
}
void AddSC_drums_durotar()
{
    new drums_recruit_script(); new drums_fallen_script(); new drums_razormane(); new drums_durotar_player();
}
