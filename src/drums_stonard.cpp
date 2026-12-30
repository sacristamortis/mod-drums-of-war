// Drums of War: Stonard, the road into Deadwind Pass, and Kargath. What the people there have to tell, the two who turn on the player,
// and the small scenes. All of it happens on one map and in one thread, so what belongs to nobody in particular needs no lock.
#include "drums_common.h"
#include "AllCreatureScript.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include <ctime>

namespace
{
using namespace Drums;
using Way = std::vector<Position>;
Position const Splinter{ -10390.0f, -2637.0f, 25.0f, 0.0f }, Pool{ -10479.0f, -3604.3f, 17.6f, 0.0f }, Bar{ -10482.294f, -3260.8523f, 21.007153f, 2.791134f }, Rock{ -6680.0f, -2190.0f, 246.0f, 0.0f };
Way const FromTheBar = { { -10474.226f, -3260.225f, 21.022654f, 0.07758297f }, { -10466.814f, -3260.8743f, 21.051908f, 6.195837f }, { -10460.873f, -3261.6543f, 20.178858f, 6.1526403f }, { -10449.732f, -3256.264f, 20.180176f, 0.45064938f }, { -10452.459f, -3242.1963f, 20.301735f, 1.7622646f } };
Position const PackAt{ -10456.487f, -3286.5076f, 21.1368f, 0.972944f };
Way const ToTheGate = { { -10450.891f, -3279.0679f, 20.942093f, 0.9258201f }, { -10447.411f, -3268.3928f, 20.17885f, 1.2556875f }, { -10445.161f, -3256.1387f, 20.17885f, 1.3892052f }, { -10453.68f, -3237.9907f, 20.199953f, 2.00967f }, { -10461.801f, -3228.6887f, 20.179333f, 2.2884865f }, { -10462.02f, -3213.8782f, 20.179333f, 1.5855551f } };
Way const OutOfTown = { { -10460.571f, -3199.32f, 20.178965f, 1.4716723f }, { -10457.597f, -3169.4097f, 20.17831f, 1.4716723f }, { -10456.717f, -3142.222f, 20.17831f, 1.5384312f }, { -10471.218f, -3119.5222f, 20.17831f, 2.139261f } };
// the road into Deadwind Pass, and who stood where
struct { uint32 entry; Position at; } const Leavers[] = { { DorgunRoad, { -10433.776f, -2367.5874f, 70.933044f, 3.7885854f } }, { Deserter, { -10435.949f, -2361.8655f, 72.16832f, 4.21663f } }, { Deserter, { -10434.547f, -2355.5288f, 73.48381f, 4.6564517f } }, { Deserter, { -10436.978f, -2356.2505f, 73.12967f, 5.284765f } } };
Way const West = { { -10429.089f, -2368.85f, 71.21653f, 5.1394696f }, { -10436.782f, -2378.8289f, 69.28292f, 4.0556254f }, { -10455.303f, -2388.3352f, 71.08236f, 3.6158025f }, { -10475.382f, -2393.7231f, 74.093605f, 3.403745f }, { -10498.487f, -2382.7124f, 77.620316f, 2.6968863f }, { -10525.118f, -2372.0925f, 81.75026f, 2.7675722f }, { -10538.984f, -2369.49f, 83.01671f, 2.9560678f }, { -10552.945f, -2353.6245f, 86.167404f, 2.292406f } };
// through the camp of the Dustbelcher, from the south to the pass
Way const Camp = { { -7190.377f, -2512.8164f, 249.06203f, 1.7f }, { -7195.8413f, -2464.1443f, 245.23189f, 1.6f }, { -7194.787f, -2414.8005f, 242.34438f, 1.6f }, { -7196.6123f, -2384.9663f, 241.47276f, 1.8f }, { -7205.1055f, -2351.6477f, 241.71616f, 1.7f }, { -7206.2114f, -2343.5469f, 244.10507f, 0.1f }, { -7198.5244f, -2343.107f, 244.44563f, 0.6f },
    { -7184.486f, -2334.173f, 244.44678f, 2.1f }, { -7197.215f, -2310.7048f, 244.44919f, 2.6f }, { -7229.3784f, -2292.7844f, 244.31264f, 2.7f }, { -7256.9365f, -2278.6821f, 245.78923f, 3.5f }, { -7266.7095f, -2283.0283f, 245.1088f, 3.1f }, { -7286.124f, -2281.6963f, 244.59827f, 2.7f }, { -7310.161f, -2269.8684f, 245.1161f, 2.7f } };
bool Along(Player const* p, Way const& way, float range) { for (Position const& a : way) if (Close(p, a, range)) return true; return false; }
void At(Creature* c, Milliseconds t, void (*f)(Creature*)) { c->m_Events.AddEventAtOffset([c, f] { if (c->IsAlive()) f(c); }, t); }
// Whoever has nothing more to do goes when nobody is looking.
void Unseen(Creature* c) { c->m_Events.AddEventAtOffset([c] { if (c->SelectNearestPlayer(55.0f)) Unseen(c); else c->DespawnOrUnsummon(); }, 10s); }

// ================================================================ what they have to tell
void Credit(Player* p, uint32 quest, uint32 entry) { if (p->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && !Count(p, quest, entry)) p->KilledMonsterCredit(entry); }
class drums_talk : public AllCreatureScript
{
public:
    drums_talk() : AllCreatureScript("drums_talk") { }
    static void Clear(Player* p) { ClearGossipMenuFor(p); p->PlayerTalkClass->GetGossipMenu().SetMenuId(0); }
    static bool Text(Player* p, Creature* c, uint32 text) { Clear(p); SendGossipMenuFor(p, text, c->GetGUID()); return true; }
    bool CanCreatureGossipHello(Player* p, Creature* c) override
    {
        if (c->GetMapId() != EasternKingdoms || !c->GetSpawnId()) return false;
        switch (c->GetEntry())
        {
            case StonardScout:
                if (!Held(p, PaidInFull) || c->GetHomePosition().GetExactDist2d(&Splinter) > 70.0f) return Text(p, c, 9800041);
                Credit(p, PaidInFull, ScoutCredit); return Text(p, c, 9800042);
            case StonardExplorer:
                if (!Held(p, PaidInFull) || c->GetHomePosition().GetExactDist2d(&Pool) > 70.0f) return Text(p, c, 9800043);
                Credit(p, PaidInFull, ExplorerCredit); return Text(p, c, 9800044);
            case TokKar:
                if (p->GetQuestStatus(PaidInFull) != QUEST_STATUS_INCOMPLETE || Count(p, PaidInFull, TokKarCredit)) return false;
                Credit(p, PaidInFull, TokKarCredit); Clear(p); p->PrepareQuestMenu(c->GetGUID()); SendGossipMenuFor(p, 9800045, c->GetGUID()); return true;
            case Amakkar: if (!Held(p, NobodyTalks)) return Text(p, c, 9800046); Credit(p, NobodyTalks, AmakkarCredit); return Text(p, c, 9800047);
            case Razalblade: if (!Held(p, NobodyTalks)) return Text(p, c, 9800046); Credit(p, NobodyTalks, RazalbladeCredit); return Text(p, c, 9800048);
            case Ruag:
                if (p->GetQuestStatus(Dispatch) != QUEST_STATUS_INCOMPLETE) return false;
                Clear(p); AddGossipItemFor(p, GOSSIP_ICON_CHAT, "It was you who changed the watch.", GOSSIP_SENDER_MAIN, 1); SendGossipMenuFor(p, 9800051, c->GetGUID()); return true;
            default: return false;
        }
    }
    bool CanCreatureGossipSelect(Player* p, Creature* c, uint32, uint32 action) override
    {
        if (c->GetEntry() != Ruag || c->GetMapId() != EasternKingdoms || p->GetQuestStatus(Dispatch) != QUEST_STATUS_INCOMPLETE) return false;
        ClearGossipMenuFor(p);
        if (action == 1) { AddGossipItemFor(p, GOSSIP_ICON_CHAT, "Why?", GOSSIP_SENDER_MAIN, 2); SendGossipMenuFor(p, 9800052, c->GetGUID()); }
        else if (action == 2) { AddGossipItemFor(p, GOSSIP_ICON_CHAT, "The hero of that battalion says that the fault was his.", GOSSIP_SENDER_MAIN, 3); SendGossipMenuFor(p, 9800053, c->GetGUID()); }
        else if (action == 3)
        {
            if (!p->HasItemCount(MarchItem, 1) && !p->AddItem(MarchItem, 1)) { CloseGossipMenuFor(p); return true; }      // his bags are full, and the game has told him so
            SendGossipMenuFor(p, 9800054, c->GetGUID()); Credit(p, Dispatch, RuagCredit);
        }
        else return false;
        return true;
    }
};

// ================================================================ Hargul on the west road, Urgok on the hill
struct drums_turncoat : public ScriptedAI
{
    drums_turncoat(Creature* c) : ScriptedAI(c) { }
    uint32 look = 0, first = 0, second = 0; bool ready = false;
    bool Hargul() const { return me->GetEntry() == HargulRoad; }
    void Reset() override { ready = false; me->SetFaction(FACTION_FRIENDLY); me->SetReactState(REACT_PASSIVE); me->SetImmuneToAll(true); }
    bool Wanted(Player const* p) const { uint32 const q = Hargul() ? WestRoad : OnTheHill; return p->GetQuestStatus(q) == QUEST_STATUS_INCOMPLETE && !Count(p, q, me->GetEntry()); }
    bool CanBeSeen(Player const* p) override { return p->IsGameMaster() || !me->IsAlive() || ready || Wanted(p); }
    void Rise(Unit* foe)
    {
        if (ready) return;
        ready = true; first = 3000; second = 7000; me->SetStandState(UNIT_STAND_STATE_STAND); me->SetFaction(40); me->SetImmuneToAll(false); me->SetReactState(REACT_AGGRESSIVE);
        if (Hargul()) me->Yell("It's a trap! Don't just stand there, get up!", LANG_UNIVERSAL);
        AttackStart(foe);
    }
    void MoveInLineOfSight(Unit* u) override { if (ready) ScriptedAI::MoveInLineOfSight(u); }
    void UpdateAI(uint32 diff) override
    {
        if (!ready)
        {
            if (!Hargul() || (look += diff) < 500) return;
            look = 0; Player* p = me->SelectNearestPlayer(15.0f); if (p && p->IsAlive() && !p->IsGameMaster() && Wanted(p) && me->IsWithinLOSInMap(p)) Rise(p);
            return;
        }
        if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING)) return;
        first = first > diff ? first - diff : 0; second = second > diff ? second - diff : 0;
        if (me->IsWithinMeleeRange(me->GetVictim()))
        {
            if (!first) { DoCastVictim(Hargul() ? 13446 : 15496); first = urand(6500, 9000); }
            else if (!second) { DoCastVictim(Hargul() ? 9080 : 13446); second = urand(13000, 18000); }
        }
        DoMeleeAttackIfReady();
    }
};
class drums_turncoat_script : public CreatureScript { public: drums_turncoat_script() : CreatureScript("drums_turncoat") { } CreatureAI* GetAI(Creature* c) const override { return new drums_turncoat(c); } };

