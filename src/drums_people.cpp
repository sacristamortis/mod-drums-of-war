// Drums of War: who stands where for whom, and the scenes in Orgrimmar, at the lumber camp, with Gurda Ragescar at Camp Taurajo and in Desolace.
// Nobody is moved into another phase: a creature is simply not seen by the player for whom he is no longer there.
#include "drums_common.h"
#include "AllCreatureScript.h"
#include "CombatAI.h"
#include "GossipDef.h"
#include "GuardAI.h"
#include "ObjectMgr.h"
#include "PassiveAI.h"
#include "ReactorAI.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "SmartAI.h"

namespace
{
using namespace Drums;
Position const GurdaHome{ 1937.83f, -2337.02f, 92.7938f, 1.3439f }, Monument{ 1632.6f, -3075.2f, 86.0f, 0.0f }, Grave{ -1787.19f, -2375.77f, 91.7681f, 2.77507f }, Taurajo{ -2388.166f, -1894.9537f, 95.92879f, 2.2782772f }, Workplace{ 2408.5723f, -3296.2017f, 101.7332f, 0.7530259f };
Position const Junction{ -10390.0f, -2637.0f, 25.0f, 0.0f };
Position const HallGuardAt{ 1920.6519f, -4138.0894f, 40.561478f, 1.630745f };

// ================================================================ who is there for whom
bool Stays(Creature const* c, Player const* p)
{
    if (p->IsGameMaster()) return true;
    switch (c->GetEntry())
    {
        case 4668: case 4685: case 4705: case 13836: return !Done(p, Master) || !InRavine(c);
        case WifeBody: return !Remembers(p, AtRest);
        case MankrikRests: return Remembers(p, AtRest);
        case MorgashBlade: return (Held(p, AmongBlade) || Done(p, AmongBlade)) && !Done(p, Master);
        case TongaWaits: return !With(p, Tonga);
        case MankrikWaits: return !With(p, MankrikRoad) && !Done(p, Consumed);
        case NeeruHimself: return !Done(p, Stone) || Held(p, Puzzling);
        case Gurda: return !Remembers(p, GurdaGone);
        case 3265: case 3266: case 3267: case 3268: case 3269: case 3271: case 3438: return CampLives(p);
        case MankrikTaurajo:
        {
            Company const* c = p->CustomData.Get<Company>("drums_company");
            return Done(p, Consumed) && !With(p, MankrikRoad) && !Remembers(p, AtRest) && !((Held(p, Kraul) || Held(p, NewAllies)) && c && c->taurajoLeft);
        }
        case Morgash: return (Held(p, Lieutenant) || Done(p, Lieutenant)) && !Done(p, Stone);
        case Dorgun: return !Remembers(p, DorgunGone);
        case HallGuard: return Held(p, Stone);
        case DeadScout: return !Done(p, SecondScout);
        // Stonard and Kargath
        case StonardScout: return !WatchChanged(p) || c->GetHomePosition().GetExactDist2d(&Junction) > 70.0f;
        case StonardOrc: return c->GetSpawnId() == 34152 ? !Done(p, WestRoad) && p->GetQuestStatus(WestRoad) != QUEST_STATUS_COMPLETE : !Done(p, NoBlood);
        case Ruag: return !Remembers(p, RuagGone);
        case KargathGrunt: return c->GetSpawnId() != 6899 || !Remembers(p, GuardGone);
        case Greth: return !With(p, GrethFights);
        case Wolf: return !Done(p, OnTheHill);
        case WolfLies: return Done(p, OnTheHill);
        case DorgunStonard: return Done(p, NoRecruits) && !With(p, DorgunFights) && !Held(p, WestRoad) && !Done(p, WestRoad);
        case HargulTower: return (Held(p, Splinterspear) || Done(p, Splinterspear)) && !Held(p, WestRoad) && !Done(p, WestRoad);
        case DorgunRoad: case Deserter: return Held(p, WestRoad) && !Count(p, WestRoad, RoadCredit);
        // the end
        case BridgeSoldier: return p->GetQuestStatus(OppositeSides) == QUEST_STATUS_INCOMPLETE;
        case ComeHome: case GruntWithAxe: return Done(p, DorgunsAxe);
        case GruntWaits: return Held(p, DorgunsAxe);
        // the centaurs
        case Kanati: return !Held(p, SplithoofCrag);
        case KanatiWaits: return p->GetQuestStatus(SplithoofCrag) == QUEST_STATUS_INCOMPLETE && !With(p, KanatiFights);
        case Cliffwatcher: return !Done(p, FifthClan) || Done(p, OneKhan);
        case CliffAtWalker: return Done(p, FifthClan) && !Done(p, OneKhan) && !Ahead(p);
        case Nataka: return !Ahead(p);
        case NatakaBluff: case CliffBluff: return AtTheHorn(p);
        // the harpies
        case Darsok: return !Done(p, Bloodline) || Done(p, LastNest);
        case DarsokHere: return Done(p, Bloodline) && !Done(p, LastNest) && !With(p, DarsokFights);
        case 4022: case 4023: case 4024: case 4025: case 4026: case 4027: case 5930: case 12579: return !Done(p, LastNest);
        case MankrikDune: return p->GetQuestStatus(SealAscension) == QUEST_STATUS_INCOMPLETE && !With(p, MankrikDragon);
        default: return true;
    }
}
// Blizzard's own people with Blizzard's own scripts, only that not everybody sees them.
template <class Base> struct Standing : public Base
{
    explicit Standing(Creature* c) : Base(c) { }
    bool CanBeSeen(Player const* p) override { return Stays(this->me, p); }
    bool CanAIAttack(Unit const* who) const override { Player const* p = who->GetCharmerOrOwnerPlayerOrPlayerItself(); return !p || Stays(this->me, p); }
};
// The Burning Blade: whoever wears the insignia is one of theirs, until he strikes one of them.
struct Fooled : public Standing<SmartAI>
{
    explicit Fooled(Creature* c) : Standing<SmartAI>(c) { }
    void Struck(Unit* by) { Player* p = by ? by->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr; if (p && Disguised(p, me)) Of(p).exposed = true; }
    bool CanAIAttack(Unit const* who) const override { Player const* p = who->GetCharmerOrOwnerPlayerOrPlayerItself(); return !p || (Stays(me, p) && !Disguised(p, me)); }
    void JustEngagedWith(Unit* who) override { Struck(who); Standing<SmartAI>::JustEngagedWith(who); }
    void DamageTaken(Unit* by, uint32& damage, DamageEffectType type, SpellSchoolMask school) override { Struck(by); Standing<SmartAI>::DamageTaken(by, damage, type, school); }
};
// Whoever stands guard at Kargath and Stonard. He has heard the whistling on the hill, and he keeps out of it.
template <class Base> struct Post : public Standing<Base>
{
    explicit Post(Creature* c) : Standing<Base>(c) { }
    bool CanAIAttack(Unit const* who) const override { return who->GetEntry() != Urgok && Standing<Base>::CanAIAttack(who); }
};
// A stable master, with what the core lets every stable master do
struct Stable : public Standing<SmartAI>
{
    explicit Stable(Creature* c) : Standing<SmartAI>(c) { }
    void sGossipSelect(Player* p, uint32 menu, uint32 option) override
    {
        SmartAI::sGossipSelect(p, menu, option);
        static constexpr uint32 pets[] = { 54573, 54611, 54619, 54631, 54634, 54677, 54688 };
        if (menu == 9820 && option < std::size(pets)) { p->CastSpell(p, pets[option], false); CloseGossipMenuFor(p); }
    }
};
// What the core would have given him, only that not everybody sees him
CreatureAI* Ordinary(Creature* c)
{
    if (c->GetAIName() == "SmartAI") return new Standing<SmartAI>(c);
    if (!c->GetAIName().empty() || c->GetScriptId()) return nullptr;
    if (c->IsCivilian() || c->IsNeutralToAll()) return new Standing<ReactorAI>(c);
    return new Standing<AggressorAI>(c);
}
// The raiders of Torek's Assault: Blizzard's script sends all three to the same spot behind him
struct Rank : public SmartAI
{
    explicit Rank(Creature* c) : SmartAI(c) { }
    uint32 tick = 0; bool own = false;
    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff); if ((tick += diff) < 300) return;
        tick = 0; if (me->GetVictim() || me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE) { own = false; return; }
        if (own) return;
        if (Creature* t = me->FindNearestCreature(TorekHimself, 80.0f)) { uint32 const i = me->GetSpawnId() % 3; own = true; me->GetMotionMaster()->MoveFollow(t, i == 1 ? 5.0f : 3.0f, float(M_PI) * (i == 0 ? 0.78f : i == 1 ? 1.0f : 1.22f)); }
    }
};
class drums_standing : public AllCreatureScript
{
public:
    drums_standing() : AllCreatureScript("drums_standing") { }
    CreatureAI* GetCreatureAI(Creature* c) const override
    {
        if (!c->GetSpawnId()) return nullptr;
        bool const smart = c->GetAIName() == "SmartAI", plain = c->GetAIName().empty() && !c->GetScriptId();
        if (c->GetMapId() == EasternKingdoms) switch (c->GetEntry())
        {
            case StonardScout: case StonardOrc: case Ruag: case KargathGrunt:
                if (!plain) return nullptr;
                if (c->IsGuard()) return new Post<GuardAI>(c);
                if (c->IsCivilian() || c->IsNeutralToAll()) return new Post<ReactorAI>(c);
                return new Post<AggressorAI>(c);
            case Greth: return c->GetScriptName() == "npc_stable_master" ? new Stable(c) : nullptr;
            default: return nullptr;
        }
        if (c->GetMapId() != Kalimdor) return nullptr;
        switch (c->GetEntry())
        {
            case 4663: case 4664: case 4665: case 4666: case 4667: case 4668: case 4705: case 13019: return smart ? new Fooled(c) : nullptr;
            case 4685: case 13836: case WifeBody: case TongaWaits: case NeeruHimself: case Gurda: case 3265: case 3266: case 3267: case 3268: case 3269: case 3271: case 3438:
                return smart ? static_cast<CreatureAI*>(new Standing<SmartAI>(c)) : plain ? new Standing<AggressorAI>(c) : nullptr;
            case Kanati: case Cliffwatcher: case Nataka: case Darsok: case 4022: case 4023: case 4024: case 4025: case 4026: case 4027: case 5930: case 12579: return Ordinary(c);
            case Raider: return smart ? new Rank(c) : nullptr;
            default: return nullptr;
        }
    }
};
struct drums_people : public NullCreatureAI
{
    drums_people(Creature* c) : NullCreatureAI(c) { }
    bool CanBeSeen(Player const* p) override { return !me->GetSpawnId() || Stays(me, p); }
    void sGossipSelect(Player* p, uint32 menu, uint32) override      // the last thing one says to Dorgun
    {
        if (me->GetEntry() == KanatiWaits && menu == 9800121) { CloseGossipMenuFor(p); Bring(p, KanatiFights, me->GetPosition()); return; }
        if (me->GetEntry() == MankrikDune && menu == 9800123) { CloseGossipMenuFor(p); Bring(p, MankrikDragon, me->GetPosition()); return; }
        if (me->GetEntry() == Dorgun && menu == 9800012 && p->GetQuestStatus(NoRecruits) == QUEST_STATUS_INCOMPLETE && !p->GetReqKillOrCastCurrentCount(NoRecruits, DorgunCredit)) p->KilledMonsterCredit(DorgunCredit);
        if (me->GetEntry() == MorgashBlade && menu == 9800023 && p->GetQuestStatus(AmongBlade) == QUEST_STATUS_INCOMPLETE && !p->GetReqKillOrCastCurrentCount(AmongBlade, MorgashCredit)) p->KilledMonsterCredit(MorgashCredit);
        if (me->GetEntry() == DorgunRoad && menu == 9800034 && p->GetQuestStatus(WestRoad) == QUEST_STATUS_INCOMPLETE && !Count(p, WestRoad, RoadCredit)) LetThemGo(p, me);
    }
};
class drums_people_script : public CreatureScript
{
public:
    drums_people_script() : CreatureScript("drums_people") { }
    CreatureAI* GetAI(Creature* c) const override { return new drums_people(c); }
    bool OnGossipHello(Player* p, Creature* c) override
    {
        if (c->GetEntry() == DorgunRoad && !Count(p, WestRoad, HargulRoad)) { SendGossipMenuFor(p, 9800036, c->GetGUID()); return true; }      // first there is Hargul
        if (c->GetEntry() != DeadScout || p->GetQuestStatus(SecondScout) != QUEST_STATUS_INCOMPLETE) return false;
        if (!p->HasItemCount(ReportItem, 1) && !p->AddItem(ReportItem, 1)) return true;      // his bags are full, and the game has told him so
        if (!p->GetReqKillOrCastCurrentCount(SecondScout, DeadScout)) p->KilledMonsterCredit(DeadScout);
        ClearGossipMenuFor(p); SendGossipMenuFor(p, 9800014, c->GetGUID());
        return true;
    }
};

