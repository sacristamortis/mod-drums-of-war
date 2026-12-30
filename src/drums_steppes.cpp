// Drums of War: Blackrock Stronghold. The player walks about in it as a recruit, until one man in the hall knows his face.
// The orcs of Blackrock are Blizzard's own, with Blizzard's own scripts. They only get something to do, and something to say.
// All of it happens on one map and in one thread, so what belongs to nobody in particular needs no lock.
#include "drums_common.h"
#include "AllCreatureScript.h"
#include "PassiveAI.h"
#include "ReputationMgr.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "SmartAI.h"

namespace
{
using namespace Drums;
constexpr uint32 Blackrock = 34;      // the faction, in the client's Faction.dbc. It has no reputation, so nothing is kept
constexpr uint32 GrarkAt = 10;
Position const Hall{ -7694.0f, -1444.0f, 140.9f, 0.0f }, BurzulsFire{ -7759.0f, -1523.0f, 131.9f, 0.0f }, DorgunsFire{ -7697.0f, -1541.0f, 131.9f, 0.0f };
// Who has what to do, by the number of his place. stand: how he sits. often: from and to so many seconds between two gestures
struct Life { uint32 guid, text; uint8 stand; uint32 state; std::vector<uint32> emotes; uint32 from, to; };
std::vector<Life> const Lives = {
    // Burzul's fire
    { 9800701, 9800101, 0, 0, { 1, 5, 25 }, 14, 26 }, { 9800702, 9800061, 1, 0, {}, 0, 0 }, { 9800703, 9800062, 0, 0, { 7 }, 4, 7 }, { 9800704, 9800064, 0, 0, { 92 }, 5, 9 }, { 9800705, 9800063, 1, 0, {}, 0, 0 },
    { 5513, 9800065, 1, 0, {}, 0, 0 }, { 5515, 9800066, 1, 0, {}, 0, 0 },
    // Dorgun's fire
    { 9800706, 9800096, 0, 0, {}, 0, 0 }, { 9800707, 9800068, 1, 0, {}, 0, 0 }, { 9800708, 9800069, 1, 0, {}, 0, 0 }, { 9800709, 9800070, 0, 0, { 92 }, 5, 9 }, { 9800710, 9800071, 0, 0, { 66 }, 9, 16 },
    { 5506, 9800072, 1, 0, {}, 0, 0 }, { 5507, 9800073, 1, 0, {}, 0, 0 },
    // the hall
    { 5529, 9800074, 0, 0, { 1, 5, 1, 25 }, 4, 8 }, { 5532, 9800075, 0, 0, { 273, 1, 6 }, 5, 9 }, { 5531, 9800076, 0, 0, { 11 }, 7, 12 }, { 5530, 9800077, 0, EMOTE_STATE_READY1H, { 36 }, 2, 4 }, { 5524, 9800078, 0, 0, { 4, 5, 4 }, 5, 9 },
    { 5522, 9800079, 0, 0, { 5, 25, 14 }, 6, 10 }, { 5527, 9800080, 0, 0, { 6, 274, 1 }, 6, 10 }, { 5523, 9800081, 0, 0, { 11 }, 25, 45 }, { 5528, 9800082, 0, 0, {}, 0, 0 },
    { 5520, 9800083, 0, 0, {}, 0, 0 }, { 5521, 9800083, 0, 0, {}, 0, 0 }, { 5533, 9800084, 0, 0, { 274, 1 }, 18, 35 }, { 5536, 9800085, 0, 0, { 1 }, 20, 40 },
    { 5518, 9800086, 0, EMOTE_STATE_SPELL_CHANNEL_OMNI, {}, 0, 0 }, { 5519, 9800087, 0, EMOTE_STATE_SPELL_CHANNEL_OMNI, {}, 0, 0 }, { 5526, 9800088, 0, 0, {}, 0, 0 }, { 5511, 9800089, 0, 0, {}, 0, 0 }, { 5525, 9800090, 0, 0, {}, 0, 0 }, { 5517, 9800091, 0, 0, {}, 0, 0 },
    // the yard
    { 5508, 9800092, 0, 0, {}, 0, 0 }, { 5509, 9800093, 0, 0, {}, 0, 0 }, { 5516, 9800094, 0, 0, {}, 0, 0 }, { 5514, 9800095, 0, 0, {}, 0, 0 },
    { GrarkAt, 0, 0, EMOTE_STATE_READY1H, { 36 }, 2, 4 }
};
Life const* LifeOf(Creature const* c) { for (Life const& l : Lives) if (l.guid == c->GetSpawnId()) return &l; return nullptr; }
bool Squad(uint32 guid) { return guid == 5506 || guid == 5507 || (guid >= 9800706 && guid <= 9800710); }
Creature* Placed(WorldObject* near, uint32 guid)
{
    auto const& all = near->GetMap()->GetCreatureBySpawnIdStore(); auto const i = all.find(guid);
    return i != all.end() && i->second->IsInWorld() && i->second->IsAlive() ? i->second : nullptr;
}
bool Wanted(Player const* p) { return p->GetQuestStatus(WrongFace) == QUEST_STATUS_INCOMPLETE && !p->HasItemCount(RollItem, 1); }
// He is one of theirs, from the day he gets the order until he has the muster roll.
bool Recruit(Player const* p)
{
    if (!(Held(p, ForBlackrock) || Done(p, ForBlackrock)) || Done(p, WrongFace)) return false;
    Company const* c = p->CustomData.Get<Company>("drums_company"); if (c && c->known) return false;
    if (c && c->alarm) return true;      // they are still thinking about it
    return !Held(p, WrongFace) || !p->HasItemCount(RollItem, 1);
}
bool There(Creature const* c, Player const* p)
{
    if (p->IsGameMaster()) return true;
    if (c->GetEntry() == DorgunFire && With(p, DorgunRuins)) return false;
    if (Recruit(p)) return true;
    Company const* k = p->CustomData.Get<Company>("drums_company");
    return Squad(c->GetSpawnId()) && k && k->known && !Done(p, WrongFace);      // Dorgun and his people are still there, and look the other way
}
ObjectGuid Fighting;      // Morgash, while the hall stands around him

// ================================================================ something to do
template <class Base> struct Alive : public Base
{
    explicit Alive(Creature* c) : Base(c), life(LifeOf(c)) { }
    Life const* life; uint32 next = 2000, check = 0; bool settled = false, watching = false;
    virtual bool Busy() const { return this->me->IsInCombat() || this->me->IsInEvadeMode(); }
    void Stir() { if (!settled) return; settled = false; this->me->SetStandState(UNIT_STAND_STATE_STAND); this->me->SetUInt32Value(UNIT_NPC_EMOTESTATE, 0); }
    void Live(uint32 diff)
    {
        Creature* me = this->me; if (!life || !me->IsAlive()) return;
        if (Busy()) { Stir(); return; }
        if ((check += diff) >= 1000)
        {
            check = 0; if (life->text && !me->HasNpcFlag(UNIT_NPC_FLAG_GOSSIP)) me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
            // a fight in the hall: whoever stands there turns to it
            Creature* m = Fighting && me->GetSpawnId() < 9800000 && !me->isMoving() && me->GetPositionZ() > 137.0f ? me->GetMap()->GetCreature(Fighting) : nullptr; if (m && me->GetDistance(m) > 45.0f) m = nullptr;
            if (m) { if (!watching) { watching = true; Stir(); next = urand(300, 2500); } if (!me->HasInArc(0.8f, m)) me->SetFacingToObject(m); }
            else if (watching) { watching = false; me->SetFacingTo(me->GetHomePosition().GetOrientation()); }
        }
        if (!settled && !watching && !me->isMoving()) { settled = true; if (life->stand) me->SetStandState(life->stand); if (life->state) me->SetUInt32Value(UNIT_NPC_EMOTESTATE, life->state); }
        if (watching)
        {
            if (next > diff) { next -= diff; return; }
            static constexpr uint32 cheers[] = { EMOTE_ONESHOT_CHEER, EMOTE_ONESHOT_LAUGH, EMOTE_ONESHOT_ROAR, EMOTE_ONESHOT_CHEER, EMOTE_ONESHOT_APPLAUD }; me->HandleEmoteCommand(cheers[urand(0, 4)]); next = urand(3000, 7000); return;
        }
        if (life->emotes.empty() || !settled) return;
        if (next > diff) { next -= diff; return; }
        next = urand(life->from * 1000, life->to * 1000); if (me->getStandState() == UNIT_STAND_STATE_STAND) me->HandleEmoteCommand(life->emotes[urand(0, uint32(life->emotes.size()) - 1)]);
    }
};
struct BlackrockOrc : public Alive<SmartAI>
{
    explicit BlackrockOrc(Creature* c) : Alive<SmartAI>(c) { }
    bool CanAIAttack(Unit const* who) const override
    {
        if (who->GetEntry() == DorgunRuins && who->IsCreature()) return false;      // he is one of them
        Player const* p = who->GetCharmerOrOwnerPlayerOrPlayerItself(); if (!p) return true;
        if (Recruit(p)) return false;
        Company const* k = p->CustomData.Get<Company>("drums_company"); if (!k || !k->known) return true;
        if (Squad(me->GetSpawnId())) return false;
        uint32 const g = me->GetSpawnId(); return Now() > k->since + 12 * Second || !(g == 5508 || g == 5509 || g == 5511 || g == 5514 || g == 5516);      // in the yard they hear of it a little later
    }
    void JustEngagedWith(Unit* who) override { Stir(); SmartAI::JustEngagedWith(who); }
    void UpdateAI(uint32 diff) override { SmartAI::UpdateAI(diff); Live(diff); }
};
// Grark Lorkrub practises with one of the battlemasters, until somebody comes for him.
struct Practising : public Alive<SmartAI>
{
    explicit Practising(Creature* c) : Alive<SmartAI>(c) { }
    uint32 look = 0; bool called = false;
    bool Busy() const override { return called || Fighting || me->IsInCombat() || me->IsInEvadeMode() || me->HasUnitState(UNIT_STATE_NOT_MOVE) || me->GetExactDist2d(&me->GetHomePosition()) > 2.0f; }
    void Arm(bool on) { me->SetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID, on ? 5286 : 0); me->SetSheath(on ? SHEATH_STATE_MELEE : SHEATH_STATE_UNARMED); }
    void JustEngagedWith(Unit* who) override { if (settled) Arm(false); Stir(); SmartAI::JustEngagedWith(who); }
    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        if ((look += diff) >= 1000) { look = 0; Player* p = me->SelectNearestPlayer(20.0f); called = IsEscorted() || (p && (p->GetQuestStatus(GrarkSought) == QUEST_STATUS_COMPLETE || p->GetQuestStatus(GrarkLed) != QUEST_STATUS_NONE || (Done(p, WrongFace) && p->GetDistance(me) < 12.0f))); }
        bool const was = settled; Live(diff); if (was != settled) Arm(settled);
    }
};
// ================================================================ our own people at the fires
struct drums_fireside : public Alive<NullCreatureAI>
{
    explicit drums_fireside(Creature* c) : Alive<NullCreatureAI>(c) { }
    bool CanBeSeen(Player const* p) override { return There(me, p); }
    void UpdateAI(uint32 diff) override { Live(diff); }
};
class drums_fireside_script : public CreatureScript { public: drums_fireside_script() : CreatureScript("drums_fireside") { } CreatureAI* GetAI(Creature* c) const override { return new drums_fireside(c); } };

