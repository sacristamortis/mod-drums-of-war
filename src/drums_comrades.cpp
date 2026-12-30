// Drums of War: who comes along with the player. Tonga Runetotem to the Stagnant Oasis, Mankrik against the Bristleback and into
// Razorfen Kraul and Razorfen Downs, Dorgun to the coast of the swamp and into the Ruins of Thaurissan, Greth up the hill at Kargath. One at a time. They fight what the player fights, they can't die, and what they kill is his.
#include "drums_common.h"
#include "ScriptMgr.h"

namespace
{
using namespace Drums;
Position const FireAt{ -7699.3f, -1536.0f, 131.9f, 0.0f }, Ruins{ -7780.0f, -2040.0f, 134.0f, 0.0f }, Beach{ -10885.0f, -4180.0f, 5.0f, 0.0f }, Fissure{ -1275.51f, -3012.4f, 71.2432f, 0.0f }, Wife{ -1787.19f, -2375.77f, 91.7681f, 2.77507f }, Gate{ 1943.8f, 1549.0f, 82.0f, 4.52f }, DownsGate{ 2592.5f, 1102.5f, 51.6f, 1.6f }, Crates{ 418.84818f, 19.09156f, -70.65307f, 5.7054696f }, Guzzler{ 888.5f, -178.0f, -43.0f, 0.0f };
constexpr uint32 KraulMap = 47, DownsMap = 129, DepthsMap = 230;
enum Said : uint32 { Water = 1, SeedsGrow = 2, Meet = 4, Ramtusk = 8, Agathelos = 16, Rotting = 32, Crone = 64, CroneDies = 128, Over = 256, EnoughOfIt = 512, Withered = 1024, Eater = 2048, Fire = 4096, Lich = 8192, FirstCrab = 16384, HalfOfThem = 32768, AllOfThem = 65536, FirstReaver = 131072, HalfOfThose = 262144, LastReaver = 524288, GoingBack = 1048576, Psst = 1u << 21, Hiding = 1u << 22, TooLoud = 1u << 23, Tavern = 1u << 24, General = 1u << 25, GeneralDies = 1u << 26, Debt = 1u << 27, Dust = 1u << 28, KhanDies = 1u << 29, Stench = 1u << 30, Wobbling = 1u << 31 };
// Greth's way from his stable to the hill
std::vector<Position> const HillWay = { { -6678.5034f, -2171.4597f, 244.16048f, 4.9046454f }, { -6676.8887f, -2184.6755f, 245.29611f, 4.833961f }, { -6671.089f, -2209.7168f, 251.25932f, 4.9399886f }, { -6657.555f, -2233.8923f, 255.66571f, 5.22273f }, { -6660.1304f, -2247.981f, 260.99686f, 4.531583f }, { -6657.9917f, -2253.3228f, 261.5776f, 5.0931387f } };
bool Bristleback(uint32 e) { return e == 3258 || e == 3260 || e == 3261 || e == 3263; }

struct drums_comrade : public ScriptedAI
{
    drums_comrade(Creature* c) : ScriptedAI(c) { OneOfHis(c); me->SetReactState(REACT_DEFENSIVE); }
    enum { Waiting, Following, Busy, Leaving, Leading } now = Following;
    uint32 taunt = 5000; std::size_t leg = 0; bool walking = false; uint32 call = 0;
    bool talking = false; uint32 rest = 0, tick = 0, away = 0, left = 0, talk = 30000; bool gone = false;

    Player* Master() const { TempSummon* t = me->ToTempSummon(); return t && t->GetSummonerGUID().IsPlayer() ? ObjectAccessor::GetPlayer(*me, t->GetSummonerGUID()) : nullptr; }
    void Vanish()
    {
        if (gone) return;
        gone = true;
        if (Player* p = Master()) { Company& c = Of(p); if (c.who == me->GetGUID()) c.who.Clear(); p->UpdateObjectVisibility(); }      // whoever stands at his old place is seen again
        me->DespawnOrUnsummon();
    }
    bool Once(Player* p, Said what) { Company& c = Of(p); if (c.said & what) return false; c.said |= what; return true; }
    void After(Milliseconds t, char const* text, uint32 emote, bool loud = false) { me->m_Events.AddEventAtOffset([this, text, emote, loud] { if (Player* p = Master()) Speak(me, Fill(text, p).c_str(), emote, loud); }, t); }

