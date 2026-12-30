// Drums of War: attacks on the Crossroads, the Great Lift, Splintertree Post, Zoram'gar Outpost, Ghost Walker Post and the beach of the swamp, and the ambushes on the roads.
// Each of them happens on one map and in one thread, so what belongs to nobody in particular needs no lock.
#include "drums_common.h"
#include "ScriptMgr.h"

namespace
{
using namespace Drums;
using Way = std::vector<Position>;
bool CentaursBeaten(Player const* p) { return Done(p, LeadersDead) && Done(p, Verog) && Done(p, Hezrul) && Done(p, Counterattack); }
struct Tribe { std::vector<uint32> kinds; std::vector<Way> ways; bool (*open)(Player const*); char const* begins; char const* over; };
struct Raid
{
    Position heart; float radius; uint32 area, guard, size; bool both; std::vector<Tribe> tribes; float width = 1.0f; uint32 map = Kalimdor, faction = 0;      // faction: for those who by nature leave the guards alone
   
    std::vector<ObjectGuid> foes{}; std::vector<Position> ends{}; Tribe const* now = nullptr; uint64 next = 0, began = 0, tick = 0, over = 0; bool running = false, seen = false, shouted = false;
};
Raid Raids[] =
{
    { { -460.0f, -2650.0f, 95.0f, 0.0f }, 170.0f, 380, 3501, 4, true,
      { { { 3266, 3265, 3268, 3266, 3267 }, { { { -297.39737f, -2691.3352f, 93.38195f, 2.9624827f }, { -322.7443f, -2686.6628f, 94.329254f, 2.9585557f }, { -358.4446f, -2683.0566f, 95.83843f, 3.0410225f } },
                                              { { -485.80524f, -2762.478f, 91.667786f, 1.4073939f }, { -481.27222f, -2732.4119f, 92.73627f, 1.4348829f }, { -477.31677f, -2706.7056f, 94.722885f, 1.4034669f } } },
          [](Player const* p) { return !Done(p, Kreenig); }, "Razormane! Weapons up!", "Drag them off the road." },
        { { 3274, 3273, 3275, 3272, 3274 }, { { { -354.6911f, -2418.7405f, 95.74828f, 4.721772f }, { -351.99332f, -2467.3708f, 91.93985f, 4.7688956f }, { -351.08734f, -2508.4116f, 94.733055f, 4.721773f } },
                                              { { -654.85876f, -2654.4724f, 95.78772f, 0.0054512f }, { -607.0495f, -2654.2117f, 95.78772f, 0.0054512f }, { -571.21985f, -2654.0166f, 95.66097f, 0.0054512f } } },
          [](Player const* p) { return !CentaursBeaten(p); }, "Centaurs! Hold the gate!", "Is that all of them?" } } },
    { { -4600.2485f, -1844.4911f, 86.1f, 0.0f }, 110.0f, 0, Brave, 4, false,
      { { { 3459, 3457, 3458, 3456 }, { { { -4473.633f, -1807.226f, 86.12781f, 4.503316f }, { -4483.0186f, -1851.4612f, 86.10909f, 3.2427518f }, { -4562.8833f, -1850.6505f, 86.10841f, 3.128869f }, { -4600.2485f, -1844.4911f, 86.10981f, 2.9796433f } } },
          [](Player const* p) { return !Done(p, Kraul); }, "Quilboar! They must not reach the lift!", "May their spirits walk a better road." } } },
    { { 2218.0f, -2535.0f, 84.0f, 0.0f }, 140.0f, 0, 12903, 3, true,
      { { { 6115, 11697, 6073 }, { { { 2219.3528f, -2449.1782f, 91.9334f, 4.3290668f }, { 2213.5315f, -2464.294f, 88.89117f, 4.3447747f }, { 2209.2393f, -2485.151f, 83.5245f, 4.509708f }, { 2205.9075f, -2504.1943f, 81.93591f, 4.5411234f }, { 2217.6082f, -2528.2244f, 83.91298f, 5.1655135f } },
                                     { { 2226.1404f, -2581.3928f, 96.00205f, 1.9532361f }, { 2220.6511f, -2565.548f, 90.63334f, 1.8825502f }, { 2218.9043f, -2544.7173f, 84.93374f, 1.6312227f } } },
          [](Player const* p) { return Held(p, Satyrs) || Held(p, PlansFound) || p->GetQuestStatus(Defense) == QUEST_STATUS_INCOMPLETE; }, "Demons! Hold the gate!", "Burn what's left of them." } } },
    { { 3388.0f, 1010.0f, 3.0f, 0.0f }, 130.0f, 0, 12903, 4, false,
      { { { 3711, 3712, 3715, 3713, 3717 }, { { { 3436.0957f, 1061.8135f, -0.4562745f, 3.8099174f }, { 3429.849f, 1056.9608f, 0.75212127f, 3.8020635f }, { 3410.0037f, 1041.5438f, 1.7316921f, 3.8020635f }, { 3387.096f, 1023.74774f, 2.4750967f, 3.8020635f } },
                                                { { 3460.14f, 956.0813f, 4.699667f, 2.5846906f }, { 3439.5273f, 968.91547f, 4.9530787f, 2.5846906f }, { 3422.8652f, 979.29004f, 5.3224654f, 2.5846906f }, { 3388.9573f, 996.6134f, 5.0371137f, 2.6828654f } } },
          [](Player const*) { return true; }, "Naga on the beach!", "They never learn." } } },
    { { -1259.26f, 1703.59f, 89.9f, 0.0f }, 150.0f, 597, 8154, 4, false,
      { { { 4664, 4666, 4663, 4665 }, { { { -1268.1791f, 1583.3328f, 58.99623f, 0.91967916f }, { -1252.4912f, 1603.9213f, 60.809742f, 0.91967916f }, { -1240.5604f, 1627.1796f, 64.57897f, 1.1121018f }, { -1236.4224f, 1636.3264f, 66.95555f, 1.3869913f }, { -1238.1061f, 1643.6965f, 69.34275f, 1.7953985f }, { -1240.9994f, 1654.081f, 74.561646f, 1.8425224f },
                                            { -1244.1703f, 1664.8229f, 80.34302f, 1.8582304f }, { -1246.9882f, 1674.3551f, 85.615486f, 1.8582304f }, { -1250.1045f, 1681.2429f, 89.26498f, 1.9956751f }, { -1253.2689f, 1687.9543f, 90.56097f, 2.011383f }, { -1257.2692f, 1696.4386f, 89.98501f, 2.011383f }, { -1259.2606f, 1703.5863f, 89.90354f, 1.8425224f } } },
          [](Player const* p) { return !Done(p, Master); }, "The Burning Blade comes! Stand your ground!", "The land has drunk enough blood tonight." } }, 0.55f },
    { { -10855.0f, -4094.0f, 22.0f, 0.0f }, 110.0f, 0, 863, 4, false,
      { { { 750, 751, 747, 752 }, { { { -10807.282f, -4122.7734f, 22.920568f, 2.5162506f }, { -10820.89f, -4114.195f, 22.01555f, 2.5790825f }, { -10832.77f, -4104.8867f, 22.471085f, 2.4769807f } },
                                    { { -10902.919f, -4106.9995f, 22.48375f, 0.09722343f }, { -10887.59f, -4107.195f, 22.023172f, 6.2704535f }, { -10874.577f, -4104.2456f, 22.41708f, 0.22288688f } } },
          [](Player const* p) { return !Done(p, Continued); }, "Fish men! Get off my beach!", "Throw them back in. All of them." } }, 0.8f, EasternKingdoms, 554 }
};
// The guard who speaks: the one closest to where they arrive, or, if the player can't see that far, the one closest to him.
Creature* Guard(Map* m, Raid const& r, Position const& at, Player const* p, float range = 50.0f)
{
    Creature* best = nullptr; float far = range;
    for (auto const& i : m->GetCreatureBySpawnIdStore()) if (Creature* c = i.second) if (c->GetEntry() == r.guard && c->IsAlive() && c->GetExactDist2d(&at) < far) { far = c->GetExactDist2d(&at); best = c; }
    return (!best || best->GetExactDist2d(p) > 85.0f) && range < 80.0f ? Guard(m, r, p->GetPosition(), p, 85.0f) : best;
}
bool Begin(Player* p, Raid& r)
{
    if (r.running) return false;
    std::vector<Tribe const*> open; for (Tribe const& t : r.tribes) if (t.open(p)) open.push_back(&t);
    if (open.empty()) return false;
    Map* m = p->GetMap(); r.now = open[urand(0, uint32(open.size()) - 1)]; r.foes.clear(); r.ends.clear();
    std::vector<Way const*> ways; uint32 const first = urand(0, uint32(r.now->ways.size()) - 1); ways.push_back(&r.now->ways[first]);
    if (r.both && r.now->ways.size() > 1 && !urand(0, 2)) ways.push_back(&r.now->ways[1 - first]);
    static constexpr float line[][2] = { { 0.0f, 0.0f }, { -2.6f, 2.4f }, { -2.8f, -2.4f }, { -5.4f, 0.4f }, { -5.8f, 3.4f } };      // behind and beside the first one
    for (Way const* w : ways)
    {
        r.ends.push_back(w->back());
        for (uint32 i = 0; i < r.size; ++i)
        {
            Way own = *w;
            for (Position& q : own)
            {
                float const o = q.GetOrientation(); q.m_positionX += std::cos(o) * line[i][0] - std::sin(o) * line[i][1] * r.width; q.m_positionY += std::sin(o) * line[i][0] + std::cos(o) * line[i][1] * r.width;
                float const z = m->GetHeight(1, q.GetPositionX(), q.GetPositionY(), q.GetPositionZ() + 4.0f, true, 10.0f); if (std::isfinite(z) && std::abs(z - q.GetPositionZ()) < 5.0f) q.m_positionZ = z;
            }
            Creature* c = Call(m, r.now->kinds[(i + urand(0, 1) * (i > 1)) % r.now->kinds.size()], own.front()); if (!c) continue;
            if (r.faction) c->SetFaction(r.faction);
            c->SetHomePosition(own.back()); c->SetCorpseDelay(75); c->setActive(true); Limit(c, 150s, true); own.erase(own.begin());
            c->m_Events.AddEventAtOffset([c, own] { if (c->IsAlive() && !c->GetVictim()) Walk(c, own, [](Creature*) { }, true); }, Milliseconds(200 + 250 * i));
            r.foes.push_back(c->GetGUID());
        }
    }
    r.running = !r.foes.empty(); r.shouted = false; r.began = Now(); r.over = r.tick = 0;
    return r.running;
}
void Fight(Player* p, Raid& r)
{
    Map* m = p->GetMap();
    uint64 const now = Now();
    if (!r.running || now - r.tick < 500) return;
    r.tick = now; uint32 alive = 0;
    if (!r.shouted && now - r.began > 1500) { r.shouted = true; if (r.now->begins) if (Creature* g = Guard(m, r, r.ends.front(), p)) { if (Creature* c = m->GetCreature(r.foes.front())) if (!g->GetVictim()) g->SetFacingToObject(c); Speak(g, r.now->begins, EMOTE_ONESHOT_POINT, true); } }
    for (ObjectGuid const& id : r.foes)
    {
        Creature* c = m->GetCreature(id); if (!c || !c->IsAlive()) continue;
        ++alive; if (c->GetVictim()) continue;
        bool there = false; for (Position const& e : r.ends) there |= c->GetExactDist2d(&e) < 16.0f;
        if (!there) continue;
        Creature* foe = nullptr; float far = 42.0f;
        for (Creature* g : Around(c, r.guard, far)) if (g->IsAlive() && c->GetDistance(g) < far) { far = c->GetDistance(g); foe = g; }
        if (foe) Engage(c, foe);
    }
    if (alive && now - r.began < 4 * Minute) return;
    if (!r.over) { r.over = now; return; }
    if (now - r.over < 2500) return;
    Creature* g = r.now->over ? Guard(m, r, r.ends.front(), p) : nullptr;
    if (g && g->GetVictim() && now - r.over < 15 * Second) return;
    if (g && now - r.began < 3 * Minute) Speak(g, r.now->over, EMOTE_ONESHOT_TALK);
    r.running = false; r.next = In(30 * Minute, 45 * Minute);
}
bool At(Player* p, Raid const& r) { return Close(p, r.heart, r.radius, 60.0f) && (!r.area || p->GetAreaId() == r.area); }

// ================================================================ the ambushes
struct Place { Position at; uint32 one, two; uint8 low, high; bool air; bool (*over)(Player const*); bool ring = false; };      // ring: riders of several clans, as strong as he is
bool RingBroken(Player const* p) { return Done(p, OneKhan) || !(Held(p, TheRider) || Done(p, TheRider)); }
char const* const RingCalls[] = { "Five clans! One Khan!", "Kneel before the Khan!", "For the ring!" };
Place const Places[] =
{
    { { -1506.8624f, -2549.0415f, 91.72383f, 0.0f }, 3274, 3275, 11, 21, false, CentaursBeaten },
    { { -983.22375f, -2480.6067f, 92.31435f, 0.0f }, 3273, 3274, 10, 20, false, CentaursBeaten },
    { { -282.4938f, -2145.4675f, 95.84445f, 0.0f }, 3272, 3273, 9, 18, false, CentaursBeaten },
    { { -164.58043f, -2678.325f, 92.77721f, 0.0f }, 3265, 3267, 8, 17, false, [](Player const* p) { return Done(p, Kreenig); } },
    { { 102.537445f, -2954.4294f, 95.863976f, 0.0f }, 3265, 3268, 8, 17, false, [](Player const* p) { return Done(p, Kreenig); } },
    { { -737.0993f, -2985.9163f, 92.68001f, 0.0f }, 3266, 3268, 8, 17, false, [](Player const* p) { return Done(p, Kreenig); } },
    { { -2179.114f, -2183.507f, 95.78764f, 0.0f }, 3258, 3260, 13, 23, false, [](Player const* p) { return Done(p, Consumed); } },
    { { -3692.1553f, -2018.7256f, 91.66689f, 0.0f }, 3456, 3457, 17, 28, false, [](Player const* p) { return Done(p, Kraul); } },
    { { -4348.7144f, -1879.6721f, 90.17844f, 0.0f }, 3457, 3458, 19, 30, false, [](Player const* p) { return Done(p, Kraul); } },
    { { 714.50885f, -2317.8855f, 91.666794f, 0.0f }, 3276, 3277, 11, 21, true, [](Player const* p) { return Done(p, Serena); } },
    { { 2868.295f, -97.45548f, 101.12196f, 0.0f }, 3925, 3924, 19, 30, false, [](Player const* p) { return Done(p, BetweenRock); } },
    { { 2455.097f, -1188.5039f, 124.30533f, 0.0f }, 3743, 3745, 19, 30, false, [](Player const* p) { return Done(p, Foulweald); } },
    { { 2437.5037f, -1318.8165f, 125.26564f, 0.0f }, 3743, 3749, 19, 30, false, [](Player const* p) { return Done(p, Foulweald); } },
    { { -525.30505f, 1450.4484f, 88.443054f, 0.0f }, 4664, 4666, 26, 38, false, [](Player const* p) { return Done(p, Master) || Held(p, AmongBlade); } },
    { { -694.83234f, 1610.1287f, 88.37449f, 0.0f }, 4664, 4663, 26, 38, false, [](Player const* p) { return Done(p, Master) || Held(p, AmongBlade); } },
    { { -655.8545f, 1839.5382f, 88.532585f, 0.0f }, 4666, 4665, 26, 38, false, [](Player const* p) { return Done(p, Master) || Held(p, AmongBlade); } },
    { { -185.74342f, 1415.0247f, 96.04382f, 0.0f }, 4670, 4672, 26, 38, false, [](Player const* p) { return Done(p, Befouled); } },
    { { -388.6538f, 1148.7443f, 98.73593f, 0.0f }, 4673, 4671, 26, 38, false, [](Player const* p) { return Done(p, Befouled); } },
    { { -780.34204f, 1180.672f, 98.24231f, 0.0f }, 4633, 4632, 26, 38, false, [](Player const* p) { return Done(p, KhanDezhepah); } },
    { { -950.96466f, 1181.3201f, 89.668396f, 0.0f }, 4634, 4633, 26, 38, false, [](Player const* p) { return Done(p, KhanDezhepah); } },
    { { -1176.6191f, 1200.035f, 95.3828f, 0.0f }, 4632, 4635, 26, 38, false, [](Player const* p) { return Done(p, KhanDezhepah); } },
    { { -5278.6016f, -2184.425f, -53.084007f, 0.0f }, 4099, 4634, 23, 36, false, RingBroken, true },
    { { -4746.4805f, -1250.9753f, -53.95516f, 0.0f }, 4095, 4636, 23, 36, false, RingBroken, true },
    { { -4658.378f, -1109.0283f, -53.653492f, 0.0f }, 4099, 4656, 23, 36, false, RingBroken, true },
    { { -1516.2484f, 1212.9094f, 94.34752f, 0.0f }, 4636, 4656, 30, 46, false, RingBroken, true },
    { { -1900.4163f, 2429.7727f, 59.821613f, 0.0f }, 4634, 4657, 30, 46, false, RingBroken, true },
    { { -1785.584f, 2866.7778f, 56.489143f, 0.0f }, 4095, 4659, 30, 46, false, RingBroken, true },
    { { -647.57404f, 2044.4993f, 94.25903f, 0.0f }, 4636, 4659, 30, 46, false, RingBroken, true }
};
static_assert(std::size(Places) <= 32);      // one bit each in Company::near
bool Spring(Player* p, Place const& a)
{
    if (a.air) return Dive(p, a.at, a.one, a.two);
    bool any = false; float const side = p->GetOrientation() + (urand(0, 1) ? 1.75f : -1.75f);
    for (uint32 i = 0; i < 2; ++i)
    {
        Position at; if (!Spot(p, 21.0f + 2.0f * i, side + 0.22f * i, at)) continue;
        Creature* c = Call(p->GetMap(), i ? a.two : a.one, at); if (!c) continue;
        any = true; Limit(c, 90s, true); if (a.ring) { Raise(c, std::clamp<uint8>(p->GetLevel(), 24, 44)); if (!i) c->Yell(RingCalls[urand(0, 2)], LANG_UNIVERSAL); }
        ObjectGuid const prey = p->GetGUID();
        c->m_Events.AddEventAtOffset([c, prey] { Player* p = ObjectAccessor::GetPlayer(*c, prey); if (p && c->IsAlive() && p->IsAlive() && !c->GetVictim() && c->GetDistance(p) < 60.0f) c->AI()->AttackStart(p); }, Milliseconds(250 + 300 * i));
    }
    return any;
}
class drums_attacks_player : public PlayerScript
{
public:
    drums_attacks_player() : PlayerScript("drums_attacks_player", { PLAYERHOOK_ON_UPDATE }) { }
    struct Clock : DataMap::Base { uint32 timer = 0; };
    void OnPlayerUpdate(Player* p, uint32 diff) override
    {
        uint32 const map = p->GetMapId(); if ((map != Kalimdor && map != EasternKingdoms) || !p->IsInWorld() || p->IsBeingTeleported()) return;
        Clock& t = *p->CustomData.GetDefault<Clock>("drums_attacks"); if ((t.timer += diff) < 1000) return;
        t.timer = 0; uint64 const now = Now();
        for (Raid& r : Raids) if (r.map == map && (Close(p, r.heart, r.radius + 100.0f, 120.0f) || now - r.began > 5 * Minute)) Fight(p, r);      // whoever is near watches over it
        if (!p->IsAlive() || p->IsInFlight()) return;
        for (Raid& r : Raids) if (r.map == map && At(p, r))
        {
            if (!r.seen) { r.seen = true; r.next = In(5 * Minute, 14 * Minute); }
            if (now >= r.next && !r.running) Begin(p, r);
        }
        if (map != Kalimdor) return;      // there are no ambushes in the east
        Company& k = Of(p);
        for (uint32 i = 0; i < std::size(Places); ++i)
        {
            Place const& a = Places[i]; bool const near = Close(p, a.at, 22.0f, 14.0f), came = near && !(k.near >> i & 1);
            k.near = near ? k.near | 1u << i : k.near & ~(1u << i);
            if (!came || now < k.ambush || p->GetLevel() < a.low || p->GetLevel() > a.high || p->IsInCombat() || p->IsGameMaster() || a.over(p) || urand(1, 100) > 15) continue;
            if (Spring(p, a)) k.ambush = now + 30 * Minute;
        }
    }
};
}
namespace Drums::Test
{
bool Attack(Player* p) { for (Raid& r : Raids) if (r.map == p->GetMapId() && Close(p, r.heart, r.radius, 60.0f)) return Begin(p, r); return false; }
bool Ambushed(Player* p) { if (p->GetMapId() == Kalimdor) for (Place const& a : Places) if (Close(p, a.at, 45.0f, 40.0f)) return Spring(p, a); return false; }
}
void AddSC_drums_attacks() { new drums_attacks_player(); }
