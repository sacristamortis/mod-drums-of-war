// Drums of War: letters. Whoever has a quest for the player, and hasn't seen him for a quarter of an hour although he could take it, writes to him.
// Each of them writes once.
#include "drums_common.h"
#include "Mail.h"
#include "ObjectMgr.h"
#include "QuestDef.h"
#include "ScriptMgr.h"

namespace
{
using namespace Drums;
constexpr uint64 Patience = 15 * Minute, Between = 5 * Minute;
constexpr uint32 First = 64;      // from here on, one place for each letter among the character's settings
struct Letter { uint32 quest, sender; char const* subject; char const* text; };
// The order is kept in the character's settings: new ones go to the end.
Letter const Letters[] =
{
    { WarchiefCalls, Thrall, "Come to Orgrimmar", "You did well in the chasm, $n. Come to me in Orgrimmar. I have work for you that I cannot give to anybody who wears my colors.\n\nThrall" },
    { Satyrs, 17355, "Demons at our fence", "Kuray'bin says that you can fight, and Torek says that you're still alive. That's good enough for me. Get to Splintertree Post, the demons are at our fence again!\n\nValusha" },
    { 1431, 5639, "Enough talk", "They've found another demon altar in Desolace, and all that anybody does about it here is talk. Come and see me in Orgrimmar, $n. I want to send somebody who hits things!\n\nCraven Drok" },
    { NewAllies, 3432, "Pigs", "I killed a quilboar last night that I'd already killed before. Get down to Camp Taurajo! I want you to see this.\n\nMankrik" },
    { Soldier, Karakul, "Somebody in my inn", "There's somebody sitting in my inn who looks up every time the door opens. Come and get him, or pay for what he drinks!\n\nInnkeeper Karakul, Stonard" },
    { Passage, 5394, "Ogres", "My best scout has just walked into a camp full of ogres, and they let him! Get over to Kargath before I lose the next one.\n\nNeeka Bloodscar" },
    { AlliancesTwo, 1068, "Two dragons", "There are two dragons sitting in my ravine, and I've got nobody to kill them with. Where are you?\n\nGorn, Kargath" },
    { ForBlackrock, Helgrum, "That insignia", "Are you still alive? Lexlort wants to see that insignia, and I won't send him anybody else with it. Get yourself to Kargath!\n\nHelgrum the Swift" },
    { 4903, 9077, "Get up here!", "Omokk is still breathing. Why is he still breathing? Get up here!\n\nWarlord Goretooth, Kargath" },
    { 1195, 4721, "The ring", "The ring troubles my sleep, young $c. I know now what must be done. Return to me in Thunder Bluff.\n\nZangen Stonehoof" },
    { TheRider, Cliffwatcher, "A rider among the Galak", "A rider moves among the Galak. Wherever he passes, warriors gather. We need a hunter, $n. Come to Freewind Post.\n\nCliffwatcher Longhorn" },
    { 1197, 4722, "There is still time", "The Galak are preparing to leave Splithoof Crag. What they guard must not leave with them! Come to Freewind Post, $n, while there is still time.\n\nRau Cliffrunner" },
    { 5361, Cliffwatcher, "Word for my brother", "I must send word to my brother in Desolace. The road is perilous, and I would trust it to no one else. Come to Freewind Post, $n.\n\nCliffwatcher Longhorn" },
    { FifthClan, Nataka, "The desert has grown quiet", "The desert has grown quiet. I fear this silence more than I ever feared their drums. Come to Ghost Walker Post, $n.\n\nNataka Longhorn" },
    { HarpiesThreaten, Maggran, "The Bloodfury", "The Bloodfury strike at us by day and by night. We are healers here, $n, not warriors. Come to Sun Rock Retreat!\n\nMaggran Earthbinder" }
};
void Send(Player* p, uint32 i)
{
    Letter const& l = Letters[i]; p->UpdatePlayerSetting("mod-drums-of-war", First + i, 1);
    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    MailDraft(l.subject, Fill(l.text, p)).SendMailTo(trans, MailReceiver(p), MailSender(MAIL_CREATURE, l.sender));
    CharacterDatabase.CommitTransaction(trans);
}
struct Post : DataMap::Base { uint32 timer = 0; uint64 last = 0; std::array<uint64, std::size(Letters)> since{}; uint32 sent = 0; };
bool Waits(Player* p, Post& k, uint32 i)
{
    if (k.sent >> i & 1 || p->GetPlayerSetting("mod-drums-of-war", First + i).value) return false;
    Quest const* q = sObjectMgr->GetQuestTemplate(Letters[i].quest); return q && p->GetQuestStatus(q->GetQuestId()) == QUEST_STATUS_NONE && p->CanTakeQuest(q, false);
}
class drums_mail final : public PlayerScript
{
public:
    drums_mail() : PlayerScript("drums_mail", { PLAYERHOOK_ON_UPDATE }) { }
    void OnPlayerUpdate(Player* p, uint32 diff) override
    {
        Post& k = *p->CustomData.GetDefault<Post>("drums_mail"); if ((k.timer += diff) < 10000) return;
        k.timer = 0; if (!p->IsInWorld() || p->GetTeamId(true) != TEAM_HORDE) return;
        uint64 const now = Now();
        for (uint32 i = 0; i < std::size(Letters); ++i)
        {
            if (!Waits(p, k, i)) { k.since[i] = 0; continue; }
            if (!k.since[i]) { k.since[i] = now; continue; }
            if (now - k.since[i] < Patience || now - k.last < Between || p->FindNearestCreature(Letters[i].sender, 60.0f)) continue;
            k.last = now; k.sent |= 1u << i; Send(p, i);
        }
    }
};
static_assert(std::size(Letters) <= 32);
}
// Every letter that waits, at once.
namespace Drums::Test { bool Letter(Player* p) { Post& k = *p->CustomData.GetDefault<Post>("drums_mail"); bool any = false; for (uint32 i = 0; i < std::size(Letters); ++i) if (Waits(p, k, i)) { k.sent |= 1u << i; Send(p, i); any = true; } return any; } }
void AddSC_drums_mail() { new drums_mail(); }