    // ---- fighting
    // The dragon must not die: her fire has to forge the seal. So he holds her, but he stops hitting
    static bool Weak(Unit const* u) { return u && u->GetEntry() == Emberstrife && u->HealthBelowPct(12); }
    void AttackStart(Unit* who) override { if (now == Following || now == Leading) { me->SetHomePosition(me->GetPosition()); ScriptedAI::AttackStart(who); } }
    void MoveInLineOfSight(Unit*) override { }
    void EnterEvadeMode(EvadeReason) override { Leave(); }
    void Leave() { me->CombatStop(true); me->GetThreatMgr().ClearAllThreat(); if (IsEngaged()) EngagementOver(); }
    void DamageTaken(Unit*, uint32& damage, DamageEffectType, SpellSchoolMask) override
    {
        uint32 const floor = std::max<uint32>(1, me->CountPctFromMaxHealth(30));
        damage = me->GetHealth() <= floor ? 0 : std::min(damage, me->GetHealth() - floor);
    }
    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType, SpellSchoolMask) override
    {
        Creature* c = victim ? victim->ToCreature() : nullptr; Player* p = Master();
        if (!c || !p || !damage || !p->IsInMap(c)) return;
        if (!c->hasLootRecipient()) c->SetLootRecipient(p);
        if (c->isTappedBy(p)) c->LowerPlayerDamageReq(std::min(damage, c->GetHealth()));
    }
    bool Keep()
    {
        Unit* v = me->GetVictim();
        if (!v) { if (me->IsInCombat() && me->GetThreatMgr().IsThreatListEmpty(true)) Leave(); return false; }
        Creature* c = v->ToCreature(); Player* p = Master();
        if (v->IsAlive() && v->IsInWorld() && me->IsInMap(v) && me->GetDistance(v) < 50.0f && p && p->GetDistance(me) < 38.0f && !(c && (c->IsInEvadeMode() || c->IsImmuneToNPC()))) return true;
        Leave();
        return false;
    }
    bool Foe(Unit* u, float range) const { Creature* c = u ? u->ToCreature() : nullptr; return c && c->IsAlive() && !c->IsInEvadeMode() && !c->IsImmuneToNPC() && me->GetDistance(c) < range && (me->IsHostileTo(c) || c->IsHostileTo(me) || c->GetVictim()); }
    // The player's own enemy first, then whoever goes for him or for me. Nobody else, so that no group is ever pulled by a comrade.
    Unit* Next(Player* p) const
    {
        if (Unit* v = p->GetVictim()) if (v->IsInCombat() && Foe(v, 45.0f)) return v;
        for (Unit* u : p->getAttackers()) if (Foe(u, 40.0f)) return u;
        for (Unit* u : me->getAttackers()) if (Foe(u, 40.0f)) return u;
        for (Unit* pet : p->m_Controlled) for (Unit* u : pet->getAttackers()) if (Foe(u, 40.0f)) return u;
        return nullptr;
    }
    void Strike(uint32 diff)
    {
        Unit* v = me->GetVictim();
        if (!v || me->HasUnitState(UNIT_STATE_CASTING | UNIT_STATE_LOST_CONTROL)) return;
        if (v->GetEntry() == Emberstrife && (taunt += diff) > 2500) { taunt = 0; v->GetThreatMgr().AddThreat(me, 6000.0f); }
        if (!me->IsWithinMeleeRange(v))
        {
            if (me->isMoving()) { away = 0; return; }
            if ((away += diff) >= 1500) { away = 0; me->GetMotionMaster()->Clear(); me->GetMotionMaster()->MoveChase(v); }
            return;
        }
        away = 0;
        if (!me->isAttackReady() || Weak(v)) return;
        if (!me->HasInArc(2.4f, v)) me->SetInFront(v);
        me->AttackerStateUpdate(v); me->resetAttackTimer();
    }
    // ---- coming along
    void Follow(Player* p)
    {
        float const speed = std::max(1.15f, p->GetSpeed(MOVE_RUN) / 7.0f * 1.05f) * (p->GetDistance(me) > 12.0f ? 1.35f : 1.0f); if (std::abs(me->GetSpeedRate(MOVE_RUN) - speed) > 0.05f) me->SetSpeed(MOVE_RUN, speed);
        if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE) { me->SetWalk(false); me->GetMotionMaster()->Clear(); me->GetMotionMaster()->MoveFollow(p, 2.5f, float(M_PI) * 0.6f); }
    }
    void Find(Player* p) { me->NearTeleportTo(p->GetPositionX(), p->GetPositionY(), p->GetPositionZ(), p->GetOrientation()); me->GetMotionMaster()->Clear(); }      // he has lost his way
    void Resume() { if (now == Busy) now = Following; me->SetStandState(UNIT_STAND_STATE_STAND); me->SetUInt32Value(UNIT_NPC_EMOTESTATE, 0); me->GetMotionMaster()->Clear(); }
    // He goes to something that lies there, kneels down before it, and gets up again.
    void Kneel(Position const& at, Milliseconds how, char const* text)
    {
        now = Busy; float const a = at.GetAbsoluteAngle(me); Position b{ at.GetPositionX() + std::cos(a) * 1.8f, at.GetPositionY() + std::sin(a) * 1.8f, at.GetPositionZ(), Position::NormalizeOrientation(a + float(M_PI)) };
        Walk(me, { b }, [this, how, text](Creature* c)
        {
            if (now != Busy) return;
            c->SetStandState(UNIT_STAND_STATE_KNEEL);
            if (text) c->m_Events.AddEventAtOffset([this, text] { if (now == Busy) if (Player* p = Master()) me->Say(Fill(text, p), LANG_UNIVERSAL); }, 2500ms);
            c->m_Events.AddEventAtOffset([this] { if (now == Busy) Resume(); }, how);
        });
    }
    void GoHome(Player* p, Milliseconds after)      // his work is done: he walks off and is gone
    {
        now = Leaving; Leave(); me->SetReactState(REACT_PASSIVE); me->GetMotionMaster()->Clear(); me->GetMotionMaster()->MoveIdle(); me->StopMoving();
        ObjectGuid const who = p->GetGUID();
        me->m_Events.AddEventAtOffset([this, who]
        {
            Position at; Player* p = ObjectAccessor::GetPlayer(*me, who);
            me->SetWalk(true); if (p && Spot(p, 26.0f, p->GetAbsoluteAngle(me), at)) me->GetMotionMaster()->MovePoint(1, at, FORCED_MOVEMENT_WALK);
        }, after);
        me->m_Events.AddEventAtOffset([this] { Vanish(); }, after + 9s);
    }
    // ---- what each of them has to say and do
    void OnTheWay(Player* p, uint32 entry)
    {
        if (entry == Tonga)
        {
            QuestStatus const s = p->GetQuestStatus(Seeds); bool const near = me->GetExactDist2d(&Fissure) < 48.0f;
            if (Done(p, Seeds)) { left += 1000; if (left > 60000 || p->GetQuestStatus(Altered) != QUEST_STATUS_NONE) GoHome(p, 2s); return; }
            if (s == QUEST_STATUS_INCOMPLETE && near && !me->IsInCombat() && Once(p, Water)) Speak(me, Fill("Do you feel it, $n? The land is awake here. All around us, it still sleeps.", p).c_str(), EMOTE_ONESHOT_TALK);
            if (s == QUEST_STATUS_COMPLETE && near && !me->IsInCombat() && Once(p, SeedsGrow)) Kneel(Fissure, 8s, "They were dead, and now they live. Earthmother, what are you telling us?");
            if (s == QUEST_STATUS_NONE || s == QUEST_STATUS_FAILED) Vanish();
        }
        else if (entry == MankrikRoad)
        {
            if (Done(p, Consumed)) { GoHome(p, 3s); return; }
            if (!Held(p, Consumed)) { Vanish(); return; }
            if (p->GetQuestStatus(Consumed) == QUEST_STATUS_COMPLETE && !me->IsInCombat() && Once(p, EnoughOfIt)) After(700ms, "Enough.", EMOTE_ONESHOT_TALK);
            if (me->GetExactDist2d(&Wife) < 24.0f && !me->IsInCombat() && !p->IsInCombat() && !Remembers(p, WifeSeen)) { Remember(p, WifeSeen); Kneel(Wife, 7s, nullptr); }
        }
        else if (entry == DorgunFights)
        {
            if (Done(p, Soldier)) { left += 1000; if (left > 60000 || p->GetQuestStatus(Splinterspear) != QUEST_STATUS_NONE) GoHome(p, 2s); return; }
            if (!Held(p, Soldier)) { Vanish(); return; }
            Unit* foe = p->GetVictim() ? p->GetVictim() : me->GetVictim(); uint32 const n = Count(p, Soldier, SiltCrawler);
            if (foe && foe->GetEntry() == SiltCrawler && Once(p, FirstCrab)) After(700ms, "That's it? That's the enemy?", 0, true);
            if (n >= 4 && n < 8 && Once(p, HalfOfThem)) After(900ms, "At least they have claws.", EMOTE_ONESHOT_TALK);
            if (n >= 8 && Once(p, AllOfThem)) After(1200ms, "I left the saw behind for crabs! Stop laughing, $n!", EMOTE_ONESHOT_EXCLAMATION);
        }
        else if (entry == DorgunRuins)
        {
            if (Done(p, WorthServing) && Close(me, FireAt, 45.0f)) { Vanish(); return; }      // he is there already
            if (Done(p, WorthServing)) { if (Once(p, GoingBack)) Speak(me, "I'm going back to the fire, before they've eaten it all. Come and see me there!", EMOTE_ONESHOT_POINT); GoHome(p, 5s); return; }
            if (!Held(p, WorthServing)) { Vanish(); return; }
            Unit* foe = p->GetVictim() ? p->GetVictim() : me->GetVictim(); uint32 const n = Count(p, WorthServing, 7039);
            if (foe && foe->GetEntry() == 7039 && Once(p, FirstReaver)) After(700ms, "Watch its arm! The other one!", 0, true);
            if (n >= 5 && n < 10 && Once(p, HalfOfThose)) After(900ms, "Now this is a fight!", EMOTE_ONESHOT_ROAR, true);
            if (n >= 10 && Once(p, LastReaver)) After(1200ms, "Tell them about this in Stonard!", EMOTE_ONESHOT_LAUGH, true);
        }
        else if (entry == DorgunDepths)
        {
            bool const over = Of(p).said & GeneralDies;
            if (over || p->GetQuestStatus(Angerforge) != QUEST_STATUS_INCOMPLETE)
            {
                if (!over && !Done(p, Angerforge) && p->GetQuestStatus(Angerforge) != QUEST_STATUS_COMPLETE) { Vanish(); return; }
                left += 1000; if (left < 8000 || me->IsInCombat() || p->IsInCombat()) return;
                Speak(me, Fill("I've got to go, before Burzul misses me. I meant what I said, $n. Don't come up the mountain!", p).c_str(), EMOTE_ONESHOT_POINT); GoHome(p, 6s); return;
            }
            Unit* foe = me->GetVictim() ? me->GetVictim() : p->GetVictim(); bool const him = foe && foe->GetEntry() == 9033;
            if (him && Once(p, General)) After(1200ms, "That's him? I've seen bigger crabs!", 0, true);
            else if (foe && !him && Once(p, TooLoud)) After(900ms, "Not so loud! Do you want the whole mountain down here?", 0, true);
            if (!me->IsInCombat() && !p->IsInCombat() && Close(me, Guzzler, 45.0f, 14.0f) && Once(p, Tavern)) Speak(me, "They've got a tavern down here? And we've been drinking out of a puddle!", EMOTE_ONESHOT_EXCLAMATION);
        }
        else if (entry == KanatiFights)
        {
            if (Done(p, SplithoofCrag)) { GoHome(p, 2s); return; }
            if (!Held(p, SplithoofCrag)) { Vanish(); return; }
            if (Once(p, Debt)) Speak(me, Fill("I have a debt to pay, $n. Lead the way!", p).c_str(), EMOTE_ONESHOT_ROAR);
            Unit* foe = me->GetVictim() ? me->GetVictim() : p->GetVictim();
            if (foe && foe->GetEntry() == Zhurak && Once(p, Dust)) After(3500ms, "Then come and trample me!", 0, true);
            if (p->GetQuestStatus(SplithoofCrag) != QUEST_STATUS_COMPLETE) return;
            left += 1000; if (left < 14000 || me->IsInCombat() || p->IsInCombat()) return;
            GoHome(p, 1s);
        }
        else if (entry == DarsokFights)
        {
            if (Done(p, LastNest)) { GoHome(p, 1s); return; }
            if (!Held(p, LastNest)) { Vanish(); return; }
            if (me->GetExactDist2d(&NestAt) < 230.0f && !me->IsInCombat() && !p->IsInCombat() && Once(p, Stench)) Speak(me, "What a stinking hole!", EMOTE_ONESHOT_NO);
            if (p->GetQuestStatus(LastNest) != QUEST_STATUS_COMPLETE) return;
            left += 1000; if (left < 9000 || me->IsInCombat() || p->IsInCombat()) return;
            Speak(me, "Ha! Tell the tauren that he can have his valley back!", EMOTE_ONESHOT_LAUGH); GoHome(p, 4s);
        }
        else if (entry == MankrikDragon)
        {
            if (Once(p, Debt)) Speak(me, "A dragon, right at my doorstep, and nobody tells me?", EMOTE_ONESHOT_EXCLAMATION);
            if (Weak(me->GetVictim()) && Once(p, Wobbling)) After(100ms, "That's enough, he's wobbling! Do whatever you came to do, and do it fast!", 0, true);
            if (p->GetQuestStatus(SealAscension) == QUEST_STATUS_INCOMPLETE) { left = 0; return; }
            left += 1000; if (left < 5000) return;
            Leave(); GoHome(p, 1s);
        }
        else if (entry == GrethFights)
        {
            if (Done(p, OnTheHill)) { GoHome(p, 7s); return; }
            if (!Held(p, OnTheHill)) { Vanish(); return; }
        }
        else
        {
            uint32 const quest = entry == MankrikDowns ? uint32(NewAllies) : uint32(Kraul);
            if (Done(p, quest)) { GoHome(p, 4s); return; }
            if (!Held(p, quest)) { Vanish(); return; }
            std::vector<Unit*> foes{ me->GetVictim(), p->GetVictim() }; foes.insert(foes.end(), p->getAttackers().begin(), p->getAttackers().end());
            for (Unit* u : foes) if (Creature* c = u ? u->ToCreature() : nullptr) if (c->IsInCombat()) switch (c->GetEntry())
            {
                case 4420: if (Once(p, Ramtusk)) After(300ms, "So you're the one who drills them!", 0, true); break;
                case 4422: if (Once(p, Agathelos)) After(300ms, "Now that's a boar!", 0, true); break;
                case 4512: if (Once(p, Rotting)) After(600ms, "That thing's dead already. Why is it walking?", 0); break;
                case Charlga: if (Once(p, Crone)) After(1500ms, "You're mine, crone!", 0, true); if (c->HealthBelowPct(26) && Once(p, CroneDies)) c->AI()->Talk(4); break;      // her words about the new allies: Blizzard wrote and recorded them, and the core never plays them
                case 7327: case 7328: case 7329: case 7332: if (Once(p, Withered)) After(500ms, "Didn't I kill you already?", 0, true); break;
                case Glutton: if (Once(p, Eater)) After(1500ms, "That one's been eating well!", 0, true); break;
                case Mordresh: if (Once(p, Fire)) After(3500ms, "Shut your jaw, bones!", 0, true); break;
                case Amnennar: if (Once(p, Lich)) After(3s, "You! You dug them up!", 0, true); break;
                default: break;
            }
        }
    }
    // ---- Greth goes ahead, and waits when the player falls behind
    void Lead(Player* p, uint32 diff)
    {
        while (leg < HillWay.size() && me->GetExactDist2d(&HillWay[leg]) < 2.5f) ++leg;
        if (leg >= HillWay.size() && me->movespline->Finalized())
        {
            if (p->GetDistance(me) > 22.0f) return;
            if (Creature* u = me->FindNearestCreature(Urgok, 25.0f)) OnTheHilltop(p, u); else if ((call += diff) > 20000) { call = 0; Speak(me, "Wait. He's not here yet.", EMOTE_ONESHOT_TALK); }
            return;
        }
        float const far = p->GetDistance(me);
        if (walking && far > 24.0f) { walking = false; me->GetMotionMaster()->Clear(); me->GetMotionMaster()->MoveIdle(); me->StopMoving(); me->SetFacingToObject(p); call = 12000; return; }
        if (!walking && far < 14.0f) { walking = true; Walk(me, { HillWay.begin() + leg, HillWay.end() }, [](Creature*) { }); return; }
        if (!walking && (call += diff) > 20000) { call = 0; Speak(me, Fill("Are you coming, $n?", p).c_str(), EMOTE_ONESHOT_QUESTION); }
    }
    void OnTheHilltop(Player* p, Creature* u)
    {
        now = Busy; talking = true; ObjectGuid const who = p->GetGUID(), him = u->GetGUID(); me->SetFacingToObject(u); u->SetFacingToObject(me);
        auto he = [this, him](Milliseconds t, char const* text, uint32 emote) { me->m_Events.AddEventAtOffset([this, him, text, emote] { if (Creature* u = me->GetMap()->GetCreature(him)) if (u->IsAlive() && !u->IsInCombat()) Speak(u, text, emote); }, t); };
        he(600ms, "Greth! Did you bring her?", EMOTE_ONESHOT_QUESTION);
        After(4200ms, "She won't eat. Come home, you idiot. I'll talk to Goretooth.", EMOTE_ONESHOT_TALK);
        he(9500ms, "Home? To chew on coyote? When did you last have a whole shirt on your back?", EMOTE_ONESHOT_LAUGH);
        After(15500ms, "She doesn't care about your shirt.", EMOTE_ONESHOT_NO);
        me->m_Events.AddEventAtOffset([this, him, who] { Creature* u = me->GetMap()->GetCreature(him); Player* p = ObjectAccessor::GetPlayer(*me, who); if (u && p && u->IsAlive()) u->SetFacingToObject(p); }, 19s);
        he(19200ms, "And who's that behind you? You brought one of Goretooth's dogs up here!", EMOTE_ONESHOT_POINT);
        me->m_Events.AddEventAtOffset([this, him, who]
        {
            talking = false; Resume(); Creature* u = me->GetMap()->GetCreature(him); Player* p = ObjectAccessor::GetPlayer(*me, who);
            if (u && p && p->IsAlive() && u->IsAlive()) Turn(u, p);
        }, 23s);
    }
    void Killed(Player* p, Creature* c)
    {
        if (me->GetEntry() == GrethFights && c->GetEntry() == Urgok && Once(p, Over))
        {
            After(2500ms, "Idiot. You damn idiot.", EMOTE_ONESHOT_NO); Position const at = c->GetPosition();
            me->m_Events.AddEventAtOffset([this, at] { if (now == Following && !me->IsInCombat()) Kneel(at, 12s, nullptr); }, 5s);
        }
        if (me->GetEntry() == MankrikRoad && Bristleback(c->GetEntry()) && Held(p, Consumed) && me->GetDistance(c) < 70.0f)
        {
            p->KilledMonsterCredit(BristlebackCredit);
            if (p->GetQuestStatus(Consumed) == QUEST_STATUS_INCOMPLETE && talk == 0 && !urand(0, 2)) { static char const* const lines[] = { "That one's mine!", "Where are the rest of you?!", "Don't stop now, $n!" }; Speak(me, Fill(lines[urand(0, 2)], p).c_str(), 0, true); talk = 45000; }
        }
        if (me->GetEntry() == KanatiFights && c->GetEntry() == Zhurak && Once(p, KhanDies)) After(4s, "Hratha. Remember that name, $n. Cliffwatcher must hear it.", EMOTE_ONESHOT_TALK);
        if (me->GetEntry() == DorgunDepths && c->GetEntry() == 9033 && Once(p, GeneralDies)) { left = 0; After(1500ms, "Ha! That's for every night I've had to look for dwarves under my bunk!", EMOTE_ONESHOT_ROAR, true); }
        if (me->GetEntry() == MankrikKraul && c->GetEntry() == Charlga && Held(p, Kraul))
        {
            if (Once(p, CroneDies)) c->AI()->Talk(4);
            if (Once(p, Over)) After(3500ms, "It's done.", EMOTE_ONESHOT_TALK);
        }
        if (me->GetEntry() == MankrikDowns && c->GetEntry() == Amnennar && Held(p, NewAllies) && Once(p, Over)) After(3500ms, "Stay dead.", EMOTE_ONESHOT_TALK);
    }
    void UpdateAI(uint32 diff) override
    {
        if (gone) return;
        Player* p = Master();
        if (!p || !p->IsInWorld() || !p->IsInMap(me) || !p->IsAlive() || p->IsInFlight() || p->GetDistance(me) > (now == Leaving ? 60.0f : me->GetMap()->IsDungeon() ? 5000.0f : 160.0f)) { Vanish(); return; }
        talk = talk > diff ? talk - diff : 0;
        if (now == Leaving) return;
        if (now == Waiting)
        {
            bool const secret = me->GetEntry() == DorgunDepths;
            if (secret && p->GetDistance(me) < 34.0f && !p->IsInCombat() && Once(p, Psst)) Speak(me, "Psst! Over here, behind the crates!", EMOTE_ONESHOT_WAVE);
            if (p->GetDistance(me) > 9.0f) return;
            now = Following;
            if (secret)
            {
                me->SetFacingToObject(p); if (!Once(p, Hiding)) return;
                After(900ms, "I know what I told you about the mountain. This isn't up. This is down!", EMOTE_ONESHOT_NO);
                After(6500ms, "That general's dwarves come crawling into our camp every night, and I'm sick of it. If anybody asks, you never saw me here!", EMOTE_ONESHOT_TALK); return;
            }
            me->SetFacingToObject(p); if (Once(p, Meet)) After(900ms, me->GetEntry() == MankrikDowns ? "Hold your nose. It's worse than the Kraul." : "There you are. Come on, before they smell us.", EMOTE_ONESHOT_TALK);
        }
        if ((tick += diff) >= 1000) { tick = 0; if (now == Following) OnTheWay(p, me->GetEntry()); if (gone || now == Leaving) return; }
        if (talking) return;
        if (now == Busy) { if (!p->IsInCombat() && !me->IsInCombat()) return; Resume(); }      // no time for that now
        if (Keep()) { walking = false; Strike(diff); return; }
        if (Unit* u = p->GetDistance(me) < 32.0f ? Next(p) : nullptr) {      // he stays with the player, whoever runs after them
            AttackStart(u); if (me->GetVictim()) return; }
        if (now == Leading) { if (!Held(p, OnTheHill)) Vanish(); else if (!p->IsInCombat() && !me->IsInCombat()) Lead(p, diff); return; }
        if ((rest += diff) >= 2000) { rest = 0; if (!me->IsInCombat() && me->GetHealth() < me->GetMaxHealth()) me->ModifyHealth(int32(me->CountPctFromMaxHealth(8))); }
        if (p->GetDistance(me) > 45.0f) { Find(p); return; }
        Follow(p);
    }
};
class drums_comrade_script : public CreatureScript { public: drums_comrade_script() : CreatureScript("drums_comrade") { } CreatureAI* GetAI(Creature* c) const override { return new drums_comrade(c); } };