// ================================================================ something to say
class drums_stronghold : public AllCreatureScript
{
public:
    drums_stronghold() : AllCreatureScript("drums_stronghold") { }
    CreatureAI* GetCreatureAI(Creature* c) const override
    {
        if (c->GetMapId() != EasternKingdoms || !c->GetSpawnId() || c->GetAIName() != "SmartAI") return nullptr;
        switch (c->GetEntry())
        {
            case 7025: case 7026: case 7027: case 7028: case 7029: case 8979: case 9176: return new BlackrockOrc(c);
            case Grark: return new Practising(c);
            default: return nullptr;
        }
    }
    static bool Text(Player* p, Creature* c, uint32 text) { SendGossipMenuFor(p, text, c->GetGUID()); return true; }
    bool CanCreatureGossipHello(Player* p, Creature* c) override
    {
        if (c->GetMapId() != EasternKingdoms) return false;
        Of(p).talked = Now();      // whoever is reading is left alone by what flies over the Burning Steppes
        Life const* l = c->GetSpawnId() ? LifeOf(c) : nullptr; if (!l || !l->text) return false;
        ClearGossipMenuFor(p); p->PlayerTalkClass->GetGossipMenu().SetMenuId(0);
        if (c->GetEntry() != Burzul && c->GetEntry() != DorgunFire) return Text(p, c, l->text);
        p->PrepareQuestMenu(c->GetGUID());
        if (c->GetEntry() == Burzul) return Text(p, c, l->text);
        if (!Done(p, EarnBread)) return Text(p, c, 9800067);
        if (p->GetQuestStatus(WrongFace) != QUEST_STATUS_INCOMPLETE) return Text(p, c, l->text);
        AddGossipItemFor(p, GOSSIP_ICON_CHAT, "Come back with me.", GOSSIP_SENDER_MAIN, 1);
        return Text(p, c, 9800097);
    }
    bool CanCreatureGossipSelect(Player* p, Creature* c, uint32, uint32 action) override
    {
        if (c->GetEntry() != DorgunFire || action < 1 || action > 3 || p->GetQuestStatus(WrongFace) != QUEST_STATUS_INCOMPLETE) return false;
        ClearGossipMenuFor(p);
        if (action == 1) AddGossipItemFor(p, GOSSIP_ICON_CHAT, "These people aren't your friends.", GOSSIP_SENDER_MAIN, 2);
        if (action == 2) AddGossipItemFor(p, GOSSIP_ICON_CHAT, "Next time we'll be on opposite sides.", GOSSIP_SENDER_MAIN, 3);
        return Text(p, c, 9800097 + action);
    }
};
// What they say to each other. A line of somebody who is dead or fighting is left out.
struct Line { uint32 guid, after; char const* text; uint32 emote; bool loud; };
void Talk(Player* p, std::vector<Line> const& lines)
{
    Map* map = p->GetMap(); uint32 t = 0;
    for (Line const& l : lines)
    {
        t += l.after; Creature* c = Placed(p, l.guid); if (!c) continue;
        c->m_Events.AddEventAtOffset([c, l] { if (c->IsAlive() && !c->IsInCombat()) Speak(c, l.text, l.emote, l.loud); }, Milliseconds(t));
    }
    (void)map;
}
uint64 NextAtBurzul = 0, NextAtDorgun = 0, NextInHall = 0, NextBoast = 0; uint32 TurnBurzul = 0, TurnHall = 0;
bool AtBurzul(Player* p)
{
    NextAtBurzul = In(3 * Minute, 6 * Minute);
    switch (TurnBurzul++ % 3)
    {
        case 0: Talk(p, { { 9800703, 600, "This boar too small.", EMOTE_ONESHOT_TALK, false }, { 9800705, 3500, "You be sittin' on the other half, mon.", 0, false } }); break;
        case 1: Talk(p, { { 9800702, 600, "Who ate my piece?", 0, false }, { 9800703, 3000, "Nobody.", EMOTE_ONESHOT_NO, false }, { 9800701, 3000, "One more word about that boar, and you'll all be eating dwarf!", EMOTE_ONESHOT_EXCLAMATION, true } }); break;
        default: Talk(p, { { 5513, 600, "Did you hear those wings last night?", 0, false }, { 5515, 3500, "No. And neither did you.", 0, false } }); break;
    }
    return true;
}
bool AtDorgun(Player* p)
{
    NextAtDorgun = In(6 * Minute, 10 * Minute); if (With(p, DorgunRuins)) return false;
    Talk(p, { { 9800707, 600, "Come on, Dorgun, tell us about the crabs!", 0, false }, { 9800706, 3500, "I'll feed you to the next reaver!", EMOTE_ONESHOT_EXCLAMATION, true }, { 9800708, 3500, "They must have been big ones.", 0, false } });
    return true;
}
bool InHall(Player* p)
{
    NextInHall = In(3 * Minute, 6 * Minute); if (Fighting) return false;
    if (TurnHall++ % 2) Talk(p, { { 5530, 600, "Harder, Lorkrub! Did they teach you nothing but talking over there?", 0, true } });
    else Talk(p, { { 5522, 600, "Kargath? My peons could take Kargath!", EMOTE_ONESHOT_EXCLAMATION, false }, { 5523, 4000, "Your peons couldn't even find it.", EMOTE_ONESHOT_LAUGH, false } });
    return true;
}