// ================================================================ Thrall sends for Neeru
uint64 HallBusy = 0;
std::vector<Position> const HallWay = { { 1922.2755f, -4160.5845f, 40.60776f, 4.776268f }, { 1922.6562f, -4166.5366f, 41.127907f, 4.776268f }, { 1923.4918f, -4179.5996f, 41.15528f, 4.776268f }, { 1923.7251f, -4183.246f, 42.152985f, 4.776268f }, { 1925.4777f, -4210.644f, 42.322376f, 4.776268f },
    { 1925.7422f, -4214.7793f, 41.173065f, 4.776268f }, { 1926.2588f, -4222.855f, 41.173065f, 4.776268f }, { 1926.4829f, -4226.3604f, 42.322124f, 4.776268f }, { 1927.7592f, -4246.3115f, 41.90343f, 4.776268f }, { 1928.5894f, -4259.291f, 38.13664f, 4.776268f } };
// He is Warchief: he says it standing, and nobody has to wait for his gestures.
void Say(Creature* t, char const* text, uint32 emote, ObjectGuid const& who, bool loud = false) { if (Player* p = ObjectAccessor::GetPlayer(*t, who)) { if (emote != EMOTE_ONESHOT_POINT && p->GetDistance(t) < 30.0f) t->SetFacingToObject(p); Speak(t, Fill(text, p).c_str(), emote, loud); } }
void Verdict(Creature* t, ObjectGuid const& who)
{
    t->m_Events.AddEventAtOffset([t, who] { Say(t, "I should have done this long ago.", EMOTE_ONESHOT_NO, who); }, 3500ms);
    t->m_Events.AddEventAtOffset([t, who] { Say(t, "The Burning Blade is strongest in Desolace, and he will run to them. Keldran is leading the fight against them there.", EMOTE_ONESHOT_TALK, who); }, 8s);
    t->m_Events.AddEventAtOffset([t, who] { Say(t, "Speak with Craven Drok in the Cleft of Shadow, and he will take you into it. Find Neeru, $n.", EMOTE_ONESHOT_POINT, who); }, 16s);
    t->m_Events.AddEventAtOffset([t] { t->SetFacingTo(t->GetHomePosition().GetOrientation()); HallBusy = 0; }, 24s);
}
bool Summoned(Player* p)
{
    Creature* t = p->FindNearestCreature(Thrall, 60.0f);
    if (!t || t->IsInCombat() || Now() < HallBusy) return false;
    HallBusy = Now() + 100 * Second; ObjectGuid const who = p->GetGUID();
    Creature* g = Call(p->GetMap(), HallGuard, HallGuardAt); if (g) { g->setActive(true); Limit(g, 100s); }
    ObjectGuid const guard = g ? g->GetGUID() : ObjectGuid::Empty;
    t->m_Events.AddEventAtOffset([t, who] { Say(t, "Guard! Bring me Neeru Fireblade!", EMOTE_ONESHOT_POINT, who, true); }, 1500ms);
    t->m_Events.AddEventAtOffset([t, guard, who]
    {
        Creature* g = t->GetMap()->GetCreature(guard); ObjectGuid const chief = t->GetGUID();
        if (!g) { Verdict(t, who); return; }
        g->HandleEmoteCommand(EMOTE_ONESHOT_SALUTE);
        g->m_Events.AddEventAtOffset([g, chief, who]
        {
            Walk(g, HallWay, [chief, who](Creature* g)
            {
                g->SetVisible(false);
                g->m_Events.AddEventAtOffset([g, chief, who]
                {
                    std::vector<Position> back(HallWay.rbegin() + 1, HallWay.rend()); back.push_back(HallGuardAt); g->SetVisible(true);
                    Walk(g, back, [chief, who](Creature* g)
                    {
                        Speak(g, "His fire is still burning, Warchief. He's gone.", EMOTE_ONESHOT_NO); Limit(g, 40s);
                        if (Creature* t = g->GetMap()->GetCreature(chief)) Verdict(t, who);
                    }, true);
                }, 6s);
            }, true);
        }, 1800ms);
    }, 4s);
    return true;
}
// What Neeru has asked for is over. He is gone.
void Forget(Player* p, uint32 quest)
{
    uint16 const slot = p->FindQuestSlot(quest); if (slot >= MAX_QUEST_LOG_SIZE) return;
    p->TakeQuestSourceItem(quest, false); p->AbandonQuest(quest); p->RemoveActiveQuest(quest); p->SetQuestSlot(slot, 0);
}

