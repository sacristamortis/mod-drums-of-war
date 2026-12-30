// Drums of War: what the scenes and events share, and the commands for testing.
#include "drums_common.h"
#include "Chat.h"
#include "CommandScript.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "ScriptMgr.h"
#include "World.h"

namespace Drums
{
void Tell(Player* p, Creature* c, char const* text, bool loud)
{
    WorldPacket data;
    ChatHandler::BuildChatPacket(data, loud ? CHAT_MSG_MONSTER_YELL : CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, c, p, text);
    p->SendDirectMessage(&data);
}
void Engage(Creature* c, Creature* foe)
{
    if (!c->IsAlive() || !foe->IsAlive() || c->GetVictim() == foe || foe->IsInEvadeMode()) return;
    c->AI()->AttackStart(foe);
    if (foe->GetVictim()) return;
    foe->EngageWithTarget(c); foe->AI()->AttackStart(c);
}
bool Remembers(Player const* p, Seen what)
{
    Company const* c = p->CustomData.Get<Company>("drums_company");
    return (c && c->seen >> what & 1) || const_cast<Player*>(p)->GetPlayerSetting("mod-drums-of-war", what).value;
}
// If the server doesn't keep settings of characters, it is remembered until he leaves.
void Remember(Player* p, Seen what) { Of(p).seen |= 1u << what; p->UpdatePlayerSetting("mod-drums-of-war", what, 1); }
std::string Fill(char const* text, Player const* p)
{
    std::string s = text, race; if (ChrRacesEntry const* r = sChrRacesStore.LookupEntry(p->getRace())) race = r->name[0];
    std::transform(race.begin(), race.end(), race.begin(), [](unsigned char a) { return char(std::tolower(a)); });
    auto put = [&s](char const* mark, std::string const& with) { for (std::size_t i; (i = s.find(mark)) != std::string::npos;) s.replace(i, 2, with); };
    std::string cls; if (ChrClassesEntry const* k = sChrClassesStore.LookupEntry(p->getClass())) cls = k->name[0];
    std::transform(cls.begin(), cls.end(), cls.begin(), [](unsigned char a) { return char(std::tolower(a)); });
    put("$n", p->GetName()); put("$r", race); put("$c", cls);
    return s;
}
void Raise(Creature* c, uint8 level)
{
    CreatureTemplate const* t = c->GetCreatureTemplate(); CreatureBaseStats const* stats = sObjectMgr->GetCreatureBaseStats(level, t->unit_class);
    c->SetLevel(level);
    uint32 const health = std::max<uint32>(1, stats->GenerateHealth(t));
    c->SetCreateHealth(health); c->SetStatFlatModifier(UNIT_MOD_HEALTH, BASE_VALUE, float(health)); c->SetMaxHealth(health); c->SetHealth(health); c->ResetPlayerDamageReq();
    float const blow = stats->GenerateBaseDamage(t);
    c->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, blow); c->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, blow * 1.5f);
    c->SetStatFlatModifier(UNIT_MOD_ATTACK_POWER, BASE_VALUE, float(stats->AttackPower)); c->UpdateAllStats(); c->SetHealth(c->GetMaxHealth());
}
bool Spot(Player* p, float range, float angle, Position& at)
{
    Map* m = p->GetMap();
    for (float turn : { 0.0f, 0.4f, -0.4f, 0.8f, -0.8f, 1.3f, -1.3f, 1.9f, -1.9f, 2.5f, -2.5f, 3.14f })
    {
        float const a = Position::NormalizeOrientation(angle + turn), x = p->GetPositionX() + std::cos(a) * range, y = p->GetPositionY() + std::sin(a) * range;
        float const z = m->GetHeight(p->GetPhaseMask(), x, y, p->GetPositionZ() + 6.0f, true, 14.0f);
        if (!std::isfinite(z) || std::abs(z - p->GetPositionZ()) > 7.0f || m->IsInWater(p->GetPhaseMask(), x, y, z, p->GetCollisionHeight())) continue;
        PathGenerator way(p);
        if (!way.CalculatePath(x, y, z, false) || (way.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE)) || way.getPathLength() > range * 1.7f) continue;
        at = { x, y, z, Position::NormalizeOrientation(a + float(M_PI)) };
        return true;
    }
    return false;
}
constexpr float DiveSpeed = 15.0f;
bool Dive(Player* p, Position const& at, uint32 one, uint32 two)
{
    Map* m = p->GetMap(); float const away = at.GetAbsoluteAngle(p) + float(M_PI); bool any = false;
    for (int i = 0; i < 2; ++i)
    {
        float const side = i ? 1.7f : -1.7f, x = at.GetPositionX() + std::cos(away + float(M_PI) / 2) * side, y = at.GetPositionY() + std::sin(away + float(M_PI) / 2) * side;
        float z = m->GetHeight(p->GetPhaseMask(), x, y, at.GetPositionZ() + 3.0f, true, 10.0f); if (!std::isfinite(z) || std::abs(z - at.GetPositionZ()) > 5.0f) z = at.GetPositionZ();
        float const back = 17.0f + 3.0f * i, up = 15.0f + 2.0f * i;
        Creature* c = Call(m, i ? two : one, { x + std::cos(away) * back, y + std::sin(away) * back, z + up, Position::NormalizeOrientation(away + float(M_PI)) });
        if (!c) continue;
        any = true; c->SetReactState(REACT_PASSIVE); c->SetDisableGravity(true); Limit(c, 90s, true);
        ObjectGuid const prey = p->GetGUID();
        c->m_Events.AddEventAtOffset([c, x, y, z, prey]
        {
            Movement::MoveSplineInit init(c); init.MoveTo(x, y, z, false); init.SetFly(); init.SetVelocity(DiveSpeed); int32 const time = init.Launch();
            c->m_Events.AddEventAtOffset([c, prey]
            {
                if (!c->IsAlive()) return;
                c->SetDisableGravity(false); c->SetHomePosition(c->GetPosition()); c->SetReactState(REACT_AGGRESSIVE);
                Player* p = ObjectAccessor::GetPlayer(*c, prey);
                if (p && p->IsAlive() && c->GetDistance(p) < 50.0f) c->AI()->AttackStart(p);
            }, Milliseconds(std::max<int32>(time, 200) + 100));
        }, Milliseconds(150 + 400 * i));
    }
    return any;
}
}

