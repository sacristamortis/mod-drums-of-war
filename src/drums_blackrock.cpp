// Drums of War: the end. The bridge in Blackrock Spire, what Eitrigg has to say, and Stonard afterward.
// An instance has a thread of its own, so nothing here is kept outside of creatures and players.
#include "drums_common.h"
#include "AllCreatureScript.h"
#include "ObjectMgr.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "SmartAI.h"

namespace
{
using namespace Drums;
constexpr uint32 Squad = 9800722;      // the first of three places
bool Challenged(Player const* p) { return p->GetQuestStatus(OppositeSides) == QUEST_STATUS_INCOMPLETE && !p->HasItemCount(AxeItem, 1); }
bool Cleared(Player const* p, WorldObject const* there) { Company const* k = p->CustomData.Get<Company>("drums_company"); return Challenged(p) || (k && k->bridge && k->bridge == there->GetInstanceId()); }

// Three of Blizzard's stand on the bridge or walk over it. They aren't there for whoever has to fight on it, until he comes back another time.
struct OffTheBridge : public SmartAI
{
    explicit OffTheBridge(Creature* c) : SmartAI(c) { }
    bool CanBeSeen(Player const* p) override { return p->IsGameMaster() || !Cleared(p, me); }
    bool CanAIAttack(Unit const* who) const override { Player const* p = who->GetCharmerOrOwnerPlayerOrPlayerItself(); return !p || !Cleared(p, me); }
};
struct drums_dorgun : public ScriptedAI
{
    explicit drums_dorgun(Creature* c) : ScriptedAI(c) { }
    ObjectGuid prey; uint32 begin = 0, cleave = 0, strike = 0, shout = 0; bool ready = false; float left = 0.0f;
    void Reset() override { ready = false; begin = 0; prey.Clear(); me->SetFaction(FACTION_FRIENDLY); me->SetReactState(REACT_PASSIVE); me->SetImmuneToAll(true); me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP); }
    bool CanBeSeen(Player const* p) override { return p->IsGameMaster() || !me->IsAlive() || Challenged(p); }
    bool CanAIAttack(Unit const* who) const override { return who->GetGUID() == prey || who->GetCharmerOrOwnerGUID() == prey; }
    void MoveInLineOfSight(Unit*) override { }
    void Begin(Player* p)
    {
        if (begin || ready || !Challenged(p)) return;
        begin = 1; prey = p->GetGUID(); me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP); me->SetFacingToObject(p); Speak(me, Fill("Ha! Fight me properly, $n. Don't you dare hold back.", p).c_str(), EMOTE_ONESHOT_ROAR);
    }
    // mod-autobalance shrinks a whole group's enemy down to one player, and he would fall after a few blows. This is a fight between two: whatever
    // it has left of him, he is as strong as a good opponent for one player. Without it he stays what he is, one of the elites of the Spire.
    void Measure()
    {
        CreatureTemplate const* t = me->GetCreatureTemplate(); if (left == 0.0f) left = std::clamp(float(me->GetMaxHealth()) / float(std::max<uint32>(1, sObjectMgr->GetCreatureBaseStats(me->GetLevel(), t->unit_class)->GenerateHealth(t))), 0.01f, 1.0f);
        if (left > 0.9f) return;
        constexpr uint32 Health = 10000; constexpr float Blow = 2.0f;
        if (me->GetMaxHealth() < Health) { me->SetMaxHealth(Health); me->SetHealth(Health); me->ResetPlayerDamageReq(); }
        me->SetStatPctModifier(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT, std::max(1.0f, Blow / (t->DamageModifier * left))); me->UpdateDamagePhysical(BASE_ATTACK);
    }
    void JustDied(Unit*) override
    {
        me->Say("That was... better than crabs.", LANG_UNIVERSAL);
        if (Player* p = ObjectAccessor::GetPlayer(*me, prey)) Of(p).bridge = me->GetInstanceId();
        // his squad was watching. He has told them what to do
        static std::vector<Position> const down = { { -53.6383f, -442.827f, 78.2854f, 4.7f }, { -55.5f, -464.0f, 78.3f, 4.6f }, { -58.0f, -484.0f, 78.3f, 4.6f } };
        uint32 i = 0;
        for (Creature* c : Around(me, BridgeSoldier, 40.0f)) if (c->IsAlive())
        {
            c->m_Events.AddEventAtOffset([c] { c->HandleEmoteCommand(EMOTE_ONESHOT_SALUTE); }, Milliseconds(2500 + 200 * i));
            if (c->GetSpawnId() == Squad) c->m_Events.AddEventAtOffset([c] { Speak(c, "He told us to leave you alone if it came to this. Now get going, before somebody up there hears about it!", EMOTE_ONESHOT_POINT); }, 6s);
            c->m_Events.AddEventAtOffset([c] { Walk(c, down, [](Creature* c) { c->DespawnOrUnsummon(0ms, 7 * 24h); }); }, Milliseconds(11000 + 1300 * i)); ++i;
        }
    }
    void UpdateAI(uint32 diff) override
    {
        if (!ready)
        {
            if (!begin) return;
            begin += diff; Player* p = ObjectAccessor::GetPlayer(*me, prey); if (!p || !p->IsAlive() || p->GetDistance(me) > 60.0f) { Reset(); me->SetFacingTo(me->GetHomePosition().GetOrientation()); return; }
            if (begin < 4500) return;
            Measure(); ready = true; cleave = 4000; strike = 7000; shout = 12000; me->SetFaction(FACTION_MONSTER); me->SetImmuneToAll(false); me->SetReactState(REACT_AGGRESSIVE); AttackStart(p);
            return;
        }
        if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING)) return;
        cleave = cleave > diff ? cleave - diff : 0; strike = strike > diff ? strike - diff : 0; shout = shout > diff ? shout - diff : 0;
        if (me->IsWithinMeleeRange(me->GetVictim()))
        {
            if (!cleave) { DoCastVictim(15496); cleave = urand(6500, 9000); }
            else if (!strike) { DoCastVictim(13446); strike = urand(10000, 14000); }
            else if (!shout) { DoCastVictim(9080); shout = urand(15000, 20000); }
        }
        DoMeleeAttackIfReady();
    }
};
class drums_dorgun_script : public CreatureScript { public: drums_dorgun_script() : CreatureScript("drums_dorgun") { } CreatureAI* GetAI(Creature* c) const override { return new drums_dorgun(c); } };