// ================================================================ Gurda Ragescar tries out what the book has taught her
uint64 Trying = 0;
constexpr uint32 ShredderLook = 1303;
bool Shred(Player* p)
{
    Creature* g = p->FindNearestCreature(Gurda, 40.0f); if (!g || !g->IsAlive() || g->IsInCombat() || Now() < Trying) return false;
    Trying = Now() + 90 * Second; g->DeMorph();
    auto at = [g](Milliseconds t, auto f) { g->m_Events.AddEventAtOffset([g, f] { if (g->IsAlive()) f(g); }, t); };
    at(1200ms, [](Creature* c) { Speak(c, "Let's see if the book was worth it.", EMOTE_ONESHOT_TALK); });
    at(4500ms, [](Creature* c) { c->SetFacingTo(Position::NormalizeOrientation(GurdaHome.GetOrientation() + float(M_PI))); });
    at(5200ms, [](Creature* c) { c->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_USE_STANDING_NO_SHEATHE); });
    at(12s, [](Creature* c) { c->SetUInt32Value(UNIT_NPC_EMOTESTATE, 0); c->SetDisplayId(ShredderLook); });
    at(14s, [](Creature* c)
    {
        Walk(c, { { 1938.3488f, -2336.03f, 92.659515f, 4.7571077f }, { 1957.5281f, -2317.8218f, 90.9336f, 0.75942945f }, { 1973.1112f, -2315.0146f, 90.5727f, 0.17823464f }, { 1989.8969f, -2310.3276f, 91.74707f, 0.30782536f } }, [](Creature* c)
        {
            for (uint32 i = 0; i < 3; ++i) c->m_Events.AddEventAtOffset([c] { c->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_UNARMED); }, Milliseconds(600 + 1500 * i));
            c->m_Events.AddEventAtOffset([c]
            {
                Walk(c, { { 1973.1112f, -2315.0146f, 90.5727f, 3.3f }, { 1957.5281f, -2317.8218f, 90.9336f, 3.9f }, GurdaHome }, [](Creature* c) { c->SetHomePosition(GurdaHome); Speak(c, "Ha! It works!", EMOTE_ONESHOT_CHEER, true); });
            }, 5500ms);
        });
    });
    at(8min, [](Creature* c) { if (Now() >= Trying) c->DeMorph(); });      // for whoever has not yet brought her the book
    return true;
}