namespace Drums::Test
{
// Each in the file it belongs to. False: not now, or not here.
bool Recruit(Player* p); bool TheGate(Player* p); bool AtKargal(Player* p); bool Road(Player* p); bool AtMargoz(Player* p);
bool Attack(Player* p); bool Ambushed(Player* p); bool Hunt(Player* p); bool Hall(Player* p); bool Shredder(Player* p); bool Worker(Player* p); bool Marching(Player* p); bool Asking(Player* p);
bool Bill(Player* p); bool Boots(Player* p); bool Pass(Player* p); bool Whispers(Player* p); bool Quarrel(Player* p);
bool Stronghold(Player* p); bool Wings(Player* p); bool Clans(Player* p); bool Harpies(Player* p); bool Horn(Player* p); bool Letter(Player* p);
}
namespace
{
using namespace Acore::ChatCommands;
class drums_commands : public CommandScript
{
public:
    drums_commands() : CommandScript("drums_commands") { }
    template <bool (*What)(Player*)> static bool Do(ChatHandler* h) { if (Player* p = h->GetPlayer(); p && What(p)) h->SendSysMessage("Drums of War: it begins."); else h->SendSysMessage("Drums of War: not now, or not here. docs/commands.md says where to stand."); return true; }
    ChatCommandTable GetCommands() const override
    {
        using namespace Drums::Test;
        static ChatCommandTable drums = {
            { "recruit", Do<Recruit>, SEC_GAMEMASTER, Console::No }, { "gate", Do<TheGate>, SEC_GAMEMASTER, Console::No }, { "kargal", Do<AtKargal>, SEC_GAMEMASTER, Console::No }, { "road", Do<Road>, SEC_GAMEMASTER, Console::No }, { "margoz", Do<AtMargoz>, SEC_GAMEMASTER, Console::No },
            { "attack", Do<Attack>, SEC_GAMEMASTER, Console::No }, { "ambush", Do<Ambushed>, SEC_GAMEMASTER, Console::No }, { "hunt", Do<Hunt>, SEC_GAMEMASTER, Console::No }, { "hall", Do<Hall>, SEC_GAMEMASTER, Console::No }, { "gurda", Do<Shredder>, SEC_GAMEMASTER, Console::No }, { "worker", Do<Worker>, SEC_GAMEMASTER, Console::No }, { "march", Do<Marching>, SEC_GAMEMASTER, Console::No }, { "eitrigg", Do<Asking>, SEC_GAMEMASTER, Console::No },
            { "inn", Do<Bill>, SEC_GAMEMASTER, Console::No }, { "gateway", Do<Boots>, SEC_GAMEMASTER, Console::No }, { "camp", Do<Pass>, SEC_GAMEMASTER, Console::No }, { "patrol", Do<Whispers>, SEC_GAMEMASTER, Console::No }, { "quarrel", Do<Quarrel>, SEC_GAMEMASTER, Console::No },
            { "stronghold", Do<Stronghold>, SEC_GAMEMASTER, Console::No }, { "wings", Do<Wings>, SEC_GAMEMASTER, Console::No },
            { "clans", Do<Clans>, SEC_GAMEMASTER, Console::No }, { "horn", Do<Horn>, SEC_GAMEMASTER, Console::No }, { "harpies", Do<Harpies>, SEC_GAMEMASTER, Console::No }, { "letter", Do<Letter>, SEC_GAMEMASTER, Console::No } };
        static ChatCommandTable root = { { "drums", drums } };
        return root;
    }
};
}
void AddSC_drums_shared() { new drums_commands(); }