class drums_the_end : public AllCreatureScript
{
public:
    drums_the_end() : AllCreatureScript("drums_the_end") { }
    CreatureAI* GetCreatureAI(Creature* c) const override
    {
        uint32 const g = c->GetSpawnId(); if (c->GetMapId() != SpireMap || (g != 43100 && g != 43101 && g != 248596) || c->GetAIName() != "SmartAI") return nullptr;
        return new OffTheBridge(c);
    }
    static bool Answer(Player* p, Creature* c, uint32 text, char const* next = nullptr, uint32 action = 0)
    {
        ClearGossipMenuFor(p); p->PlayerTalkClass->GetGossipMenu().SetMenuId(0); if (next) AddGossipItemFor(p, GOSSIP_ICON_CHAT, next, GOSSIP_SENDER_MAIN, action);
        SendGossipMenuFor(p, text, c->GetGUID()); return true;
    }
    static bool Asks(Player const* p, Creature const* c) { return c->GetEntry() == Eitrigg && c->GetSpawnId() && p->GetQuestStatus(EitriggsWisdom) == QUEST_STATUS_INCOMPLETE; }
    bool CanCreatureGossipHello(Player* p, Creature* c) override
    {
        if (Asks(p, c)) return Answer(p, c, 3573, "Rend Blackhand is alive. He calls himself Warchief.", 101);      // Blizzard's greeting
        if (c->GetEntry() == DorgunBridge) return Challenged(p) ? Answer(p, c, 9800111, "You knew I'd come.", 1) : Answer(p, c, 9800111);
        if (c->GetEntry() == GruntWithAxe) return Answer(p, c, 9800117, "It killed ten of them.", 1);
        if (c->GetEntry() == ComeHome) return Answer(p, c, c->GetSpawnId() == 9800731 ? 9800115 : 9800116);
        return false;
    }
    bool CanCreatureGossipSelect(Player* p, Creature* c, uint32, uint32 action) override
    {
        if (c->GetEntry() == GruntWithAxe && action == 1) return Answer(p, c, 9800118);
        if (Asks(p, c))
        {
            if (action == 101) return Answer(p, c, 9800119, "He has been taking our soldiers for years. Neeru Fireblade had a letter from him, signed \"The Warchief\".", 102);
            if (action == 102)
            {
                if (Creature* t = c->FindNearestCreature(Thrall, 60.0f)) { c->SetFacingToObject(t); ObjectGuid const who = p->GetGUID(); c->m_Events.AddEventAtOffset([c, who] { if (Player* p = ObjectAccessor::GetPlayer(*c, who)) if (p->GetDistance(c) < 20.0f) { c->SetFacingToObject(p); return; } c->SetFacingTo(c->GetHomePosition().GetOrientation()); }, 9s); }
                return Answer(p, c, 9800120, "Tell me about Rend.", 103);
            }
            if (action == 103) { ClearGossipMenuFor(p); p->PrepareGossipMenu(c, 2902, false); p->SendPreparedGossip(c); return true; }      // from here on it is Blizzard's
            return false;
        }
        if (c->GetEntry() != DorgunBridge || !Challenged(p)) return false;
        switch (action)
        {
            case 1: return Answer(p, c, 9800112, "Where are the others, the ones who were called up?", 2);
            case 2: return Answer(p, c, 9800113, "Walk away from this.", 3);
            case 3: return Answer(p, c, 9800114, "Then draw your axe.", 4);
            case 4: CloseGossipMenuFor(p); if (drums_dorgun* ai = dynamic_cast<drums_dorgun*>(c->AI())) ai->Begin(p); return true;
            default: return false;
        }
    }
};
class drums_blackrock_player : public PlayerScript
{
public:
    drums_blackrock_player() : PlayerScript("drums_blackrock_player", { PLAYERHOOK_ON_PLAYER_COMPLETE_QUEST, PLAYERHOOK_ON_PLAYER_QUEST_ACCEPT, PLAYERHOOK_ON_QUEST_ABANDON, PLAYERHOOK_ON_MAP_CHANGED }) { }
    static bool Ours(uint32 q) { return q == OppositeSides || q == DorgunsAxe; }
    void OnPlayerQuestAccept(Player* p, Quest const* q) override
    {
        if (!Ours(q->GetQuestId())) return;
        if (q->GetQuestId() == DorgunsAxe && !p->HasItemCount(AxeItem, 1)) p->AddItem(AxeItem, 1);      // he has put it away
        p->UpdateObjectVisibility();
    }
    void OnPlayerQuestAbandon(Player* p, uint32 q) override { if (Ours(q)) p->UpdateObjectVisibility(); }
    void OnPlayerMapChanged(Player* p) override { if (Company* k = p->CustomData.Get<Company>("drums_company")) if (k->bridge != p->GetInstanceId()) k->bridge = 0; }
    void OnPlayerCompleteQuest(Player* p, Quest const* q) override
    {
        if (!Ours(q->GetQuestId())) return;
        p->UpdateObjectVisibility(); if (q->GetQuestId() != DorgunsAxe) return;
        // Helgrum throws it to the young grunt
        Creature* h = p->FindNearestCreature(Helgrum, 40.0f); if (!h) return;
        h->m_Events.AddEventAtOffset([h] { if (Creature* g = h->FindNearestCreature(GruntWithAxe, 20.0f)) { h->SetFacingToObject(g); h->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_THROWN); } }, 500ms);
        h->m_Events.AddEventAtOffset([h] { if (Creature* g = h->FindNearestCreature(GruntWithAxe, 20.0f)) g->HandleEmoteCommand(EMOTE_ONESHOT_CHEER); }, 2500ms);
        h->m_Events.AddEventAtOffset([h] { h->SetFacingTo(h->GetHomePosition().GetOrientation()); }, 7s);
    }
};
}
void AddSC_drums_blackrock() { new drums_dorgun_script(); new drums_the_end(); new drums_blackrock_player(); }