// ================================================================ the lumber camp
std::vector<Position> const CampRoad = { { 2402.8215f, -3301.5403f, 101.66502f, 0.0f }, { 2419.6157f, -3338.8691f, 102.86934f, 0.0f }, { 2454.8816f, -3376.7932f, 102.31172f, 0.0f }, { 2497.0344f, -3407.0674f, 101.92194f, 0.0f }, { 2531.9763f, -3416.1648f, 101.92554f, 0.0f },
    { 2559.4336f, -3435.9524f, 103.46252f, 0.0f }, { 2599.5847f, -3453.8435f, 106.234146f, 0.0f }, { 2662.067f, -3457.3423f, 111.69631f, 0.0f } };
uint64 NextWorker = 0;
bool Desert(Player* p)
{
    Creature* c = Call(p->GetMap(), Peon, { 2281.3354f, -3276.009f, 101.47571f, 6.2f }); if (!c) return false;
    c->setActive(true); Limit(c, 5min);
    std::vector<Position> way = { { 2380.6711f, -3284.0835f, 101.56514f, 0.0f } }; way.insert(way.end(), CampRoad.begin(), CampRoad.end());
    c->m_Events.AddEventAtOffset([c, way] { Walk(c, way, [](Creature* c) { c->DespawnOrUnsummon(); }); }, 500ms);
    // he says it when he comes by somebody
    for (uint32 i = 1; i < 90; ++i) c->m_Events.AddEventAtOffset([c]
    {
        if (c->GetSheath() == SHEATH_STATE_RANGED) return;      // said already
        Player* p = c->SelectNearestPlayer(16.0f); if (!p) return;
        c->SetSheath(SHEATH_STATE_RANGED); c->Say("Let somebody else chop their trees.", LANG_UNIVERSAL);
    }, Milliseconds(2000 * i));
    return true;
}
void DorgunGoes(Player* p)
{
    Creature* c = Call(p->GetMap(), DorgunLeaves, Workplace); if (!c) return;
    Remember(p, DorgunGone); p->UpdateObjectVisibility(); c->setActive(true); Limit(c, 5min);
    c->m_Events.AddEventAtOffset([c] { Speak(c, "Stonard. At least they'll give me a weapon there.", EMOTE_ONESHOT_TALK); }, 1500ms);
    c->m_Events.AddEventAtOffset([c] { Walk(c, { CampRoad.begin() + 1, CampRoad.end() }, [](Creature* c) { c->DespawnOrUnsummon(); }); }, 5500ms);
}

