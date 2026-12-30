// Drums of War: what the scenes and events share. Some of it was taken from Children of the Sun and The Ashes of Lordaeron and
// kept under our own name, so that each module works without the others.
#pragma once
#include "Creature.h"
#include "DataMap.h"
#include "DBCStores.h"
#include "GameTime.h"
#include "Map.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <list>
#include <string>
#include <vector>

namespace Drums
{
constexpr uint32 EasternKingdoms = 0, Kalimdor = 1, BurningSteppes = 46;
enum Quests : uint32
{
    SkullRock = 827, NeeruFireblade = 829, Encroachment = 837,
    BetweenRock = 216, BurningShadows = 832, LeadersDead = 850, Verog = 851, Hezrul = 852, Kreenig = 872, Serena = 876, Seeds = 877, Altered = 880, Consumed = 899, CallOfFire = 1525, Counterattack = 4021,
    Beast = 5761, Ruul = 6482, LostPages = 6504, Torek = 6544, Foulweald = 6621, Vorsha = 6641, Satyrs = 9534, PlansFound = 9535, Defense = 9536, Puzzling = 24429,
    WarchiefCalls = 130002, Lieutenant = 130003, NoRecruits = 130004, SecondScout = 130005, Stone = 130006, Kraul = 130007,
    KhanDezhepah = 1365, Befouled = 1434, AmongBlade = 130008, Ledger = 130009, Master = 130010, TheLetter = 130016, NewAllies = 130021,
    Continued = 1428, Dreadmaul = 3821, PaidInFull = 130033, Soldier = 130034, Splinterspear = 130035, ChangedWatch = 130036, WestRoad = 130037, NoBlood = 130038, Dispatch = 130039, Passage = 130041, NobodyTalks = 130042, OnTheHill = 130043,
    ForBlackrock = 130051, EarnBread = 130052, WorthServing = 130053, WrongFace = 130054, TheRoll = 130055, GrarkLed = 4121, GrarkSought = 4122, LordOfBlackrock = 7783,
    Angerforge = 4132, EitriggsWisdom = 4941, OppositeSides = 130061, DorgunsAxe = 130062,
    Coyotes = 1419, AlliancesTwo = 793, SightDwarves = 4081, SightOfficials = 4082, KingdomsTold = 4002, IronLegacy = 3802, SealAscension = 4743, WardBroken = 3508, TwoLoudmouths = 130044, StonardsSeal = 130045, AtTheBottom = 130056, FlyingGrunt = 130057,
    FreeKanati = 4966, KolkarBanner = 130071, TheRider = 130072, SplithoofCrag = 130073, FifthClan = 130074, OneKhan = 130075,
    HarpiesThreaten = 6282, Bloodline = 6283, AskFeathers = 130076, AgainstWind = 130077, LastNest = 130078
};
enum People : uint32
{
    Margoz = 3208, Takrin = 3336, Kargal = 3337, Grunt = 5953,
    Quilboar = 3111, Scout = 3112, Dustrunner = 3113, Battleguard = 3114, Harpy = 3115, Pillager = 3116,
    RecruitOrc = 9800001, RecruitTroll = 9800002, Geomancer = 9800010,
    NeeruHimself = 3216, Mangletooth = 3430, MankrikWaits = 9800046, TongaWaits = 3448, Charlga = 4421, Thrall = 4949, Gurda = 12718,
    BristlebackCredit = 9800030, Tonga = 9800040, MankrikRoad = 9800041, MankrikTaurajo = 9800042, MankrikKraul = 9800043, Brave = 9800050,
    Morgash = 9800060, Dorgun = 9800061, DorgunLeaves = 9800062, Peon = 9800063, DeadScout = 9800064, StoneCredit = 9800065, DorgunCredit = 9800066, HallGuard = 9800068, Huntress = 9800069,
    Eitrigg = 3144, Maurin = 4498, Takata = 5641, WifeBody = 10668, Glutton = 8567, Mordresh = 7357, Amnennar = 7358,
    MankrikDowns = 9800044, MankrikRests = 9800045, MorgashBlade = 9800080, MorgashCredit = 9800081, NeeruAtLast = 9800082, NeeruAide = 9800083, Guide = 9800084, YoungOrc = 9800085,
    StonardScout = 861, StonardExplorer = 862, StonardOrc = 864, StonardGrunt = 866, SiltCrawler = 922, Helgrum = 1442, TokKar = 5592, Karakul = 6930, Ruag = 7623, KargathGrunt = 8155, Thaltrak = 9082, Razalblade = 9083, Amakkar = 9085, Gargal = 9086, Greth = 10058,
    DorgunStonard = 9800101, DorgunFights = 9800102, HargulTower = 9800103, HargulRoad = 9800104, DorgunRoad = 9800105, Deserter = 9800106, RoadCredit = 9800107, ScoutCredit = 9800108, ExplorerCredit = 9800109, TokKarCredit = 9800110,
    Soldier864 = 9800111, KargathScout = 9800112, Urgok = 9800113, GrethFights = 9800114, Wolf = 9800115, WolfLies = 9800116, AmakkarCredit = 9800117, RazalbladeCredit = 9800118, RuagCredit = 9800119,
    Grark = 9520, Burzul = 9800121, DorgunFire = 9800125, DorgunRuins = 9800126, MorgashHall = 9800127, Umbrion = 9800128, BurningGround = 9800129,
    DorgunDepths = 9800131, DorgunBridge = 9800132, BridgeSoldier = 9800133, ComeHome = 9800139, GruntWaits = 9800140, GruntWithAxe = 9800141,
    CoyoteCredit = 9800145, AllianceCredit = 9800146, DwarvesCredit = 9800147, OfficialsCredit = 9800148, GorshakCredit = 9800149, KeyCredit = 9800150,
    Kanati = 10638, Cliffwatcher = 10537, Nataka = 11259, Darsok = 3449, Maggran = 11860, SunRockGrunt = 7730, Dezhepah = 5600, Hratha = 5402, KhanGuard = 6069, Loramus = 7783, Emberstrife = 10321, Raider = 12859, TorekHimself = 12858,
    KanatiWaits = 9800151, KanatiFights = 9800152, Zhurak = 9800153, CliffAtWalker = 9800154, NatakaBluff = 9800155, CliffBluff = 9800156, WarHorn = 9800157,
    DarsokHere = 9800161, DarsokFights = 9800162, Riven = 9800163, MankrikDune = 9800164, MankrikDragon = 9800165
};
// What a character has seen for good. Kept with him, so that nothing of it comes twice.
enum Seen : uint32 { DorgunGone, GurdaGone, CageSeen, WifeSeen, CageOpened, AtRest, RuagGone, GuardGone, SeenCount };
constexpr uint32 ReportItem = 3519, InsigniaItem = 14544, MarchItem = 6495, RollItem = 6492, AxeItem = 3128, SpireMap = 229;
constexpr uint32 BandSize = 5;
constexpr uint64 Second = 1000, Minute = 60 * Second;
inline uint64 Now() { return uint64(GameTime::GetGameTimeMS().count()); }
inline uint64 In(uint64 from, uint64 to) { return Now() + urand(uint32(from), uint32(to)); }
inline std::list<Creature*> Around(Creature* c, uint32 entry, float range) { std::list<Creature*> l; c->GetCreatureListWithEntryInGrid(l, entry, range); return l; }
// What the module knows about a player while he is in the world.
struct Company : DataMap::Base
{
    ObjectGuid who; uint32 entry = 0, said = 0, seen = 0;                 // who comes along with him, and what he has already said
    uint64 ambush = 0, quiet = 0, minute = 0; ObjectGuid huntress;       // the rest after an ambush, and after a hunt
    bool taurajoLeft = false, due = false, exposed = false; uint32 timer = 0, near = 0xFFFFFFFF;       // near: at which places he stands already
    bool green = false, known = false; uint64 alarm = 0, since = 0;       // Blackrock takes him for a recruit; or knows who he is; when it will, and since when it does
    ObjectGuid wings; uint64 roar = 0, calm = 0, next = 0, talked = 0;    // the hunts in the Burning Steppes, and when he last spoke to somebody
    bool bluff = false; uint64 horn = 0, call = 0; ObjectGuid riven;       // the valley of the Maraudine: whether the brothers have gone ahead, and until when they stay there; and the last nest
    std::array<ObjectGuid, BandSize> band; uint32 greeted = 0, spoken = 0, bridge = 0;   // the warband; the instance in which it has greeted him, and the one in which the bridge is free
};
inline Company& Of(Player* p) { return *p->CustomData.GetDefault<Company>("drums_company"); }
inline bool With(Player const* p, uint32 entry) { Company const* c = p->CustomData.Get<Company>("drums_company"); return c && c->who && c->entry == entry; }
bool Remembers(Player const* p, Seen what);
void Remember(Player* p, Seen what);
// $n, $r and $c, for words that are spoken and for letters
std::string Fill(char const* text, Player const* p);
// A creature of this level, with what the core would have given it at that level.
void Raise(Creature* c, uint8 level);
// Firm ground around him to come from, first in this direction. False if there is none.
bool Spot(Player* p, float range, float angle, Position& at);
bool Dive(Player* p, Position const& at, uint32 one, uint32 two);
// Whether the Razormane of Kreenig's camp still live, as this player sees it
inline bool CampLives(Player const* p) { return !p->GetQuestRewardStatus(Kreenig) || p->GetQuestStatus(CallOfFire) == QUEST_STATUS_INCOMPLETE || p->GetQuestStatus(CallOfFire) == QUEST_STATUS_COMPLETE; }
inline bool Done(Player const* p, uint32 q) { return p->GetQuestRewardStatus(q); }
inline bool Held(Player const* p, uint32 q) { if (Done(p, q)) return false; QuestStatus const s = p->GetQuestStatus(q); return s == QUEST_STATUS_INCOMPLETE || s == QUEST_STATUS_COMPLETE; }
// How much of an objective is done, for one who has the quest
inline uint32 Count(Player const* p, uint32 q, uint32 entry) { return Held(p, q) ? const_cast<Player*>(p)->GetReqKillOrCastCurrentCount(q, int32(entry)) : 0; }
// The brothers have gone ahead to the bluff, and they stay there until Hratha is dead and everything is said
inline bool AtTheHorn(Player const* p) { Company const* k = p->CustomData.Get<Company>("drums_company"); return Held(p, OneKhan) && (!Count(p, OneKhan, Hratha) || (k && k->horn > Now())); }
inline bool Ahead(Player const* p) { Company const* k = p->CustomData.Get<Company>("drums_company"); return AtTheHorn(p) && k && k->bluff; }
// Hargul at Splinterspear, and the road: from the day he is sought until the deserters are gone
inline bool WatchChanged(Player const* p) { return (Held(p, Splinterspear) || Done(p, Splinterspear)) && !Done(p, WestRoad); }
// The last thing one says to Dorgun on the west road
void LetThemGo(Player* p, Creature* dorgun);
// Somebody comes along with the player from here. Whoever was with him before goes his own way
bool Bring(Player* p, uint32 entry, Position const& from);
// Hargul and Urgok: from now on he is an enemy
void Turn(Creature* c, Unit* foe);
// The two places of the Burning Blade in Desolace. more: so many yards further out
inline bool InThunderAxe(WorldObject const* o, float more = 0.0f) { return o->GetMapId() == Kalimdor && o->GetPositionX() > -570.0f - more && o->GetPositionX() < -165.0f + more && o->GetPositionY() > 1620.0f - more && o->GetPositionY() < 1905.0f + more; }
inline bool InRavine(WorldObject const* o, float more = 0.0f) { return o->GetMapId() == Kalimdor && o->GetPositionX() > -2030.0f - more && o->GetPositionX() < -1780.0f + more && o->GetPositionY() > 480.0f - more && o->GetPositionY() < 720.0f + more; }
// The bluff with the war horn in the Valley of Spears, and the middle of the ground where Sister Riven comes down
inline Position const HornAt{ -1149.8f, 2891.1f, 200.8f, 0.0f }, NestAt{ 632.0f, 1822.0f, -12.5f, 0.0f };
// Neeru's insignia: they take him for one of their own, as long as he strikes none of them.
inline bool Disguised(Player const* p, WorldObject const* there)
{
    Company const* c = p->CustomData.Get<Company>("drums_company"); if (c && c->exposed) return false;
    if (!(InThunderAxe(there) && Held(p, AmongBlade)) && !(InRavine(there) && p->GetQuestStatus(Master) == QUEST_STATUS_INCOMPLETE)) return false;
    return p->HasItemCount(InsigniaItem, 1);
}
inline bool Close(WorldObject const* o, Position const& a, float r, float high = 40.0f) { return o->GetExactDist2d(&a) <= r && std::abs(o->GetPositionZ() - a.GetPositionZ()) < high; }

// Whoever speaks makes the gesture that goes with it.
inline void Gesture(Creature* c, uint32 emote) { if (emote && c->IsAlive() && !c->GetVictim() && c->getStandState() == UNIT_STAND_STATE_STAND) c->HandleEmoteCommand(emote); }
inline void Speak(Creature* c, char const* text, uint32 emote, bool loud = false)
{
    if (loud) c->Yell(text, LANG_UNIVERSAL); else c->Say(text, LANG_UNIVERSAL);
    Gesture(c, emote);
}
// In a dungeon he counts as one of the player's own, like a pet. Otherwise mod-autobalance takes him for one of the enemies there, and
// leaves him an eighth of his strength.
inline void OneOfHis(Creature* c) { if (c->IsSummon() && c->GetMap()->IsDungeon()) c->m_ControlledByPlayer = true; }
// Heard by one player alone: from somebody whom not everybody sees.
void Tell(Player* p, Creature* c, char const* text, bool loud);

inline Creature* Call(Map* map, uint32 entry, Position const& at)
{
    return map->SummonCreature(entry, at);
}
// Gone after so long, whatever happens. Nobody stays behind.
inline void Limit(Creature* c, Milliseconds after, bool fighting = false)
{
    c->m_Events.AddEventAtOffset([c, fighting] { if (fighting && c->IsInCombat()) { Limit(c, 15s, true); return; } c->DespawnOrUnsummon(); }, after);
}
// Sends c at a foe and the foe at him: the core puts whoever is attacked into combat, but gives him nobody to fight before the first blow.
void Engage(Creature* c, Creature* foe);

// A way of several points as one movement, on the real floor. The points were measured in the game, so they are taken as they are.
template <class Then> void Arrive(Creature* c, uint32 left, float o, Then then)
{
    c->m_Events.AddEventAtOffset([c, left, o, then]
    {
        if (!c->IsAlive()) return;
        if (!c->movespline->Finalized() && left) { Arrive(c, left - 1, o, then); return; }
        c->SetFacingTo(o); then(c);
    }, 300ms);
}
template <class Then> void Walk(Creature* c, std::vector<Position> const& way, Then then, bool run = false)
{
    c->GetMotionMaster()->Clear(); c->GetMotionMaster()->MoveIdle(); c->StopMoving(); c->SetWalk(!run);
    Movement::PointsArray path; path.push_back(G3D::Vector3(c->GetPositionX(), c->GetPositionY(), c->GetPositionZ())); float length = 0.0f;
    for (Position const& a : way)
    {
        G3D::Vector3 const from = path.back(), to(a.GetPositionX(), a.GetPositionY(), a.GetPositionZ()); length += (to - from).length();
        uint32 const n = std::max<uint32>(1, uint32((to - from).length() / 1.5f));
        for (uint32 i = 1; i <= n; ++i)
        {
            G3D::Vector3 q = from + (to - from) * (float(i) / float(n));
            for (float up : { 1.4f, 3.0f, 6.0f })      // the nearest floor first; on a slope the straight line may lie further off it
            {
                float const z = c->GetMap()->GetHeight(c->GetPhaseMask(), q.x, q.y, q.z + up, true, 2.0f * up);
                if (std::isfinite(z) && std::abs(z - q.z) < up) { q.z = z; break; }
            }
            path.push_back(q);
        }
    }
    Movement::MoveSplineInit init(c); init.MovebyPath(path); init.SetWalk(!run); init.Launch();
    Arrive(c, uint32(length / (run ? 6.0f : 2.5f) / 0.3f) + 40, way.back().GetOrientation(), then);
}
}