// ================================================================ the inn
ObjectGuid Guest; uint64 NextGuest = 0; bool Arguing = false;
Creature* SitDown(Player* p)
{
    Creature* c = Call(p->GetMap(), Soldier864, Bar); if (!c) return nullptr;
    Guest = c->GetGUID(); Arguing = false; Limit(c, 12min); NextGuest = In(10 * Minute, 16 * Minute); return c;
}
bool TheBill(Player* p)
{
    Creature* c = Guest ? p->GetMap()->GetCreature(Guest) : nullptr; if (!c) c = SitDown(p);
    Creature* k = p->FindNearestCreature(Karakul, 40.0f); if (!c || !k || Arguing) return false;
    Arguing = true; ObjectGuid const him = k->GetGUID(); c->SetFacingToObject(k);
    auto he = [c, him](Milliseconds t, char const* text, uint32 emote, bool loud) { c->m_Events.AddEventAtOffset([c, him, text, emote, loud] { if (Creature* k = c->GetMap()->GetCreature(him)) { k->SetFacingToObject(c); Speak(k, text, emote, loud); } }, t); };
    he(900ms, "You owe me for the boar, the bread and the chair!", EMOTE_ONESHOT_POINT, true);
    At(c, 5s, [](Creature* c) { Speak(c, "The chair was broken when I sat down!", EMOTE_ONESHOT_NO); });
    he(9500ms, "It was broken over somebody's head!", EMOTE_ONESHOT_EXCLAMATION, true);
    At(c, 13500ms, [](Creature* c) { Walk(c, FromTheBar, [](Creature* c) { Unseen(c); }); });
    c->m_Events.AddEventAtOffset([c, him] { if (Creature* k = c->GetMap()->GetCreature(him)) k->SetFacingTo(k->GetHomePosition().GetOrientation()); }, 17s);
    return true;
}
// ================================================================ the one with the pack
uint64 NextPack = 0, PackEnds = 0;
bool Dark() { std::time_t const t = std::time(nullptr); std::tm at{}; localtime_r(&t, &at); return at.tm_hour >= 20 || at.tm_hour < 6; }
bool OnWatch(Player* p)
{
    if (Now() < PackEnds) return false;
    Creature* c = Call(p->GetMap(), Soldier864, PackAt); if (!c) return false;
    PackEnds = Now() + 2 * Minute; c->setActive(true); Limit(c, 5min);
    At(c, 400ms, [](Creature* c) { Walk(c, ToTheGate, [](Creature* c)
    {
        Creature* g = c->FindNearestCreature(StonardGrunt, 20.0f); if (!g || g->GetVictim()) { Walk(c, OutOfTown, [](Creature* c) { c->DespawnOrUnsummon(); }); return; }
        ObjectGuid const him = g->GetGUID();
        auto he = [c, him](Milliseconds t, char const* text, uint32 emote) { c->m_Events.AddEventAtOffset([c, him, text, emote] { if (Creature* g = c->GetMap()->GetCreature(him)) { g->SetFacingToObject(c); Speak(g, text, emote); } }, t); };
        he(200ms, Dark() ? "Hey! Where are you going at this hour?" : "Hey! Where are you going?", EMOTE_ONESHOT_QUESTION);
        At(c, 900ms, [](Creature* c) { if (Creature* g = c->FindNearestCreature(StonardGrunt, 20.0f)) c->SetFacingToObject(g); });
        At(c, 3500ms, [](Creature* c) { Speak(c, "On watch.", EMOTE_ONESHOT_TALK); });
        he(6500ms, "In your good boots?", EMOTE_ONESHOT_QUESTION);
        At(c, 9s, [](Creature* c)
        {
            Walk(c, OutOfTown, [](Creature* c) { c->DespawnOrUnsummon(); });
            // the scout on the path sees him, and looks the other way
            for (uint32 i = 1; i < 50; ++i) At(c, Milliseconds(1000 * i), [](Creature* c)
            {
                if (c->GetSheath() == SHEATH_STATE_RANGED) return;
                Creature* s = c->FindNearestCreature(StonardScout, 14.0f); if (!s || s->GetVictim()) return;
                c->SetSheath(SHEATH_STATE_RANGED); s->PauseMovement(9000); s->StopMoving(); s->SetFacingTo(Position::NormalizeOrientation(s->GetAbsoluteAngle(c) + float(M_PI)));
            });
        });
        c->m_Events.AddEventAtOffset([c, him] { if (Creature* g = c->GetMap()->GetCreature(him)) g->SetFacingTo(g->GetHomePosition().GetOrientation()); }, 14s);
    }); });
    return true;
}
// ================================================================ Helgrum has read the order
void MySeal(Player* p)
{
    Creature* h = p->FindNearestCreature(Helgrum, 40.0f); Creature* r = p->FindNearestCreature(Ruag, 40.0f); if (!h || !r) return;
    ObjectGuid const him = r->GetGUID(); h->SetFacingToObject(r); h->HandleEmoteCommand(EMOTE_ONESHOT_POINT);
    h->m_Events.AddEventAtOffset([h, him] { if (Creature* r = h->GetMap()->GetCreature(him)) r->HandleEmoteCommand(EMOTE_ONESHOT_NO); }, 2200ms);
    At(h, 7s, [](Creature* h) { h->SetFacingTo(h->GetHomePosition().GetOrientation()); });
}
// ================================================================ the ogres of the pass let somebody through
uint64 NextScout = 0, ScoutEnds = 0;
bool Dustbelcher(uint32 e) { return (e >= 2715 && e <= 2720) || e == 2701 || e == 2907; }
bool Through(Player* p)
{
    if (Now() < ScoutEnds) return false;
    Creature* c = Call(p->GetMap(), KargathScout, Camp.front()); if (!c) return false;
    ScoutEnds = Now() + 200 * Second; c->setActive(true); Limit(c, 6min);
    At(c, 300ms, [](Creature* c) { Walk(c, { Camp.begin() + 1, Camp.end() }, [](Creature* c) { c->DespawnOrUnsummon(); }); });
    for (uint32 i = 1; i < 170; ++i) At(c, Milliseconds(1000 * i), [](Creature* c)
    {
        if (c->GetSheath() == SHEATH_STATE_RANGED || !c->SelectNearestPlayer(70.0f)) return;      // it has happened, or nobody would see it
        Creature* ogre = nullptr; float far = 17.0f;
        for (uint32 e : { 2716, 2717, 2718, 2719, 2720, 2907 }) if (Creature* o = c->FindNearestCreature(e, far)) if (!o->IsInCombat() && Dustbelcher(o->GetEntry())) { ogre = o; far = c->GetDistance(o); }
        if (!ogre) return;
        c->SetSheath(SHEATH_STATE_RANGED); c->HandleEmoteCommand(EMOTE_ONESHOT_POINT); ObjectGuid const him = c->GetGUID();
        ogre->PauseMovement(7000); ogre->StopMoving(); ogre->SetFacingToObject(c);
        ogre->m_Events.AddEventAtOffset([ogre, him] { if (ogre->IsAlive() && !ogre->IsInCombat()) { if (Creature* c = ogre->GetMap()->GetCreature(him)) ogre->SetFacingToObject(c); Speak(ogre, "You got bone? You go.", EMOTE_ONESHOT_WAVE); } }, 1200ms);
    });
    return true;
}
// ================================================================ on patrol around Kargath
uint64 NextWord = 0;
bool Whisper(Player* p)
{
    Creature* a = p->FindNearestCreature(Amakkar, 18.0f); Creature* r = p->FindNearestCreature(Razalblade, 24.0f); if (!a || !r || a->IsInCombat()) return false;
    NextWord = In(8 * Minute, 13 * Minute); ObjectGuid const him = r->GetGUID();
    Speak(a, "...meat, I tell you. Every day!", 0);
    a->m_Events.AddEventAtOffset([a, him] { if (Creature* r = a->GetMap()->GetCreature(him)) Speak(r, "Shut up. Somebody's coming.", 0); }, 2800ms);
    return true;
}
bool SayItAgain(Player* p)
{
    Creature* t = p->FindNearestCreature(Thaltrak, 20.0f); Creature* g = p->FindNearestCreature(Gargal, 26.0f); if (!t || !g || t->IsInCombat()) return false;
    NextWord = In(8 * Minute, 13 * Minute); ObjectGuid const him = g->GetGUID();
    t->PauseMovement(11000); t->StopMoving();
    At(g, 1200ms, [](Creature* g) { Speak(g, "I only said that she's been gone a long time.", EMOTE_ONESHOT_TALK); });
    t->m_Events.AddEventAtOffset([t, him] { if (Creature* g = t->GetMap()->GetCreature(him)) t->SetFacingToObject(g); }, 2500ms);
    At(t, 4s, [](Creature* t) { Speak(t, "Say it again, and you'll be eating soup until you die!", EMOTE_ONESHOT_ATTACK_UNARMED, true); });
    return true;
}