// ================================================================ at the cage
void AtTheCage(Player* p)
{
    Creature* pig = p->FindNearestCreature(Mangletooth, 40.0f); Creature* m = p->FindNearestCreature(MankrikTaurajo, 40.0f); if (!pig || !m) return;
    Remember(p, CageSeen); ObjectGuid const who = p->GetGUID(), mankrik = m->GetGUID();
    pig->m_Events.AddEventAtOffset([pig] { Speak(pig, "So the crone is dead. <snort> Will you kill Mangletooth now?", EMOTE_ONESHOT_QUESTION); }, 1500ms);
    pig->m_Events.AddEventAtOffset([pig, who, mankrik] { Creature* m = pig->GetMap()->GetCreature(mankrik); Player* p = ObjectAccessor::GetPlayer(*pig, who); if (m && p) { Tell(p, m, "Not today. You're still useful.", false); m->HandleEmoteCommand(EMOTE_ONESHOT_TALK); } }, 6500ms);
    pig->m_Events.AddEventAtOffset([pig] { Speak(pig, "<snort> That is what my tribe said, too.", EMOTE_ONESHOT_TALK); }, 11s);
}

// After the Downs: Mankrik opens the cage.
void TheCageOpens(Player* p)
{
    Creature* pig = p->FindNearestCreature(Mangletooth, 40.0f); Creature* m = p->FindNearestCreature(MankrikTaurajo, 40.0f); if (!pig || !m) return;
    Remember(p, CageOpened); ObjectGuid const who = p->GetGUID(), mankrik = m->GetGUID();
    auto he = [pig, who, mankrik](Milliseconds t, char const* text, uint32 emote) { pig->m_Events.AddEventAtOffset([pig, who, mankrik, text, emote] { Creature* m = pig->GetMap()->GetCreature(mankrik); Player* p = ObjectAccessor::GetPlayer(*pig, who); if (!m || !p) return; Tell(p, m, text, false); m->HandleEmoteCommand(emote); }, t); };
    pig->m_Events.AddEventAtOffset([pig, mankrik] { if (Creature* m = pig->GetMap()->GetCreature(mankrik)) { m->SetUInt32Value(UNIT_NPC_EMOTESTATE, 0); m->SetSheath(SHEATH_STATE_UNARMED); m->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_UNARMED); } }, 1s);
    he(2500ms, "It's open, pig. Get out.", EMOTE_ONESHOT_POINT);
    pig->m_Events.AddEventAtOffset([pig] { Speak(pig, "Mangletooth has no tribe. <snort> Where would he go?", EMOTE_ONESHOT_QUESTION); }, 6500ms);
    he(10500ms, "Not my problem.", EMOTE_ONESHOT_NO);
    pig->m_Events.AddEventAtOffset([pig] { Speak(pig, "<snort> Mangletooth stays.", EMOTE_ONESHOT_YES); }, 16s);
    he(19500ms, "Then shut up about widowers.", EMOTE_ONESHOT_TALK);
}

