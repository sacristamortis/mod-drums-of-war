// Drums of War: the centaur. Khan Zhurak in Splithoof Crag, the war horn on the bluff in the Valley of Spears and whoever answers it, and the clans
// that turn on each other afterwards.
#include "drums_common.h"
#include "ScriptMgr.h"
#include "Spell.h"

namespace
{
using namespace Drums;
constexpr uint32 BlowHorn = 7285, Mouthpiece = 6074, Hoof = 5869, ClansFaction = 134, WildFaction = 1620;      // the last one: against everybody, centaur too
Position const Walker{ -1200.0f, 1735.0f, 92.0f, 0.0f };
// The way up to the horn. There is only room for one at a time.
std::vector<Position> const WayUp =
{
    { -1098.1951f, 2896.196f, 143.27727f, 0.0f }, { -1090.0364f, 2886.4214f, 144.07672f, 0.0f }, { -1080.4001f, 2873.1758f, 151.44154f, 0.0f }, { -1065.9753f, 2858.9937f, 159.55963f, 0.0f }, { -1057.7222f, 2864.0137f, 160.33478f, 0.0f },
    { -1056.907f, 2870.938f, 161.32906f, 0.0f }, { -1056.5615f, 2877.783f, 163.64488f, 0.0f }, { -1066.6545f, 2900.0994f, 175.9322f, 0.0f }, { -1066.5123f, 2912.8386f, 179.26534f, 0.0f }, { -1074.4855f, 2915.4573f, 179.47827f, 0.0f },
    { -1093.8439f, 2912.3008f, 184.40883f, 0.0f }, { -1104.5184f, 2909.6865f, 186.15521f, 0.0f }, { -1111.1438f, 2905.7627f, 188.40764f, 0.0f }, { -1116.9312f, 2899.83f, 191.4559f, 0.0f }, { -1127.3942f, 2896.514f, 195.09393f, 3.2f }
};
// Riders of a clan come to blows with those who already stand there. True if anybody does
bool TurnOnEachOther(Map* m, Position const& heart, Creature* eye, float from, float to, uint32 most, bool speak)
{
    std::vector<Creature*> there; for (uint32 e : { 4654, 4656, 4657, 4658, 4659 }) for (Creature* c : Around(eye, e, 130.0f)) if (c->IsAlive() && !c->IsInCombat() && !c->IsSummon() && c->GetPositionZ() < 165.0f && c->GetExactDist2d(&heart) > from && c->GetExactDist2d(&heart) < to) there.push_back(c);
    std::sort(there.begin(), there.end(), [&heart](Creature* a, Creature* b) { return a->GetExactDist2d(&heart) < b->GetExactDist2d(&heart); }); if (there.size() > most) there.resize(most);
    static constexpr uint32 kinds[] = { 4634, 4636, 4095, 4632 }; uint32 n = 0;
    for (Creature* c : there)
    {
        Position at = c->GetPosition(); float const o = float(rand_norm()) * 2.0f * float(M_PI); bool good = false;
        for (float turn = 0.0f; turn < 6.0f && !good; turn += 0.7f) { float const x = c->GetPositionX() + std::cos(o + turn) * 7.0f, y = c->GetPositionY() + std::sin(o + turn) * 7.0f, z = m->GetHeight(1, x, y, c->GetPositionZ() + 3.0f, true, 6.0f); if (std::isfinite(z) && std::abs(z - c->GetPositionZ()) < 2.0f && c->IsWithinLOS(x, y, z + 2.0f)) { at = { x, y, z, Position::NormalizeOrientation(o + turn + float(M_PI)) }; good = true; } }
        if (!good) continue;
        Creature* r = Call(m, kinds[n % 4], at); if (!r) continue;
        r->SetFaction(WildFaction); Raise(r, c->GetLevel()); r->SetHomePosition(at); r->SetCorpseDelay(60); Limit(r, 80s, true); ObjectGuid const foe = c->GetGUID();
        r->m_Events.AddEventAtOffset([r, foe] { if (Creature* c = r->GetMap()->GetCreature(foe)) if (r->IsAlive() && !r->GetVictim()) Engage(r, c); }, Milliseconds(400 + 500 * n));
        if (speak && !n) { r->Yell("The Maraudine lied to us!", LANG_UNIVERSAL); c->m_Events.AddEventAtOffset([c] { if (c->IsAlive()) c->Yell("Die, Kolkar dogs!", LANG_UNIVERSAL); }, 3500ms); }
        ++n;
    }
    return n;
}

// ================================================================ Khan Zhurak
struct drums_khan : public ScriptedAI
{
    explicit drums_khan(Creature* c) : ScriptedAI(c) { }
    uint32 shout = 0, strike = 0; bool angry = false;
    bool CanBeSeen(Player const* p) override { return p->IsGameMaster() || Held(p, SplithoofCrag); }
    bool CanAIAttack(Unit const* u) const override { Player const* p = u->GetCharmerOrOwnerPlayerOrPlayerItself(); return !p || Held(p, SplithoofCrag); }
    void Reset() override { shout = 4000; strike = 6500; angry = false; }
    void JustEngagedWith(Unit*) override { me->Yell("Five clans! One Khan! We will trample you into the dust!", LANG_UNIVERSAL); }
    void JustDied(Unit*) override { me->Say("Hratha... will finish it...", LANG_UNIVERSAL); }
    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim()) return;
        if (!angry && HealthBelowPct(30)) { angry = true; DoCastSelf(8599, true); }
        if (shout <= diff) { shout = 25000; DoCastSelf(13730); } else shout -= diff;
        if (strike <= diff) { strike = 7000; DoCastVictim(11976); } else strike -= diff;
        DoMeleeAttackIfReady();
    }
};
// ================================================================ Nataka and Cliffwatcher on the bluff. They can't be killed, and what they kill is the player's
struct drums_brother : public ScriptedAI
{
    explicit drums_brother(Creature* c) : ScriptedAI(c) { me->SetReactState(REACT_DEFENSIVE); }
    ObjectGuid whose;
    bool CanBeSeen(Player const* p) override { return p->IsGameMaster() || AtTheHorn(p); }
    void MoveInLineOfSight(Unit*) override { }
    void DamageTaken(Unit*, uint32& damage, DamageEffectType, SpellSchoolMask) override { uint32 const floor = std::max<uint32>(1, me->CountPctFromMaxHealth(25)); damage = me->GetHealth() <= floor ? 0 : std::min(damage, me->GetHealth() - floor); }
    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType, SpellSchoolMask) override
    {
        Creature* c = victim ? victim->ToCreature() : nullptr; Player* p = ObjectAccessor::GetPlayer(*me, whose); if (!c || !p || !damage || !p->IsInMap(c)) return;
        if (!c->hasLootRecipient()) c->SetLootRecipient(p);
        if (c->isTappedBy(p)) c->LowerPlayerDamageReq(std::min(damage, c->GetHealth()));
    }
    void UpdateAI(uint32) override { if (UpdateVictim()) DoMeleeAttackIfReady(); }
};
// ================================================================ the horn
struct drums_horn : public ScriptedAI
{
    explicit drums_horn(Creature* c) : ScriptedAI(c) { me->SetReactState(REACT_PASSIVE); me->setActive(true); }
    ObjectGuid who, khan; bool story = false, begun = false, arrived = false, together = false; uint32 time = 0, tick = 0, wave = 0, since = 0, over = 0; std::vector<ObjectGuid> foes;
    void AttackStart(Unit*) override { }
    void MoveInLineOfSight(Unit*) override { }
    void EnterEvadeMode(EvadeReason) override { }
    Creature* Brother(uint32 entry) const { return me->FindNearestCreature(entry, 45.0f); }
    void Says(uint32 entry, char const* text, Milliseconds after, uint32 emote = 0, bool loud = true)
    {
        ObjectGuid const p = who; me->m_Events.AddEventAtOffset([this, entry, text, emote, loud, p] { Player* q = ObjectAccessor::GetPlayer(*me, p); if (Creature* c = Brother(entry)) if (q) Speak(c, Fill(text, q).c_str(), emote, loud); }, after);
    }
    // One after the other up the narrow way
    void Send(std::vector<uint32> const& kinds)
    {
        since = 0; uint32 n = 0;
        for (uint32 kind : kinds)
        {
            me->m_Events.AddEventAtOffset([this, kind, n]
            {
                if (over) return;
                Position at = WayUp.front(); at.m_orientation = 4.0f; Creature* c = Call(me->GetMap(), kind, at); if (!c) return;
                if (c->GetFaction() != ClansFaction) { c->SetFaction(ClansFaction); Raise(c, 36 + n % 3); }
                if (kind == Hratha) { khan = c->GetGUID(); c->SetMaxHealth(c->GetMaxHealth() * 3); c->SetFullHealth(); }
                c->SetReactState(REACT_PASSIVE); c->SetHomePosition(WayUp.back()); c->SetCorpseDelay(kind == Hratha ? 600 : 90); c->setActive(true); foes.push_back(c->GetGUID());
                ObjectGuid const p = who; bool const his = n % 3 == 0 && kind != Hratha; uint32 const other = n % 2 ? CliffBluff : NatakaBluff;
                Walk(c, { WayUp.begin() + 1, WayUp.end() }, [p, his, other](Creature* c)
                {
                    c->SetReactState(REACT_AGGRESSIVE); Player* q = ObjectAccessor::GetPlayer(*c, p); Creature* b = c->FindNearestCreature(other, 45.0f);
                    if (b && !his && b->IsAlive()) Engage(c, b); else if (q && q->IsAlive()) c->AI()->AttackStart(q);
                }, true);
            }, Milliseconds(1 + 2600 * n)); ++n;
        }
        pending = uint32(kinds.size()) * 2600;
    }
    uint32 pending = 0;
    void Fail(Player* p)
    {
        over = 1; if (p) { Of(p).horn = 0; if (!p->HasItemCount(Mouthpiece, 1, true)) p->AddItem(Mouthpiece, 1); }      // he can try again
        for (ObjectGuid const& id : foes) if (Creature* c = me->GetMap()->GetCreature(id)) if (c->IsAlive()) c->DespawnOrUnsummon(4s);
        me->DespawnOrUnsummon(2s);
    }
    void Fallen(Player* p, Creature* c)
    {
        over = 1; Company& k = Of(p); k.horn = Now() + 34 * Second; c->Say("The ring... is broken...", LANG_UNIVERSAL);
        me->m_Events.AddEventAtOffset([this] { TurnOnEachOther(me->GetMap(), HornAt, me, 0.0f, 90.0f, 7, true); }, 3500ms);
        Says(NatakaBluff, "See how they turn on one another! It is over.", 9s, EMOTE_ONESHOT_POINT, false);
        Says(CliffBluff, "Take the Hoof to Cairne Bloodhoof, $n. He must decide what becomes of it.", 15s, EMOTE_ONESHOT_TALK, false);
        me->DespawnOrUnsummon(60s);
    }
    void UpdateAI(uint32 diff) override
    {
        if (!story || over) return;
        time += diff; since += diff; if ((tick += diff) < 500) return;
        tick = 0; Player* p = ObjectAccessor::GetPlayer(*me, who);
        if (!p || !p->IsInWorld() || !p->IsAlive() || !p->IsInMap(me) || p->GetDistance(me) > 75.0f || p->GetQuestStatus(OneKhan) != QUEST_STATUS_INCOMPLETE) { if (Creature* c = me->GetMap()->GetCreature(khan)) if (p && p->IsAlive() && !c->IsAlive()) { Fallen(p, c); return; } Fail(p); return; }
        if (!begun) { begun = true; Of(p).horn = Now() + 15 * Minute; Says(CliffBluff, "They come! Ancestors, watch over us!", 2500ms, EMOTE_ONESHOT_ROAR); }
        uint32 alive = 0; Creature* h = me->GetMap()->GetCreature(khan);
        for (uint32 b : { uint32(NatakaBluff), uint32(CliffBluff) }) if (Creature* c = Brother(b))
        {
            if (drums_brother* ai = dynamic_cast<drums_brother*>(c->AI())) ai->whose = who;
            if (c->GetVictim() || c->IsInEvadeMode()) continue;
            Creature* foe = nullptr; float far = 26.0f;
            for (ObjectGuid const& id : foes) if (Creature* f = me->GetMap()->GetCreature(id)) if (f->IsAlive() && f->HasReactState(REACT_AGGRESSIVE) && c->GetDistance(f) < far) { far = c->GetDistance(f); foe = f; }
            if (foe) Engage(c, foe);
        }
        for (ObjectGuid const& id : foes) if (Creature* f = me->GetMap()->GetCreature(id)) if (f->IsAlive())
        {
            ++alive; if (f->GetVictim() || !f->HasReactState(REACT_AGGRESSIVE) || f->IsInEvadeMode()) continue;
            f->AI()->AttackStart(p);
        }
        if (h && !h->IsAlive()) { Fallen(p, h); return; }
        if (h && !arrived && (h->HasReactState(REACT_AGGRESSIVE) || h->GetExactDist2d(me) < 34.0f)) { arrived = true; h->Yell("The Hoof is mine! Kneel!", LANG_UNIVERSAL); Says(CliffBluff, "We do not kneel!", 3500ms); }
        if (h && !together && h->HealthBelowPct(65)) { together = true; Says(NatakaBluff, "Stand with me, brother!", 100ms); Says(CliffBluff, "Always!", 2800ms); }
        if (h || since < pending + 1500) return;
        switch (wave)
        {
            case 0: if (time > 3500) { ++wave; Send({ 4634, 4095, 4636 }); } break;
            case 1: if (!alive || since > 60000) { ++wave; Send({ 4636, 4099, 4634, 4095 }); } break;
            case 2: if (!alive || since > 65000) { ++wave; Send({ 4656, 4657, 4659 }); } break;
            case 3: if (!alive || since > 90000) { ++wave; Send({ KhanGuard, Hratha, KhanGuard }); } break;
            default: break;
        }
    }
    // As it was: for everybody who has come for the key alone
    void Stock()
    {
        struct { uint32 delay, entry; Position at; } static const all[] = { { 0, 6069, { -1126.97f, 2901.03f, 194.33f, 3.45f } }, { 0, 6069, { -1123.14f, 2892.65f, 194.96f, 3.11f } }, { 40, 6070, { -1129.04f, 2895.67f, 195.7f, 3.11f } }, { 40, 6069, { -1130.01f, 2901.11f, 195.35f, 3.35f } }, { 40, 6069, { -1125.46f, 2890.14f, 195.27f, 2.9f } },
            { 100, Hratha, { -1129.9f, 2896.08f, 195.91f, 3.15f } }, { 100, 6070, { -1130.26f, 2894.02f, 196.27f, 3.15f } }, { 100, 6069, { -1134.43f, 2902.35f, 196.56f, 3.85f } }, { 100, 6069, { -1131.98f, 2886.77f, 197.59f, 2.55f } } };
        for (auto const& a : all) me->m_Events.AddEventAtOffset([this, a] { if (Creature* c = Call(me->GetMap(), a.entry, a.at)) Limit(c, 3000s, true); }, Seconds(a.delay) + 1ms);
        me->DespawnOrUnsummon(105s);
    }
};
bool Sound(Player* p)
{
    if (p->GetMapId() != Kalimdor || !Close(p, HornAt, 60.0f, 40.0f) || p->FindNearestCreature(WarHorn, 80.0f)) return false;
    Creature* c = Call(p->GetMap(), WarHorn, HornAt); drums_horn* ai = c ? dynamic_cast<drums_horn*>(c->AI()) : nullptr; if (!ai) return false;
    if (p->GetQuestStatus(OneKhan) == QUEST_STATUS_INCOMPLETE && !Count(p, OneKhan, Hratha)) { ai->who = p->GetGUID(); ai->story = true; } else ai->Stock();
    return true;
}
uint64 NextClash = 0;
class drums_centaurs_player final : public PlayerScript
{
public:
    drums_centaurs_player() : PlayerScript("drums_centaurs_player", { PLAYERHOOK_ON_UPDATE, PLAYERHOOK_ON_SPELL_CAST, PLAYERHOOK_ON_PLAYER_QUEST_ACCEPT, PLAYERHOOK_ON_CREATURE_KILL_CREDIT }) { }
    void OnPlayerSpellCast(Player* p, Spell* s, bool) override { if (s->GetSpellInfo()->Id == BlowHorn) Sound(p); }
    void OnPlayerQuestAccept(Player* p, Quest const* q) override { if (q->GetQuestId() == OneKhan) { Of(p).bluff = false; Of(p).horn = 0; } }
    void OnPlayerCreatureKillCredit(Player* p, Creature* c) override { if (c->GetEntry() == Dezhepah && Held(p, KhanDezhepah)) c->Say("Kill me... Another will carry the banner...", LANG_UNIVERSAL); }
    struct Clock : DataMap::Base { uint32 timer = 0; };
    void OnPlayerUpdate(Player* p, uint32 diff) override
    {
        if (p->GetMapId() != Kalimdor || !p->IsInWorld() || p->IsBeingTeleported()) return;
        Clock& t = *p->CustomData.GetDefault<Clock>("drums_centaurs"); if ((t.timer += diff) < 1000) return;
        t.timer = 0; uint64 const now = Now();
        if (Held(p, OneKhan))
        {
            Company& k = Of(p);
            if (!k.bluff && p->GetExactDist2d(&Walker) > 95.0f) { k.bluff = true; p->UpdateObjectVisibility(); }      // the brothers have gone ahead
            bool const dead = Count(p, OneKhan, Hratha);
            if (dead && k.horn && now > k.horn) { k.horn = 0; p->UpdateObjectVisibility(); }
            if (dead && (!k.horn || now + 18 * Second > k.horn) && now > k.call && p->IsAlive() && !p->HasItemCount(Hoof, 1, true)) { k.call = now + 20 * Second; p->AddItem(Hoof, 1); }
        }
        if (!Done(p, OneKhan) || !p->IsAlive() || p->IsInFlight() || !Close(p, HornAt, 230.0f, 150.0f)) return;
        if (!NextClash) NextClash = In(20 * Second, 90 * Second);
        if (now > NextClash) { Creature* eye = nullptr; for (uint32 e : { 4657, 4656, 4658, 4654, 4659 }) if (!eye) eye = p->FindNearestCreature(e, 90.0f); NextClash = eye && TurnOnEachOther(p->GetMap(), p->GetPosition(), eye, 18.0f, 75.0f, 3, true) ? In(6 * Minute, 14 * Minute) : In(10 * Second, 20 * Second); }
    }
};
class drums_khan_script final : public CreatureScript { public: drums_khan_script() : CreatureScript("drums_khan") { } CreatureAI* GetAI(Creature* c) const override { return new drums_khan(c); } };
class drums_brother_script final : public CreatureScript { public: drums_brother_script() : CreatureScript("drums_brother") { } CreatureAI* GetAI(Creature* c) const override { return new drums_brother(c); } };
class drums_horn_script final : public CreatureScript { public: drums_horn_script() : CreatureScript("drums_horn") { } CreatureAI* GetAI(Creature* c) const override { return new drums_horn(c); } };
}
namespace Drums::Test
{
bool Horn(Player* p) { return Sound(p); }
bool Clans(Player* p) { if (p->GetMapId() == Kalimdor) for (uint32 e : { 4657, 4656, 4658, 4654, 4659 }) if (Creature* eye = p->FindNearestCreature(e, 90.0f)) return TurnOnEachOther(p->GetMap(), p->GetPosition(), eye, 5.0f, 80.0f, 3, true); return false; }
}
void AddSC_drums_centaurs() { new drums_khan_script(); new drums_brother_script(); new drums_horn_script(); new drums_centaurs_player(); }