// ================================================================ Morgash
struct drums_morgash : public ScriptedAI
{
    explicit drums_morgash(Creature* c) : ScriptedAI(c) { }
    ObjectGuid prey; uint32 begin = 0, look = 0, first = 0, second = 0, bet = 0, chat = 4000; bool ready = false;
    void Calm() { if (Fighting == me->GetGUID()) Fighting.Clear(); }
    void Reset() override { Calm(); ready = false; begin = 0; prey.Clear(); me->SetFaction(FACTION_FRIENDLY); me->SetReactState(REACT_PASSIVE); me->SetImmuneToAll(true); }
    bool CanBeSeen(Player const* p) override { return p->IsGameMaster() || !me->IsAlive() || (Wanted(p) && Recruit(p)); }
    bool CanAIAttack(Unit const* who) const override { return who->GetGUID() == prey || who->GetCharmerOrOwnerGUID() == prey; }
    void MoveInLineOfSight(Unit*) override { }
    void Hall(uint32 guid, uint32 after, char const* text, uint32 emote, bool loud) { if (Creature* c = Placed(me, guid)) c->m_Events.AddEventAtOffset([c, text, emote, loud] { if (c->IsAlive() && !c->IsInCombat()) Speak(c, text, emote, loud); }, Milliseconds(after)); }
    void JustDied(Unit*) override
    {
        Calm(); Player* p = ObjectAccessor::GetPlayer(*me, prey); if (!p) return;
        Of(p).alarm = Now() + 10 * Second;
        Hall(5529, 1800, "Wait. So he was telling the truth?", EMOTE_ONESHOT_QUESTION, false); Hall(5532, 5500, "A spy! Close the gate!", EMOTE_ONESHOT_POINT, true);
    }
    void UpdateAI(uint32 diff) override
    {
        if (!ready)
        {
            if (!begin)
            {
                if (chat > diff) chat -= diff; else { chat = urand(3500, 7000); static constexpr uint32 e[] = { 1, 5, 25, 11 }; me->HandleEmoteCommand(e[urand(0, 3)]); }
                if ((look += diff) < 500) return;
                look = 0; Player* p = me->SelectNearestPlayer(11.0f); if (!p || !p->IsAlive() || p->IsGameMaster() || !Wanted(p) || !Recruit(p) || !me->IsWithinLOSInMap(p)) return;
                begin = 1; prey = p->GetGUID(); me->SetFacingToObject(p); Speak(me, "You! That's the one! That's the one who killed Neeru!", EMOTE_ONESHOT_POINT, true);
                Hall(5529, 4000, "That recruit? Ha! Then show us, Morgash! Everybody stay back!", EMOTE_ONESHOT_LAUGH, true);
                return;
            }
            uint32 const was = begin; begin += diff; Player* p = ObjectAccessor::GetPlayer(*me, prey); if (!p || !p->IsAlive() || p->GetDistance(me) > 50.0f) { Reset(); me->SetFacingTo(me->GetHomePosition().GetOrientation()); return; }
            if (was < 5500 && begin >= 5500) Fighting = me->GetGUID();
            if (begin < 8000) return;
            ready = true; first = 3000; second = 7000; bet = 9000; me->SetFaction(FACTION_MONSTER); me->SetImmuneToAll(false); me->SetReactState(REACT_AGGRESSIVE); AttackStart(p);
            return;
        }
        if (!UpdateVictim()) return;
        if (bet) { if (bet > diff) bet -= diff; else { bet = 0; Hall(5524, 1, "My boots are on the recruit!", EMOTE_ONESHOT_CHEER, true); } }
        if (me->HasUnitState(UNIT_STATE_CASTING)) return;
        first = first > diff ? first - diff : 0; second = second > diff ? second - diff : 0;
        if (me->IsWithinMeleeRange(me->GetVictim()))
        {
            if (!first) { DoCastVictim(15496); first = urand(6500, 9000); }
            else if (!second) { DoCastVictim(13446); second = urand(13000, 18000); }
        }
        DoMeleeAttackIfReady();
    }
};
class drums_morgash_script : public CreatureScript { public: drums_morgash_script() : CreatureScript("drums_morgash") { } CreatureAI* GetAI(Creature* c) const override { return new drums_morgash(c); } };
bool Boast(Player* p)
{
    Creature* m = p->FindNearestCreature(MorgashHall, 90.0f); drums_morgash* ai = m ? dynamic_cast<drums_morgash*>(m->AI()) : nullptr; if (!ai || ai->ready || ai->begin) return false;
    NextBoast = Now() + 45 * Second;
    auto he = [m](Milliseconds t, char const* text, uint32 emote) { m->m_Events.AddEventAtOffset([m, text, emote] { drums_morgash* ai = dynamic_cast<drums_morgash*>(m->AI()); if (m->IsAlive() && ai && !ai->ready && !ai->begin) Speak(m, text, emote, true); }, t); };
    he(500ms, "So I'm standing there, up to my knees in Neeru's blood, and this dog looks me right in the eye!", EMOTE_ONESHOT_TALK);
    if (Creature* c = Placed(p, 5532)) c->m_Events.AddEventAtOffset([c] { if (c->IsAlive() && !c->IsInCombat() && !Fighting) Speak(c, "This morning you told us that you were at the other end of the ravine!", EMOTE_ONESHOT_LAUGH, true); }, 6500ms);
    he(12s, "Laugh all you want! I'd know that face anywhere!", EMOTE_ONESHOT_POINT);
    return true;
}
// It is out: from now on they are his enemies, and whoever is near goes for him.
void FoundOut(Player* p)
{
    std::list<Creature*> near; for (uint32 e : { 7026, 7027, 7028, 7029 }) p->GetCreatureListWithEntryInGrid(near, e, 32.0f);
    for (Creature* c : near) if (c->IsAlive() && !c->IsInCombat() && c->GetSpawnId() && !Squad(c->GetSpawnId()) && std::abs(c->GetPositionZ() - p->GetPositionZ()) < 8.0f && c->IsWithinLOSInMap(p)) c->AI()->AttackStart(p);
}
class drums_steppes_player : public PlayerScript
{
public:
    drums_steppes_player() : PlayerScript("drums_steppes_player", { PLAYERHOOK_ON_UPDATE, PLAYERHOOK_ON_PLAYER_COMPLETE_QUEST, PLAYERHOOK_ON_PLAYER_QUEST_ACCEPT, PLAYERHOOK_ON_QUEST_ABANDON }) { }
    static bool Ours(uint32 q) { return q >= ForBlackrock && q <= TheRoll; }
    void OnPlayerQuestAccept(Player* p, Quest const* q) override
    {
        if (!Ours(q->GetQuestId())) return;
        if (q->GetQuestId() == ForBlackrock && !p->HasItemCount(InsigniaItem, 1)) p->AddItem(InsigniaItem, 1);
        if (q->GetQuestId() == WrongFace) NextBoast = 0;
        p->UpdateObjectVisibility();
    }
    void OnPlayerQuestAbandon(Player* p, uint32 q) override { if (Ours(q)) p->UpdateObjectVisibility(); }
    void OnPlayerCompleteQuest(Player* p, Quest const* q) override
    {
        if (!Ours(q->GetQuestId())) return;
        if (q->GetQuestId() == WrongFace) p->DestroyItemCount(InsigniaItem, 1, true);      // nobody over there falls for it anymore
        p->UpdateObjectVisibility();
    }
    static void Green(Player* p, Company& k, bool on)
    {
        if (k.green == on) return;
        k.green = on; p->GetReputationMgr().ApplyForceReaction(Blackrock, REP_FRIENDLY, on); p->GetReputationMgr().SendForceReactions();
        if (on) p->StopAttackFaction(Blackrock);
        p->UpdateObjectVisibility();
    }
    struct Clock : DataMap::Base { uint32 timer = 0, second = 0; };
    void OnPlayerUpdate(Player* p, uint32 diff) override
    {
        if (!p->IsInWorld() || p->IsBeingTeleported()) return;
        if (p->GetMapId() != EasternKingdoms) { if (Company* c = p->CustomData.Get<Company>("drums_company")) { if (c->green) Green(p, *c, false); c->known = false; c->alarm = 0; } return; }
        Clock& t = *p->CustomData.GetDefault<Clock>("drums_steppes"); if ((t.timer += diff) < 250) return;
        t.second += t.timer; t.timer = 0; Company& k = Of(p); uint64 const now = Now();
        if (k.alarm && now >= k.alarm) { k.alarm = 0; k.known = true; k.since = now; Green(p, k, false); p->UpdateObjectVisibility(); if (p->IsAlive() && p->GetExactDist2d(&Hall) < 150.0f) FoundOut(p); }
        if (k.known && (p->GetExactDist2d(&Hall) > 230.0f || !p->IsAlive()))
        {
            k.known = false; p->UpdateObjectVisibility();
            for (Life const& l : Lives) if (Squad(l.guid)) if (Creature* c = Placed(p, l.guid)) c->SetFacingTo(c->GetHomePosition().GetOrientation());
        }
        Green(p, k, p->GetZoneId() == BurningSteppes && Recruit(p));
        if (t.second < 1000) return;
        t.second = 0; if (!p->IsAlive() || p->GetZoneId() != BurningSteppes || p->GetExactDist2d(&Hall) > 230.0f || p->IsInFlight()) return;
        if (k.known) { for (Life const& l : Lives) if (Squad(l.guid)) if (Creature* c = Placed(p, l.guid)) if (!c->IsInCombat()) { float const o = p->GetAbsoluteAngle(c); if (std::abs(Position::NormalizeOrientation(c->GetOrientation() - o + float(M_PI)) - float(M_PI)) > 0.5f) c->SetFacingTo(o); } return; }
        if (!Recruit(p) || k.alarm || p->IsInCombat() || p->IsGameMaster()) return;
        if (Wanted(p) && now >= NextBoast && Close(p, Hall, 55.0f, 25.0f)) { Boast(p); return; }
        if (now >= NextAtBurzul && Close(p, BurzulsFire, 17.0f, 8.0f)) AtBurzul(p);
        else if (now >= NextAtDorgun && Close(p, DorgunsFire, 17.0f, 8.0f)) AtDorgun(p);
        else if (now >= NextInHall && !Wanted(p) && Close(p, Hall, 26.0f, 8.0f)) InHall(p);
    }
};
}
namespace Drums::Test
{
bool Stronghold(Player* p)
{
    if (p->GetMapId() != EasternKingdoms || !Recruit(p)) return false;
    if (Close(p, BurzulsFire, 25.0f, 10.0f)) return AtBurzul(p);
    if (Close(p, DorgunsFire, 25.0f, 10.0f)) return AtDorgun(p);
    return Close(p, Hall, 60.0f, 20.0f) && (Wanted(p) ? Boast(p) : InHall(p));
}
}
void AddSC_drums_steppes() { new drums_stronghold(); new drums_fireside_script(); new drums_morgash_script(); new drums_steppes_player(); }