// ================================================================ Desolace: whoever is led away to the east
std::vector<Position> const EastRoad = { { -440.81284f, 1707.69f, 125.472145f, 3.73f }, { -456.8144f, 1697.6058f, 119.722275f, 3.7f }, { -461.2655f, 1685.938f, 115.003716f, 4.35f }, { -461.1677f, 1674.5844f, 109.948326f, 4.72f }, { -460.11914f, 1666.3347f, 108.27108f, 4.84f },
    { -467.1756f, 1655.293f, 105.087166f, 4.14f }, { -476.04132f, 1633.3568f, 99.541794f, 4.33f }, { -475.35703f, 1599.7917f, 95.26832f, 4.73f }, { -463.72644f, 1585.8657f, 93.46323f, 5.41f }, { -451.53537f, 1567.3367f, 92.42864f, 5.29f } };
Position const EastGate{ -431.70294f, 1713.7871f, 127.61851f, 3.731408f };
uint64 NextMarch = 0, MarchEnds = 0;
bool March(Player* p)
{
    if (Now() < MarchEnds) return false;      // one group at a time
    MarchEnds = Now() + 80 * Second;
    Creature* first = Call(p->GetMap(), Guide, EastGate); if (!first) return false;
    first->setActive(true); Limit(first, 4min); ObjectGuid const lead = first->GetGUID();
    auto go = [](Creature* c) { Walk(c, EastRoad, [](Creature* c) { c->DespawnOrUnsummon(); }); };
    first->m_Events.AddEventAtOffset([first, go] { go(first); }, 300ms);
    for (uint32 i = 1; i <= 3; ++i) first->m_Events.AddEventAtOffset([first, go, i, lead]
    {
        Creature* c = Call(first->GetMap(), YoungOrc, EastGate); if (!c) return;
        c->setActive(true); Limit(c, 4min); c->m_Events.AddEventAtOffset([c, go] { go(c); }, 200ms);
        if (i != 1) return;
        for (uint32 n = 1; n < 60; ++n) c->m_Events.AddEventAtOffset([c, lead]      // when somebody is there to hear it
        {
            if (c->GetSheath() == SHEATH_STATE_RANGED || !c->SelectNearestPlayer(20.0f)) return;
            c->SetSheath(SHEATH_STATE_RANGED); c->Say("How much farther?", LANG_UNIVERSAL);
            c->m_Events.AddEventAtOffset([c, lead] { if (Creature* g = c->GetMap()->GetCreature(lead)) g->Say("Until I say stop. Move!", LANG_UNIVERSAL); }, 2500ms);
        }, Milliseconds(1000 * n));
    }, Milliseconds(1500 * i));
    return true;
}
// Ghost Walker Post, when Takata has read the letter
void SoItIsThrall(Player* p)
{
    Creature* t = p->FindNearestCreature(Takata, 40.0f); Creature* m = p->FindNearestCreature(Maurin, 70.0f); if (!t || !m) return;
    ObjectGuid const other = m->GetGUID();
    t->m_Events.AddEventAtOffset([t, other] { if (Creature* m = t->GetMap()->GetCreature(other)) { m->SetFacingToObject(t); Speak(m, "So it's Thrall.", EMOTE_ONESHOT_TALK, true); } }, 1500ms);
    t->m_Events.AddEventAtOffset([t, other] { if (Creature* m = t->GetMap()->GetCreature(other)) t->SetFacingToObject(m); Speak(t, "Say that again, warlock, and I will cut out your tongue.", EMOTE_ONESHOT_POINT); }, 5s);
    t->m_Events.AddEventAtOffset([t, other] { t->SetFacingTo(t->GetHomePosition().GetOrientation()); if (Creature* m = t->GetMap()->GetCreature(other)) m->SetFacingTo(m->GetHomePosition().GetOrientation()); }, 11s);
}
// Thrall's hall, when he has read it: Eitrigg comes over
uint64 AskBusy = 0;
bool NotWhatIAsked(Player* p)
{
    Creature* t = p->FindNearestCreature(Thrall, 60.0f); Creature* e = p->FindNearestCreature(Eitrigg, 110.0f); if (!t || !e || t->IsInCombat() || e->IsInCombat() || Now() < AskBusy) return false;
    AskBusy = Now() + 60 * Second; ObjectGuid const chief = t->GetGUID();
    e->m_Events.AddEventAtOffset([e, chief]
    {
        Walk(e, { { 1915.5f, -4140.5f, 40.6f, 1.35f } }, [chief](Creature* e)
        {
            Speak(e, "Bad news, Warchief?", EMOTE_ONESHOT_QUESTION);
            e->m_Events.AddEventAtOffset([e, chief] { if (Creature* t = e->GetMap()->GetCreature(chief)) { t->SetFacingToObject(e); Speak(t, "Neeru is dead.", EMOTE_ONESHOT_TALK); } }, 3500ms);
            e->m_Events.AddEventAtOffset([e] { Speak(e, "That's not what I asked.", EMOTE_ONESHOT_NO); }, 7500ms);
            e->m_Events.AddEventAtOffset([e, chief]
            {
                if (Creature* t = e->GetMap()->GetCreature(chief)) t->SetFacingTo(t->GetHomePosition().GetOrientation());
                Walk(e, { e->GetHomePosition() }, [](Creature*) { AskBusy = 0; });
            }, 12s);
        });
    }, 1500ms);
    return true;
}