class drums_stonard_player : public PlayerScript
{
public:
    drums_stonard_player() : PlayerScript("drums_stonard_player", { PLAYERHOOK_ON_UPDATE, PLAYERHOOK_ON_PLAYER_COMPLETE_QUEST, PLAYERHOOK_ON_PLAYER_QUEST_ACCEPT, PLAYERHOOK_ON_QUEST_ABANDON }) { }
    static bool Ours(uint32 q) { return q >= 130031 && q <= 130043; }
    void OnPlayerQuestAccept(Player* p, Quest const* q) override { if (Ours(q->GetQuestId())) p->UpdateObjectVisibility(); }
    void OnPlayerQuestAbandon(Player* p, uint32 q) override { if (Ours(q)) p->UpdateObjectVisibility(); }
    void OnPlayerCompleteQuest(Player* p, Quest const* q) override { if (q->GetQuestId() == ChangedWatch) MySeal(p); if (Ours(q->GetQuestId())) p->UpdateObjectVisibility(); }
    struct Clock : DataMap::Base { uint32 timer = 0; };
    void OnPlayerUpdate(Player* p, uint32 diff) override
    {
        if (p->GetMapId() != EasternKingdoms || !p->IsInWorld() || p->IsBeingTeleported()) return;
        Clock& t = *p->CustomData.GetDefault<Clock>("drums_stonard"); if ((t.timer += diff) < 1000) return;
        t.timer = 0; if (!p->IsAlive() || p->IsInFlight() || p->GetTeamId() != TEAM_HORDE) return;
        uint64 const now = Now();
        if (Close(p, Bar, 400.0f, 80.0f))
        {
            if (Done(p, Dispatch) && !Remembers(p, RuagGone) && p->GetExactDist2d(-10460.9f, -3319.1f) > 55.0f) { Remember(p, RuagGone); p->UpdateObjectVisibility(); }
            if (!Done(p, PaidInFull) && Close(p, Bar, 75.0f, 15.0f))
            {
                if (now >= NextGuest && !(Guest && p->GetMap()->GetCreature(Guest))) SitDown(p);
                if (!Arguing && Guest && Close(p, Bar, 13.0f, 6.0f) && !p->IsInCombat()) TheBill(p);
            }
            if (!Done(p, WestRoad) && Along(p, ToTheGate, 45.0f))
            {
                if (!NextPack) NextPack = In(90 * Second, 4 * Minute);
                if (now >= NextPack) { NextPack = In(10 * Minute, 17 * Minute); OnWatch(p); }
            }
        }
        else if (Done(p, Dispatch) && !Remembers(p, RuagGone)) Remember(p, RuagGone);
        if (Close(p, Rock, 260.0f, 90.0f))
        {
            if (Done(p, OnTheHill) && !Remembers(p, GuardGone) && p->GetExactDist2d(-6655.9f, -2237.0f) > 60.0f) { Remember(p, GuardGone); p->UpdateObjectVisibility(); }
            if (now >= NextWord && !p->IsInCombat())
            {
                if (Done(p, NoBlood) && !Done(p, NobodyTalks) && !Held(p, NobodyTalks)) Whisper(p);
                else if (Done(p, NobodyTalks) && !Done(p, Dreadmaul) && !Held(p, Dreadmaul)) SayItAgain(p);
            }
        }
        if (Done(p, NoBlood) && !Done(p, Passage) && now >= NextScout && Along(p, Camp, 70.0f)) { NextScout = In(5 * Minute, 8 * Minute); Through(p); }
    }
};
}
namespace Drums
{
void Turn(Creature* c, Unit* foe) { if (drums_turncoat* ai = dynamic_cast<drums_turncoat*>(c->AI())) ai->Rise(foe); }
void LetThemGo(Player* p, Creature* dorgun)
{
    ObjectGuid const who = p->GetGUID();
    dorgun->m_Events.AddEventAtOffset([dorgun, who]
    {
        Player* p = ObjectAccessor::GetPlayer(*dorgun, who); if (!p || p->GetQuestStatus(WestRoad) != QUEST_STATUS_INCOMPLETE || Count(p, WestRoad, RoadCredit)) return;
        uint32 i = 0;
        for (auto const& one : Leavers)
        {
            Creature* c = Call(p->GetMap(), one.entry, one.at); if (!c) continue;
            c->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP); c->setActive(true); Limit(c, 4min); if (i > 1) c->SetStandState(UNIT_STAND_STATE_SIT);
            At(c, Milliseconds(1200 + 500 * i), [](Creature* c) { c->SetStandState(UNIT_STAND_STATE_STAND); });
            At(c, Milliseconds(3200 + 1700 * i), [](Creature* c) { Walk(c, West, [](Creature* c) { c->DespawnOrUnsummon(); }); });
            ++i;
        }
        p->KilledMonsterCredit(RoadCredit); p->UpdateObjectVisibility();      // whoever stood there is gone for him, and these walk off
    }, 4500ms);
}
}
namespace Drums::Test
{
bool Bill(Player* p) { return p->GetMapId() == EasternKingdoms && Close(p, Bar, 40.0f) && TheBill(p); }
bool Boots(Player* p) { return p->GetMapId() == EasternKingdoms && Along(p, ToTheGate, 90.0f) && OnWatch(p); }
bool Pass(Player* p) { return p->GetMapId() == EasternKingdoms && Along(p, Camp, 120.0f) && Through(p); }
bool Whispers(Player* p) { return p->GetMapId() == EasternKingdoms && Whisper(p); }
bool Quarrel(Player* p) { return p->GetMapId() == EasternKingdoms && SayItAgain(p); }
}
void AddSC_drums_stonard() { new drums_talk(); new drums_turncoat_script(); new drums_stonard_player(); }