drums_comrade* Beside(Player* p) { Company& c = Of(p); Creature* m = c.who ? ObjectAccessor::GetCreature(*p, c.who) : nullptr; if (!m && c.who) { c.who.Clear(); p->UpdateObjectVisibility(); } return m ? dynamic_cast<drums_comrade*>(m->AI()) : nullptr; }
bool Fetch(Player* p, uint32 entry, Position const& at, bool waiting)
{
    Creature* c = p->SummonCreature(entry, at, TEMPSUMMON_MANUAL_DESPAWN); drums_comrade* ai = c ? dynamic_cast<drums_comrade*>(c->AI()) : nullptr;
    if (!ai) { if (c) c->DespawnOrUnsummon(); return false; }
    CreatureTemplate const* t = c->GetCreatureTemplate(); Raise(c, std::clamp<uint8>(p->GetLevel(), t->minlevel, t->minlevel + 5));
    Company& k = Of(p); if (k.entry != entry) k.said = 0; k.who = c->GetGUID(); k.entry = entry;
    if (waiting) ai->now = drums_comrade::Waiting;
    p->UpdateObjectVisibility();      // his old place is empty now
    return true;
}
class drums_comrades_player : public PlayerScript
{
public:
    drums_comrades_player() : PlayerScript("drums_comrades_player", { PLAYERHOOK_ON_UPDATE, PLAYERHOOK_ON_CREATURE_KILL_CREDIT }) { }
    void OnPlayerCreatureKillCredit(Player* p, Creature* c) override { if (Of(p).who) if (drums_comrade* ai = Beside(p)) ai->Killed(p, c); }
    struct Clock : DataMap::Base { uint32 timer = 0; };
    void OnPlayerUpdate(Player* p, uint32 diff) override
    {
        uint32 const map = p->GetMapId(); if ((map != Kalimdor && map != EasternKingdoms && map != KraulMap && map != DownsMap && map != DepthsMap) || !p->IsInWorld() || p->IsBeingTeleported()) return;
        Clock& t = *p->CustomData.GetDefault<Clock>("drums_comrades"); if ((t.timer += diff) < 1000) return;
        t.timer = 0;
        if (!p->IsAlive() || p->IsInFlight()) return;
        if (drums_comrade* ai = Beside(p)) { if (p->GetMap()->IsDungeon() && ai->now == drums_comrade::Following && p->GetDistance(ai->me) > 60.0f && !p->IsFalling()) ai->Find(p); return; }      // where nobody is near, the core lets him stand still
        if (map == KraulMap) { if (Held(p, Kraul)) Fetch(p, MankrikKraul, Gate, true); return; }
        if (map == DepthsMap) { if (p->GetQuestStatus(Angerforge) == QUEST_STATUS_INCOMPLETE && Done(p, WorthServing) && !Done(p, OppositeSides)) Fetch(p, DorgunDepths, Crates, true); return; }
        if (map == DownsMap) { if (Held(p, NewAllies)) Fetch(p, MankrikDowns, DownsGate, true); return; }
        // Dorgun knows where they were going: whoever has lost him on the long way finds him again on the beach
        if (map == EasternKingdoms && p->GetQuestStatus(Soldier) == QUEST_STATUS_INCOMPLETE && Close(p, Beach, 130.0f, 60.0f) && !p->IsInCombat())
        {
            Position at; if (Spot(p, 24.0f, p->GetOrientation() + float(M_PI), at)) Fetch(p, DorgunFights, at, false);
            return;
        }
        if (map == EasternKingdoms && p->GetQuestStatus(WorthServing) == QUEST_STATUS_INCOMPLETE && Close(p, Ruins, 290.0f, 60.0f) && !p->IsInCombat())
        {
            Position at; if (Spot(p, 24.0f, p->GetOrientation() + float(M_PI), at)) Fetch(p, DorgunRuins, at, false);
            return;
        }
        // Darsok, too, finds whoever he has lost on the way down into the vale
        if (map == Kalimdor && p->GetQuestStatus(LastNest) == QUEST_STATUS_INCOMPLETE && Close(p, NestAt, 260.0f, 90.0f) && !p->IsInCombat())
        {
            Position at; if (Spot(p, 24.0f, p->GetOrientation() + float(M_PI), at)) Fetch(p, DarsokFights, at, false);
            return;
        }
        // whoever has his quest and comes to his place takes him along, the first time and every time after
        for (auto const& [quest, waits, comes] : { std::tuple{ Seeds, TongaWaits, Tonga }, std::tuple{ Consumed, MankrikWaits, MankrikRoad }, std::tuple{ Soldier, DorgunStonard, DorgunFights }, std::tuple{ OnTheHill, Greth, GrethFights }, std::tuple{ WorthServing, DorgunFire, DorgunRuins }, std::tuple{ LastNest, DarsokHere, DarsokFights } })
            if (Held(p, quest)) if (Creature* c = p->FindNearestCreature(waits, 12.0f)) if (!c->IsInCombat())
            {
                bool const over = p->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE; if (over && (quest == Soldier || quest == OnTheHill || quest == WorthServing || quest == LastNest)) return;      // he only has to tell him
                if (Fetch(p, comes, c->GetPosition(), false) && comes == GrethFights) if (drums_comrade* ai = Beside(p)) ai->now = drums_comrade::Leading;
                return;
            }
    }
};
}
namespace Drums { bool Bring(Player* p, uint32 entry, Position const& from) { if (drums_comrade* ai = Beside(p)) ai->Vanish(); return Fetch(p, entry, from, false); } }
void AddSC_drums_comrades() { new drums_comrade_script(); new drums_comrades_player(); }