// ================================================================ Neeru Fireblade and the two beside him
struct drums_neeru : public ScriptedAI
{
    drums_neeru(Creature* c) : ScriptedAI(c) { }
    uint32 bolt = 0, burn = 0, begin = 0; bool called = false, ready = false; ObjectGuid prey;
    bool Himself() const { return me->GetEntry() == NeeruAtLast; }
    void Reset() override
    {
        begin = 0; called = ready = false; prey.Clear(); me->SetFaction(FACTION_FRIENDLY); me->SetReactState(REACT_PASSIVE); me->SetImmuneToAll(true); if (Himself()) me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
    }
    bool CanBeSeen(Player const* p) override { return p->IsGameMaster() || !me->IsAlive() || ready || p->GetQuestStatus(Master) == QUEST_STATUS_INCOMPLETE; }
    void Rise(Unit* foe)
    {
        ready = true; bolt = 500; burn = 3000; me->SetFaction(554); me->SetImmuneToAll(false); me->SetReactState(REACT_AGGRESSIVE); me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP); AttackStart(foe);
    }
    void sGossipSelect(Player* p, uint32 menu, uint32) override
    {
        if (!Himself() || menu != 9800025 || begin || ready || p->GetQuestStatus(Master) != QUEST_STATUS_INCOMPLETE) return;
        CloseGossipMenuFor(p); me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP); me->SetFacingToObject(p); prey = p->GetGUID(); begin = 1;
        me->Say("Thrall? Then the collar... and the chasm...", LANG_UNIVERSAL); me->HandleEmoteCommand(EMOTE_ONESHOT_QUESTION);
    }
    void MoveInLineOfSight(Unit* u) override { if (ready) ScriptedAI::MoveInLineOfSight(u); }
    void JustDied(Unit*) override { if (Himself()) me->Say("He knew about me... all those years. Ask him... why he let them go...", LANG_UNIVERSAL); }
    void UpdateAI(uint32 diff) override
    {
        if (begin)
        {
            uint32 const was = begin; begin += diff; Player* p = ObjectAccessor::GetPlayer(*me, prey);
            if (!p || !p->IsAlive() || p->GetDistance(me) > 60.0f) { Reset(); return; }
            if (was < 3500 && begin >= 3500) { me->Yell("Bazzalan and Jergosh, that was you!", LANG_UNIVERSAL); me->HandleEmoteCommand(EMOTE_ONESHOT_EXCLAMATION); }
            if (begin >= 6000) { begin = 0; Of(p).exposed = true; Rise(p); for (Creature* c : Around(me, NeeruAide, 40.0f)) if (c->IsAlive()) if (drums_neeru* ai = dynamic_cast<drums_neeru*>(c->AI())) if (!ai->ready) ai->Rise(p); }      // the two beside him don't stand by
            return;
        }
        if (!ready || !UpdateVictim()) return;
        if (Himself() && !called && HealthBelowPct(51)) { called = true; me->Yell("I made you what you are!", LANG_UNIVERSAL); }
        if (me->HasUnitState(UNIT_STATE_CASTING)) return;
        bolt = bolt > diff ? bolt - diff : 0; burn = burn > diff ? burn - diff : 0;
        if (Himself() && !burn) { DoCastVictim(11962); burn = urand(16000, 21000); return; }
        if (!bolt) { DoCastVictim(Himself() ? 20298 : 18205); bolt = Himself() ? urand(4000, 5000) : urand(5500, 7500); return; }
        DoMeleeAttackIfReady();
    }
};
class drums_neeru_script : public CreatureScript { public: drums_neeru_script() : CreatureScript("drums_neeru") { } CreatureAI* GetAI(Creature* c) const override { return new drums_neeru(c); } };

