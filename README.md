<h1 align="center">World of Warcraft: Drums of War</h1>
<div align="center">

![Status](https://img.shields.io/badge/Status-Complete-green)
![Platform](https://img.shields.io/badge/Platform-AzerothCore-blue)
![Client](https://img.shields.io/badge/Client-3.3.5a-red)
![Campaign](https://img.shields.io/badge/Campaign-Level_1--60-gold)
![Experience](https://img.shields.io/badge/Experience-Classic+-darkgreen)

</div>

<p align="center">
  <img src="assets/drums-of-war-logo.png" width="400">
</p>

**World of Warcraft: Drums of War** is a story-driven Classic+ expansion for the Orcs. The campaign adds over hundred original quests, expanding upon the Burning Blade and Warchief Rend's "True Horde" in Blackrock Mountain; building towards the grand finale from Durotar to the Burning Steppes, in the same fashion as the Alliance's Onyxia story line. The campaign introduces many new systems for the different zones, a plethora of new NPC's, and followers. Wrapping up many of the story lines introduced in the early Horde areas, but which were never completed.

As the third installment in the **Campaign Mods Series**, end game content receives special attention. For the full experience, it is advised to also add the **Ashes of Lordaeron** and the **Children of the Sun** Campaigns. As its recurring characters will begin to play a major role in the closing days before the opening of the Dark Portal.

## Features

<img src="assets/zone-ambushes.png">

Several zones have received the **zone ambush** system, where there is a chance you will be attacked on the road by the regional threat while out questing. Centaur raids can occur in the vicinity of Centaur held places; Quilboar near the giant thorns; and Satyr wherever the foul Fel resides. Settlements that note the threats they face daily now show it visually, with raids against it from nearby enemies. Quests to stop the threat now reward you with peace instead of just loot and experience; stopping the raids and ambushes in the region for good.

The ambushes are never unfair, with enemies and levels corresponding to the zone you're in. The chance of them triggering is random, with a 1-hour cooldown per trigger point. The system is therefore not a difficulty add-on to the game, as much as it is a narrative device, based on the original story of each given zone. 

<img src="assets/prey-system.png">

The **prey system** compliments the zone ambush system; the foe's champions hunt you down throughout the zone wherever you are. In Ashenvale, Sentinels stalk you through the ancient forest, attacking from the shadows when you least expect it: during questing, traveling, mob slaying, or just resting. In the Burning Steppes, a Black Dragon soars through the sky, ready to burn any who would be so foolish to linger outside for too long. While a Night Elven Huntress might be a foe you may best, the Dragon is not; and fleeing is never shameful, if it means you can fight for the Horde another day.

The prey system brings another layer of danger and immersion to the world of Azeroth in those regions where threat is spelled in every quest text. These enemies will never appear while in friendly settlements, or while your HP is lower than 20%. They also never stay after you died, resetting their counter before a new appearance.


<img src="assets/horde-champions.png">

As the third installment in the **Campaign mods series**, and having fought beside the races of the Horde, with its many recurring characters, the time has finally come for you all to unite. When you've completed all the quests of the main characters and reached level 60, they will join you as followers in the many raids of Blackrock Mountain. From Mankrik in the Barrens and his long war against the Quilboar, to the Deathstalker Quinn and the Forsaken War Machine. The followers fight beside you, each with their own set of actions based on their class. When one of them falls, they simply kneel, and by the end of the fight, they get back up to fight another day.

The **Horde Champions**, while mechanically simple, help a solo player through the more difficult content, while giving your long adventure through Azeroth, and the friends you made along the way, a fitting end.

## Gameplay Advice

New quests and original ones have been connected to create an immersive, story focused progression through the zones. As such, many original ways a quest could open has been changed. All content is playable, if you're stuck, make sure you've completed all the quests.

For quest chains that continue later (due to level restriction), you will be notified via mail, who and where the chain picks up.

PVP faction reputation has been changed as well: as a single-player experience is the focus of the mod, all PVP quests have been removed and faction reputation has been tied to zone completion (e.g. Warsong Outriders is gained via Ashenvale quests). Completing all the content in a zone grants you revered, exalted is reachable only through wearing the faction's tabard and killing mobs (grey enemies give no reputation). All PVP faction vendors have their items changed to require reputation and gold.

Repeatable quests have been made a single-turn in. The reputation they gave has been re-calculated into their other quests, so you don't lose anything.


## Requirements
- AzerothCore WotLK, master branch. Developed and tested at commit
  `5b770ccdfaca790c0037c6ca0a753a39e0202c91` (28 Nov 2026). Newer revisions should work; schema changes in the
  world tables the module writes would show up as SQL errors at startup.
- A WoW 3.3.5a (12340) client.
- [**mod-cornerstone**](https://github.com/sacristamortis/mod-cornerstone) **1.0.0 or newer**, the shared base of these campaigns. It brings the client patch `patch-X.MPQ`.
- [mod-individual-progression](https://github.com/ZhengPeiRu21/mod-individual-progression).
- [mod-autobalance](https://github.com/azerothcore/mod-autobalance) is recommended. The dungeons and raids of the
  campaign are designed to be played solo with it.

## Installation
1. Back up your world and character databases.
2. Put `mod-cornerstone` and this module into the `modules` folder of your AzerothCore source, run CMake and build the server again.
3. Put `patch-X.MPQ` from the [release of mod-cornerstone](https://github.com/sacristamortis/mod-cornerstone/releases) into the `Data` folder of the client.
4. Make the server maps again with the new patch, as the README of mod-cornerstone describes.
5. Start the worldserver. The SQL applies by itself, also over an older version. The log says whether the module has found mod-cornerstone.

**To remove the module** take it out, build again and run `tools/uninstall-world.sql` with the server stopped.


## License and Disclaimer

World of Warcraft: Drums of War is an independent, unofficial, non-commercial fan project. It is not affiliated with, endorsed by, sponsored by, or associated with Blizzard Entertainment or Microsoft. World of Warcraft, Warcraft III, Warcraft, and their associated characters, locations, trademarks, artwork, and intellectual property belong to their respective rights holders. Third-party software and assets remain subject to their respective licenses and ownership.