// ================================================================ what the player sets off
class drums_people_player : public PlayerScript
{
public:
    drums_people_player() : PlayerScript("drums_people_player", { PLAYERHOOK_ON_UPDATE, PLAYERHOOK_ON_PLAYER_COMPLETE_QUEST, PLAYERHOOK_ON_PLAYER_QUEST_ACCEPT }) { }
    void OnPlayerQuestAccept(Player* p, Quest const* q) override
    {
        if (q->GetQuestId() == Stone && !p->HasItemCount(ReportItem, 1)) p->AddItem(ReportItem, 1);
        if (q->GetQuestId() == Kraul || q->GetQuestId() == NewAllies) Of(p).taurajoLeft = false;
        if (q->GetQuestId() == Lieutenant || q->GetQuestId() == Stone || q->GetQuestId() == CallOfFire || q->GetQuestId() == AmongBlade || q->GetQuestId() == Master) p->UpdateObjectVisibility();
    }
    void OnPlayerCompleteQuest(Player* p, Quest const* q) override
    {
        switch (q->GetQuestId())
        {
            case Stone: Summoned(p); Forget(p, BurningShadows); Forget(p, Beast); break;
            case LostPages: Shred(p); break;
            case Master: SoItIsThrall(p); break;
            case TheLetter: NotWhatIAsked(p); break;
            case NewAllies: case Kreenig: case CallOfFire: case Consumed: case Kraul: case SecondScout: break;
            default: return;
        }
        p->UpdateObjectVisibility();
    }
    struct Clock : DataMap::Base { uint32 timer = 0; };
    void OnPlayerUpdate(Player* p, uint32 diff) override
    {
        if (p->GetMapId() != Kalimdor || !p->IsInWorld() || p->IsBeingTeleported()) return;
        Clock& t = *p->CustomData.GetDefault<Clock>("drums_people"); if ((t.timer += diff) < 1000) return;
        t.timer = 0; Company& k = Of(p);
        if (k.exposed && !p->IsInCombat() && !InThunderAxe(p, 45.0f) && !InRavine(p, 45.0f)) k.exposed = false;      // they have forgotten his face
        if (!p->IsAlive() || p->IsInFlight()) return;
        uint64 const now = Now();
        // the monument: he reads it by standing before it
        if (Close(p, Monument, 10.0f, 12.0f) && p->GetQuestStatus(Stone) == QUEST_STATUS_INCOMPLETE && !p->GetReqKillOrCastCurrentCount(Stone, StoneCredit)) p->KilledMonsterCredit(StoneCredit);
        // Camp Taurajo
        if ((Held(p, Kraul) || Held(p, NewAllies)) && !k.taurajoLeft && p->GetExactDist2d(&Taurajo) > 70.0f) { k.taurajoLeft = true; p->UpdateObjectVisibility(); }
        if (Done(p, Kraul) && Close(p, Taurajo, 22.0f) && !p->IsInCombat() && !Remembers(p, CageSeen)) AtTheCage(p);
        else if (Done(p, NewAllies) && Close(p, Taurajo, 22.0f) && !p->IsInCombat() && !Remembers(p, CageOpened)) TheCageOpens(p);
        if (Done(p, NewAllies) && p->GetExactDist2d(&Taurajo) > 120.0f && p->GetExactDist2d(&Grave) > 120.0f && Remembers(p, CageOpened) && !Remembers(p, AtRest)) Remember(p, AtRest);      // the next time he is at another place, and she is not there anymore
        // Desolace
        if (Done(p, AmongBlade) && !Done(p, Master) && now >= NextMarch) for (uint32 i : { 0, 4, 7, 9 }) if (Close(p, EastRoad[i], 75.0f)) { NextMarch = now + urand(4 * 60, 7 * 60) * Second; March(p); break; }
        // the lumber camp
        if (Close(p, Workplace, 130.0f))
        {
            if (Done(p, NoRecruits) && !Remembers(p, DorgunGone) && Close(p, Workplace, 32.0f, 12.0f)) DorgunGoes(p);
            if ((Held(p, Lieutenant) || Held(p, NoRecruits)) && now >= NextWorker) { NextWorker = now + (NextWorker ? urand(150, 280) : 5) * Second; if (NextWorker > now + 10 * Second) Desert(p); }
        }
        // Gurda has left as soon as nobody is there to see it
        if (Done(p, LostPages) && p->GetExactDist2d(&GurdaHome) > 110.0f && !Remembers(p, GurdaGone)) Remember(p, GurdaGone);
    }
};
}
namespace Drums::Test
{
bool Hall(Player* p) { return p->GetMapId() == Kalimdor && Summoned(p); }
bool Shredder(Player* p) { return p->GetMapId() == Kalimdor && Shred(p); }
bool Marching(Player* p) { return p->GetMapId() == Kalimdor && Close(p, EastRoad[6], 160.0f, 60.0f) && March(p); }
bool Asking(Player* p) { return p->GetMapId() == Kalimdor && NotWhatIAsked(p); }
bool Worker(Player* p) { return p->GetMapId() == Kalimdor && Close(p, Workplace, 200.0f) && Desert(p); }
}
void AddSC_drums_people() { new drums_standing(); new drums_people_script(); new drums_neeru_script(); new drums_people_player(); }
