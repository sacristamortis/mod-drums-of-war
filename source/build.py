"""Writes the module's SQL, its uninstaller and docs/changed-rows.md out of the texts and places in this folder.

    python3 source/build.py                          from source/stock.json
    python3 source/build.py --stock world --others ac reads stock.json again: "world" is an unchanged database of the core's
                                                     revision, "ac" the same with Cornerstone, Ashes and Children applied.
                                                     Rows that mod-individual-progression changes come from a third one (see ip)

The SQL can run any number of times: it empties the module's own numbers and writes them anew, and gives Blizzard's rows whole values."""
import collections, json, math, os, re, subprocess, sys
from pathlib import Path
H = Path(__file__).resolve().parent; R = H.parent
VERSION = '0.7.0'
CACHE = H / 'stock.json'; cache = json.loads(CACHE.read_text()) if CACHE.exists() else {}
arg = lambda n: sys.argv[sys.argv.index(n) + 1] if n in sys.argv else None
STOCK, OTHERS = arg('--stock'), arg('--others')
if STOCK: cache = {}
IP = os.environ.get('IP_CLIENT', '').split()      # the command of a database client for the world with mod-individual-progression

def ask(name, sql, db=None):
    """A query whose answer is kept in stock.json, so that the builder also works without a database."""
    if STOCK:
        cols = subprocess.run(['mariadb', db or STOCK, '--batch', '-e', sql], capture_output=True, text=True, check=True).stdout.split('\n')
        head = cols[0].split('\t') if cols[0] else []
        un = lambda x: None if x == 'NULL' else re.sub(r'\\(.)', lambda m: {'n': '\n', 't': '\t', '0': '\0'}.get(m[1], m[1]), x)
        cache[name] = [dict(zip(head, map(un, l.split('\t')))) for l in cols[1:] if l]
    return cache[name]

def ip(name, sql):
    """The same from a database with mod-individual-progression, for rows that it changes: so that a removal gives back what it had made of them."""
    if STOCK:
        t = subprocess.run([*IP, '--batch', '-e', sql], capture_output=True, text=True, check=True).stdout.split('\n')
        un = lambda x: None if x == 'NULL' else re.sub(r'\\(.)', lambda m: {'n': '\n', 't': '\t', '0': '\0'}.get(m[1], m[1]), x)
        head = t[0].split('\t') if t[0] else []; cache['ip ' + name] = [dict(zip(head, map(un, l.split('\t')))) for l in t[1:] if l]
    return cache['ip ' + name]

# ---------------------------------------------------------------- texts
Q = collections.OrderedDict(); quest = window = None
for l in '\n'.join((H / f).read_text() for f in ('durotar.txt', 'barrens.txt', 'ashenvale.txt', 'desolace.txt', 'stonard.txt', 'badlands.txt', 'steppes.txt', 'blackrock.txt', 'centaurs.txt', 'harpies.txt')).splitlines():
    if not l.strip() or l.startswith('#'): continue
    if l[0] == '*': quest, _, title = l[1:].strip().partition(' '); Q[quest] = {'title': title} if title else {}
    elif l[0] == '=': window = l[1:].strip(); Q[quest][window] = []
    elif window == 'objective': Q[quest][window] = l.strip()
    else: g, t = l.split(' ', 1); Q[quest][window].append((int(g), t))
NEERU = Q.pop('neeru'); GOSSIP = Q.pop('gossip') | Q.pop('gossip2') | Q.pop('gossip3') | Q.pop('gossip4') | Q.pop('gossip5') | Q.pop('gossip6') | Q.pop('gossip7'); NEW = 130001; REWRITTEN = [int(k) for k in Q if int(k) < 130000]
text = lambda w: '$B$B'.join(t for _, t in w)
def gestures(w):
    g = [a for a, _ in w if a]; assert len(g) <= 4
    return {**{f'Emote{i+1}': g[i] if i < len(g) else 0 for i in range(4)}, **{f'EmoteDelay{i+1}': 600 if 0 < i < len(g) else 0 for i in range(4)}}

# ---------------------------------------------------------------- gestures for the windows of Blizzard's that have none
CUES = ((6, r'\?["”]?$'), (11, r'\b(ha ha|ha!|hah|haha|heh)'), (2, r'^(well met|welcome|greetings|hail)\b|\b(thank you|thanks|my thanks|grateful|in your debt|honou?r to)\b'),
        (66, r"\b(lok'tar|for the horde|throm'ka|you have served|served .{0,20}well|victory|honou?r|proud|proved yourself|proven yourself)\b"),
        (25, r'\b(to the|in the|just) (far )?(north|south|east|west)(east|west)?\b|\b(north|south|east|west)(east|west)? of (here|the)|\b(over|down|up) there\b|\bdown the road\b|\byou\'ll find (them|him|her|it)\b'),
        (5, r'!["”]?$'), (274, r'^(no|never|nobody|nothing|none|don\'t|i can\'t|i cannot|we can\'t|we cannot)\b|\b(i won\'t|will not|must not|cannot|can\'t|impossible|refuse)\b'),
        (273, r'^(yes|good|excellent|very good|well done|splendid|perfect|indeed|very well)\b|\b(well done|good work|excellent work)\b'))
ONCE = {6: 2, 2: 1, 11: 1, 25: 1, 5: 2, 274: 1, 273: 1, 66: 1}
ORDER = r'(Go|Take|Bring|Find|Kill|Slay|Destroy|Hunt|Head|Travel|Speak|Break|Drive|Clear|Seek|Return|Collect|Gather|Get|Silence|Search|Venture|Make your way|Report|Defeat|Free|Follow|Deliver)\b'
def choose(t, bows, most=4, orders=False):
    """One gesture for each thought, at most four, in the order of the text. Orcs salute where others bow."""
    t = re.sub(r'\$[gG][^;]*;', '', re.sub(r'<[^>]*>', '\n', re.sub(r'\$[bB]', '\n', t or '')))
    paras = [p.strip() for p in t.split('\n') if re.search('[A-Za-z]', p)]
    if not paras: return []
    if len(paras) < 3 and sum(map(len, paras)) > 160:      # few paragraphs: halve the long ones
        out = []
        for p in paras:
            s = re.split(r'(?<=[.!?])["”]?\s+', p); h = (len(s) + 1) // 2
            out += [' '.join(s[:h]), ' '.join(s[h:])] if len(s) > 2 else [p]
        paras = out
    if len(paras) > most: k = len(paras) / most; paras = [' '.join(paras[int(i * k):int((i + 1) * k)]) for i in range(most)]
    left = dict(ONCE); got = []
    for p in paras:
        s = [x.strip() for x in re.split(r'(?<=[.!?])\s+', p) if x.strip()]; pick = 1
        for e, cue in CUES:
            e2 = 66 if e == 2 and not bows else e
            if left[e2] and e2 != (got[-1] if got else 0) and any(re.search(cue, x, re.I) for x in s): pick = e2; left[e2] -= 1; break
        if pick == 1 and orders and left[25] and p is paras[-1] and any(re.match(ORDER, x) for x in s): pick = 25; left[25] -= 1      # the order comes last
        got.append(pick)
    return got
# chosen by hand where the rule above only finds people talking. A row that has a gesture of Blizzard's keeps it in the first place
BY_HAND = {'quest_details': {1365: (274, 5, 1, 25), 1366: (273, 5, 66), 1367: (274, 1, 25), 1368: (274, 25), 1370: (1, 5, 25), 1371: (1, 11, 5), 1380: (5, 1, 274, 25), 1434: (274, 1, 25), 5381: (274, 25), 5386: (1, 20, 25), 5561: (11, 25), 5581: (1, 274, 25), 5763: (1, 2, 25), 6132: (20, 274, 4, 25), 6134: (25, 1, 5), 6143: (274, 18, 20), 7029: (274, 1, 25), 822: (273, 6, 25, 11), 824: (1, 25), 874: (273, 274, 25, 1), 876: (273, 1, 25), 882: (1, 25, 5, 1), 906: (25, 1), 913: (1, 25), 1095: (1, 274, 25), 1145: (1, 25, 1), 1486: (1, 274, 25), 1487: (273, 1, 274, 5), 1510: (274, 25), 1530: (1, 273, 274, 25), 1535: (1, 25), 1795: (1, 25, 5), 1801: (274, 1, 25), 1841: (1, 25), 4146: (4, 25), 4962: (273, 1, 25, 1), 4963: (273, 1, 25, 1), 870: (1, 274, 25), 871: (5, 25), 872: (273, 1, 25), 844: (1, 25), 4921: (1, 274, 18), 1489: (274, 1, 25), 1490: (1, 274, 25), 878: (25, 274, 1), 879: (1, 274, 25), 893: (1, 6, 25), 5041: (274, 25), 9534: (5, 274, 25), 850: (1, 25), 851: (273, 25), 852: (273, 25), 4021: (5, 25, 66), 6503: (1, 25), 6504: (1, 20, 25), 6544: (5, 25, 66), 3301: (1, 274, 25), 6442: (5, 25),
    784: (1, 5, 25), 786: (66, 1, 274, 25), 788: (11, 25), 789: (25, 1, 6), 790: (5, 1, 20, 25), 791: (274, 25, 1, 6), 792: (1, 274, 25, 1), 804: (5, 274, 20), 808: (1, 25, 274, 5), 812: (20, 274, 25), 816: (20, 274, 18),
    817: (1, 274, 25), 818: (274, 6, 1, 25), 825: (25, 1, 1), 826: (25, 1, 274, 5), 831: (274, 1, 14, 5), 834: (1, 274, 25), 835: (1, 25, 6), 837: (274, 1, 25), 842: (25, 14, 6), 829: (274, 1, 25), 924: (1, 1, 25, 5), 1499: (25, 1), 1505: (66, 25), 2161: (6, 274, 20, 25),
    5441: (5, 25, 274), 6394: (1, 25, 5), 1884: (1, 25, 1), 6062: (1, 25, 1), 6082: (1, 25, 1), 6083: (1, 1, 25, 1)},
  'quest_offer_reward': {1367: (4, 5, 1), 1368: (1, 273), 1370: (11, 5, 273), 1381: (4, 5, 66), 1481: (6, 273, 1), 1482: (273, 1, 25), 5821: (274, 1), 25: (1, 273), 235: (2, 1), 742: (2, 1), 6382: (2, 1), 6383: (1, 5), 824: (274, 1), 843: (274, 5, 1), 860: (6, 1, 273, 5), 885: (1, 274, 1, 273), 896: (5, 273), 905: (6, 1, 274), 1148: (274, 25), 1153: (273, 5, 1, 66), 1498: (273, 1), 1535: (1, 274), 5043: (5, 273), 4921: (18,), 870: (273, 1), 880: (2, 1), 871: (273, 1), 872: (66, 273), 878: (274, 1, 18), 879: (273, 274, 1), 893: (5, 273, 25), 6504: (4, 1), 9534: (66, 1), 4021: (5, 66), 6544: (66, 1),
    789: (1, 66), 790: (274,), 804: (5, 273, 66, 1), 805: (1, 274, 66, 20), 808: (2,), 826: (1, 2, 25), 837: (66,), 834: (4, 1), 835: (4, 1, 273), 1499: (273, 1), 1525: (1, 274, 1), 9626: (1,), 13189: (66, 1, 4, 66)}}
waiting = lambda t: 6 if '?' in (t or '') else 5 if '!' in (t or '') else 1

ZONES = [i for i in json.loads((H / 'people.json').read_text()) if i != 3663]      # everybody with a quest in the Barrens, Ashenvale, Desolace, the Swamp of Sorrows, the Badlands and the Burning Steppes, by the borders of the zones
STORY = (4949, 3216, 3521, 3337)               # Thrall, Neeru, Ak'Zeloth, Kargal
people = ask('people', f"""select t.entry, t.name, min(m.CreatureDisplayID) look from creature_template t join creature_template_model m on m.CreatureID=t.entry
 where (t.entry in {STORY} or t.entry in (select id from creature where map=1 and position_x between -1500 and 1400 and position_y between -5800 and -3790) or t.entry in {tuple(ZONES)})
 and (t.entry in (select id from creature_queststarter) or t.entry in (select id from creature_questender)) group by t.entry""")
ids = ','.join(p['entry'] for p in people)
start = ask('start', f'select id, quest from creature_queststarter where id in ({ids})'); end = ask('end', f'select id, quest from creature_questender where id in ({ids})')
qs = ','.join(sorted({r['quest'] for r in start + end} | {str(k) for k in REWRITTEN}, key=int))
info = {int(r['ID']): r for r in ask('quests', f'select ID, LogTitle, AllowableRaces, QuestDescription, LogDescription, QuestCompletionLog, RequiredNpcOrGo1, RequiredNpcOrGoCount1, RequiredItemId1, RequiredItemCount1, ObjectiveText1 from quest_template where ID in ({qs})')}
tables = {t: {int(r['ID']): r for r in ask(t, f'select * from {t} where ID in ({qs})')} for t in ('quest_details', 'quest_offer_reward', 'quest_request_items')}
if STOCK and not OTHERS: sys.exit('--others is needed with --stock')
if STOCK:      # rows that Cornerstone, Ashes or Children change or add
    seen = {}
    for t in ('quest_template', 'quest_details', 'quest_offer_reward', 'quest_request_items'):
        rows = lambda d: {l.split('\t')[0]: l for l in subprocess.run(['mariadb', d, '-N', '--batch', '-e', f'select * from {t} where ID in ({qs})'], capture_output=True, text=True, check=True).stdout.splitlines()}
        a, b = rows(STOCK), rows(OTHERS); seen[t] = sorted(int(k) for k in set(a) | set(b) if a.get(k) != b.get(k))
    cache['theirs'] = seen
theirs = {k for l in cache['theirs'].values() for k in l}
assert not theirs & set(REWRITTEN), theirs & set(REWRITTEN)
ORCS = set(json.loads((H / 'orcs.json').read_text()))
horde = lambda k: int(info[k]['AllowableRaces']) == 0 or int(info[k]['AllowableRaces']) & 690
bows = lambda rel, k: not any(int(r['id']) in ORCS for r in rel if int(r['quest']) == k)
E4 = [f'Emote{i}' for i in range(1, 5)]; D4 = [f'EmoteDelay{i}' for i in range(1, 5)]
soft = []      # (table, id, None or the row as it is, the new values)
def four(g): return {**{e: g[i] if i < len(g) else 0 for i, e in enumerate(E4)}, **{d: 600 if 0 < i < len(g) else 0 for i, d in enumerate(D4)}}
for rel, table, words, orders in ((start, 'quest_details', lambda k: info[k]['QuestDescription'], True), (end, 'quest_offer_reward', lambda k: (tables['quest_offer_reward'].get(k) or {}).get('RewardText'), False)):
    for k in sorted({int(r['quest']) for r in rel} & set(info)):
        if k in theirs or not horde(k) or (k in REWRITTEN and ('offer' if orders else 'reward') in Q[str(k)]): continue
        row, t = tables[table].get(k), words(k); g = list(BY_HAND[table].get(k) or choose(t, bows(rel, k), orders=orders))
        if not g or (row is None and not orders): continue
        have = [int(row[e]) for e in E4] if row else [0] * 4
        if any(have):      # Blizzard's own stay. A long text with a single one gets the rest
            if sum(map(bool, have)) > 1 or not have[0] or (len(g) < 3 or len(t) < 260) and k not in BY_HAND[table]: continue
            g = have[:1] + g[1:]
        soft.append((table, k, row, four(g)))
for k in sorted({int(r['quest']) for r in end} & set(info)):
    row = tables['quest_request_items'].get(k)
    if k in theirs or not horde(k) or not row or not (row['CompletionText'] or '').strip() or int(row['EmoteOnComplete']) or int(row['EmoteOnIncomplete']) or (k in REWRITTEN and 'progress' in Q[str(k)]): continue
    soft.append(('quest_request_items', k, row, {'EmoteOnComplete': 1, 'EmoteOnIncomplete': waiting(row['CompletionText'])}))

# ---------------------------------------------------------------- the module's own people
A, Z = 9800000, 9809999; P = f'BETWEEN {A} AND {Z}'; QP = 'BETWEEN 130000 AND 139999'
own = collections.OrderedDict((t, []) for t in ('creature_template', 'creature_template_model', 'creature_equip_template', 'creature_template_addon', 'creature', 'creature_addon', 'smart_scripts', 'npc_text', 'quest_template', 'quest_template_addon',
    'quest_details', 'quest_offer_reward', 'quest_request_items', 'creature_queststarter', 'creature_questender', 'quest_poi', 'quest_poi_points', 'conditions', 'creature_loot_template', 'gossip_menu', 'gossip_menu_option'))
def creature(entry, name, like, **ch):
    c = {'entry': entry, 'name': name, 'subname': '', 'gossip_menu_id': 0, 'minlevel': 1, 'maxlevel': 1, 'exp': 0, 'faction': 35, 'npcflag': 0, 'speed_walk': 1, 'speed_run': 1.14286, 'detection_range': 18, 'rank': 0,
         'DamageModifier': 1, 'BaseAttackTime': 2000, 'RangeAttackTime': 2000, 'BaseVariance': 1, 'RangeVariance': 1, 'unit_class': 1, 'unit_flags': 0, 'unit_flags2': 2048, 'dynamicflags': 0, 'type': 7, 'type_flags': 0,
         'lootid': 0, 'pickpocketloot': 0, 'mingold': 0, 'maxgold': 0, 'AIName': '', 'MovementType': 0, 'HoverHeight': 1, 'HealthModifier': 1, 'ManaModifier': 1, 'ArmorModifier': 1, 'ExperienceModifier': 1, 'RegenHealth': 1, 'flags_extra': 0, 'ScriptName': '', 'VerifiedBuild': 0}
    assert not set(ch) - set(c), ch; own['creature_template'].append({**c, **ch})
    for i, d in enumerate(like): own['creature_template_model'].append({'CreatureID': entry, 'Idx': i, 'CreatureDisplayID': d, 'DisplayScale': 1, 'Probability': 1, 'VerifiedBuild': 0})
def holds(entry, *items):
    own['creature_equip_template'].append({'CreatureID': entry, 'ID': 1, 'ItemID1': items[0], 'ItemID2': (items + (0, 0))[1], 'ItemID3': (items + (0, 0))[2], 'VerifiedBuild': 0})
# the recruits: plain clothes, faces that Blizzard made for the recruits of the war effort, and trolls from the Barrens
creature(9800001, 'Razor Hill Recruit', (15650, 15651, 15652, 15653), minlevel=10, maxlevel=10, faction=29, unit_flags=768, ScriptName='drums_recruit'); holds(9800001, 5289)
creature(9800002, 'Razor Hill Recruit', (4092, 4093, 4357), minlevel=10, maxlevel=10, faction=29, unit_flags=768, ScriptName='drums_recruit'); holds(9800002, 5289)
# the Geomancer: Blizzard's, two levels lower
creature(9800010, 'Razormane Geomancer', (6093,), minlevel=10, maxlevel=10, faction=109, unit_class=8, lootid=3269, pickpocketloot=3269, mingold=4, maxgold=27, AIName='SmartAI', MovementType=1); holds(9800010, 1906)
smart = lambda i, ev, p, act, a, target, what, flags=0, chance=100: own['smart_scripts'].append(dict(entryorguid=9800010, source_type=0, id=i, link=0, event_type=ev, event_phase_mask=0, event_chance=chance, event_flags=flags,
    **{f'event_param{n+1}': (p + [0] * 6)[n] for n in range(6)}, action_type=act, **{f'action_param{n+1}': (a + [0] * 6)[n] for n in range(6)}, target_type=target, target_param1=0, target_param2=0, target_param3=0, target_param4=0, target_x=0, target_y=0, target_z=0, target_o=0, comment='Razormane Geomancer (Drums of War) - ' + what))
smart(0, 1, [1000, 1000, 1800000, 1800000], 11, [12544, 1], 1, "Out of Combat - Cast 'Frost Armor'")
smart(1, 0, [0, 0, 2400, 3800], 11, [20793, 64], 2, "In Combat CMC - Cast 'Fireball'")
smart(2, 2, [0, 15], 25, [1], 0, 'Between 0-15% Health - Flee For Assist (No Repeat)', flags=1)
where = json.loads((H / 'places.json').read_text())
def spawn(guid, entry, x, y, z, o, wander=0, time=300, equip=1, map=1, stand=0):
    if stand: own['creature_addon'].append(dict(guid=guid, path_id=0, mount=0, bytes1=stand, bytes2=1, emote=0, visibilityDistanceType=0, auras=''))
    own['creature'].append(dict(guid=guid, id=entry, map=map, zoneId=0, areaId=0, spawnMask=1, phaseMask=1, equipment_id=equip, position_x=x, position_y=y, position_z=z, orientation=o, spawntimesecs=time, wander_distance=wander, currentwaypoint=0, curhealth=1, curmana=0,
        MovementType=1 if wander else 0, npcflag=0, unit_flags=0, dynamicflags=0, ScriptName='', VerifiedBuild=0, CreateObject=0, Comment='Drums of War'))
spawn(9800100, 9800010, *where['geomancer'], wander=3)
# the dead Razormane: some of Blizzard's places, spread over all their camps, never two close together
KIND = {3111: ('Razormane Quilboar', 1218, 1901, 0, 0), 3112: ('Razormane Scout', 1252, 5281, 0, 5856), 3113: ('Razormane Dustrunner', 6088, 1904, 0, 0), 3114: ('Razormane Battleguard', 1964, 5287, 0, 0)}
for i, (k, (name, look, *items)) in enumerate(KIND.items()):
    e = 9800021 + i; creature(e, name, (look,), minlevel=7 + i, maxlevel=7 + i, faction=109, unit_flags=768 | 2, dynamicflags=32, flags_extra=2, ScriptName='drums_fallen'); holds(e, *items)
    own['creature_template_addon'].append(dict(entry=e, path_id=0, mount=0, bytes1=0, bytes2=1, emote=0, visibilityDistanceType=0, auras='29266'))
living = ask('razormane', 'select guid, id, position_x x, position_y y, position_z z from creature where map=1 and id in (3111,3112,3113,3114) order by guid')
fallen = []
for r in sorted(living, key=lambda r: (int(r['guid']) * 7919) % 1009):
    x, y, z = (float(r[c]) for c in 'xyz')
    if all(math.hypot(x - a[1], y - a[2]) > 13 for a in fallen): fallen.append((int(r['id']), x, y, z, round((int(r['guid']) * 2.399963) % 6.283, 3)))
fallen = fallen[:30]
for i, (k, x, y, z, o) in enumerate(fallen): spawn(9800201 + i, 9800021 + list(KIND).index(k), x, y, z, o, time=60)

# ---------------------------------------------------------------- the people of the Barrens and Ashenvale
LOOKS = {k: tuple(int(r['CreatureDisplayID']) for r in ask(f'look{k}', f'select CreatureDisplayID from creature_template_model where CreatureID={k} order by Idx')) for k in (3216, 4664, 4668, 4705)}
HOLDS = {k: tuple(int(r[c]) for r in ask(f'hold{k}', f'select ItemID1, ItemID2, ItemID3 from creature_equip_template where CreatureID={k} and ID=1') for c in ('ItemID1', 'ItemID2', 'ItemID3')) or (0,) for k in (3216, 4664, 4668, 4705)}
NEERU_LOOK, NEERU_HOLDS = LOOKS[3216][0], HOLDS[3216]
creature(9800030, 'Bristleback quilboar', (11686,), unit_flags=33554432 | 768, flags_extra=128)                       # stands for all four kinds in Consumed by Hatred
creature(9800065, 'Monument to Grom Hellscream', (11686,), unit_flags=33554432 | 768, flags_extra=128); creature(9800066, 'Dorgun', (11686,), unit_flags=33554432 | 768, flags_extra=128)
creature(9800040, 'Tonga Runetotem', (3914,), minlevel=22, maxlevel=22, faction=85, npcflag=2, HealthModifier=3, ScriptName='drums_comrade'); holds(9800040, 12328)
creature(9800041, 'Mankrik', (3855,), minlevel=20, maxlevel=20, faction=85, npcflag=2, HealthModifier=3, ScriptName='drums_comrade'); holds(9800041, 11019, 2052)
creature(9800042, 'Mankrik', (3855,), minlevel=20, maxlevel=20, faction=29, npcflag=2, unit_flags=512, flags_extra=2, ScriptName='drums_people'); holds(9800042, 11019, 2052)
creature(9800043, 'Mankrik', (3855,), minlevel=27, maxlevel=27, faction=85, npcflag=2, HealthModifier=4, DamageModifier=1.2, ScriptName='drums_comrade'); holds(9800043, 11019, 2052)
creature(9800050, 'Freewind Brave', (7115, 10152), minlevel=30, maxlevel=30, faction=85, HealthModifier=2); holds(9800050, 12754)
creature(9800060, 'Morgash', (4699,), minlevel=30, maxlevel=30, faction=35, npcflag=2, unit_flags=768, flags_extra=2, ScriptName='drums_people'); holds(9800060, 5303)
creature(9800061, 'Dorgun', (15651,), subname='Warsong Laborer', gossip_menu_id=9800011, minlevel=26, maxlevel=26, faction=29, npcflag=1, unit_flags=768, flags_extra=2, ScriptName='drums_people'); holds(9800061, 19014)
creature(9800062, 'Dorgun', (15651,), subname='Warsong Laborer', minlevel=26, maxlevel=26, faction=29, unit_flags=768, flags_extra=2); holds(9800062, 19014)
creature(9800063, 'Warsong Peon', (11857, 11858, 11859, 11860), minlevel=26, maxlevel=26, faction=29, unit_flags=768, flags_extra=2); holds(9800063, 19014)
creature(9800064, 'Orgrimmar Scout', (4602,), gossip_menu_id=9800014, minlevel=30, maxlevel=30, faction=35, npcflag=1, unit_flags=768, flags_extra=2, ScriptName='drums_people')
creature(9800068, "Kor'kron Elite", (14360,), minlevel=62, maxlevel=62, faction=85, unit_flags=768, flags_extra=2, ScriptName='drums_people'); holds(9800068, 5289)
creature(9800069, 'Sentinel Huntress', (4841, 4842, 4843, 4844), minlevel=20, maxlevel=20, faction=1514, lootid=12856, pickpocketloot=0, mingold=40, maxgold=120, HealthModifier=1.1, ScriptName='drums_sentinel'); holds(9800069, 5598)
addon = lambda e, **c: own['creature_template_addon'].append({**dict(entry=e, path_id=0, mount=0, bytes1=0, bytes2=1, emote=0, visibilityDistanceType=0, auras=''), **c})
addon(9800042, emote=333); addon(9800061, emote=234); addon(9800064, bytes1=7)
spawn(9800301, 9800042, -2388.166, -1894.9537, 95.92879, 2.2782772); spawn(9800302, 9800050, -4598.205, -1833.4144, 86.109314, 5.5959425); spawn(9800303, 9800050, -4605.788, -1838.738, 86.10633, 6.000409)
spawn(9800304, 9800060, 2594.8833, -3238.9312, 141.05469, 5.096274); spawn(9800305, 9800061, 2408.5723, -3296.2017, 101.7332, 0.7530259); spawn(9800306, 9800064, 1506.5428, -2830.117, 112.841576, 0.4215603)
spawn(9800307, 9800068, 1920.6519, -4138.0894, 40.561478, 1.630745)
# the dead of Kreenig's camp
CAMP = {3265: ('Razormane Hunter', 6094, 1905), 3266: ('Razormane Defender', 1253, 1904), 3267: ('Razormane Water Seeker', 1964, 2827), 3268: ('Razormane Thornweaver', 6096, 1905), 3269: ('Razormane Geomancer', 6093, 1906), 3271: ('Razormane Mystic', 4643, 1907), 3438: ('Kreenig Snarlsnout', 6115)}
for i, (k, (name, look, *items)) in enumerate(CAMP.items()):
    e = 9800071 + i; creature(e, name, (look,), minlevel=12, maxlevel=12, faction=109, unit_flags=768 | 2, dynamicflags=32, flags_extra=2, ScriptName='drums_fallen'); addon(e, auras='29266')
    if items: holds(e, *items)
living = ask('kreenig', 'select guid, id, position_x x, position_y y, position_z z from creature where map=1 and id in (3265,3266,3267,3268,3269,3271,3438) order by guid'); dead = []
for r in sorted(living, key=lambda r: (int(r['id']) != 3438, (int(r['guid']) * 7919) % 1009)):
    x, y, z = (float(r[c]) for c in 'xyz')
    if len(dead) < 34 and all(math.hypot(x - a[1], y - a[2]) > 13 for a in dead): dead.append((int(r['id']), x, y, z, round((int(r['guid']) * 2.399963) % 6.283, 3)))
for i, (k, x, y, z, o) in enumerate(dead): spawn(9800401 + i, 9800071 + list(CAMP).index(k), x, y, z, o, time=60)

# ---------------------------------------------------------------- Desolace and Razorfen Downs
creature(9800044, 'Mankrik', (3855,), minlevel=36, maxlevel=36, faction=85, npcflag=2, HealthModifier=4, DamageModifier=1.2, ScriptName='drums_comrade'); holds(9800044, 11019, 2052)
creature(9800045, 'Mankrik', (3855,), minlevel=20, maxlevel=20, faction=29, unit_flags=768, flags_extra=2, ScriptName='drums_people'); holds(9800045, 11019, 2052)
creature(9800080, 'Morgash', (4699,), gossip_menu_id=9800021, minlevel=33, maxlevel=33, faction=35, npcflag=1, unit_flags=768, flags_extra=2, ScriptName='drums_people'); holds(9800080, 5303)
creature(9800081, 'Morgash', (11686,), unit_flags=33554432 | 768, flags_extra=128)
creature(9800082, 'Neeru Fireblade', (NEERU_LOOK,), gossip_menu_id=9800025, minlevel=40, maxlevel=40, faction=35, npcflag=1, unit_class=8, unit_flags=768, HealthModifier=3.2, ManaModifier=3, DamageModifier=1.3, lootid=9800082, mingold=6200, maxgold=8900, ScriptName='drums_neeru'); holds(9800082, *NEERU_HOLDS)
creature(9800083, 'Burning Blade Invoker', LOOKS[4705], minlevel=39, maxlevel=39, faction=35, unit_class=8, unit_flags=768, HealthModifier=0.5, lootid=4705, mingold=60, maxgold=180, ScriptName='drums_neeru'); holds(9800083, *HOLDS[4705])
creature(9800084, 'Burning Blade Guide', LOOKS[4664][:1], minlevel=33, maxlevel=33, faction=35, unit_flags=768, flags_extra=2); holds(9800084, *HOLDS[4664])
creature(9800085, 'Young Orc', (15650, 15651, 15652, 15653), minlevel=18, maxlevel=20, faction=35, unit_flags=768, flags_extra=2)
spawn(9800308, 9800080, -345.9844, 1747.5881, 139.51993, 1.536226); spawn(9800309, 9800082, -1847.7743, 593.04364, 157.53058, 0.5073459, time=120)
spawn(9800310, 9800083, -1847.7261, 598.5368, 157.47974, 0.23245646, time=120); spawn(9800311, 9800083, -1842.4081, 589.5288, 157.48169, 0.9589479, time=120)
spawn(9800312, 9800045, -1787.19, -2375.77, 91.7681, 2.77507)
RAVINE = {4668: 'Burning Blade Summoner', 4705: 'Burning Blade Invoker'}
for i, (k, name) in enumerate(RAVINE.items()):
    e = 9800091 + i; creature(e, name, LOOKS[k][:1], minlevel=39, maxlevel=39, faction=554, unit_flags=768 | 2, dynamicflags=32, flags_extra=2, ScriptName='drums_fallen'); addon(e, auras='29266'); holds(e, *HOLDS[k])
lying = []
for r in ask('ravine', 'select guid, id, position_x x, position_y y, position_z z from creature where map=1 and id in (4668,4705) and position_x between -2030 and -1780 and position_y between 480 and 720 order by guid'):
    x, y, z = (float(r[c]) for c in 'xyz')
    if all(math.dist((x, y, z), a[1:4]) > 11 for a in lying): lying.append((int(r['id']), x, y, z, round((int(r['guid']) * 2.399963) % 6.283, 3)))
for i, (k, x, y, z, o) in enumerate(lying): spawn(9800501 + i, 9800091 + list(RAVINE).index(k), x, y, z, o, time=60)

# ---------------------------------------------------------------- Stonard, the road into Deadwind Pass, and Kargath
STONARD = {k: tuple(int(r['CreatureDisplayID']) for r in ask(f'look{k}', f'select CreatureDisplayID from creature_template_model where CreatureID={k} order by Idx')) for k in (861, 864)}
soldier = dict(faction=29, unit_flags=768, flags_extra=2)
creature(9800101, 'Dorgun', (15651,), subname='Stonard', gossip_menu_id=9800031, minlevel=43, maxlevel=43, faction=29, npcflag=3, unit_flags=768, flags_extra=2, ScriptName='drums_people'); holds(9800101, 1904)
creature(9800102, 'Dorgun', (15651,), minlevel=43, maxlevel=43, faction=85, npcflag=2, HealthModifier=3, ScriptName='drums_comrade'); holds(9800102, 1904)
creature(9800103, 'Hargul', (4703,), minlevel=45, maxlevel=45, faction=35, npcflag=2, unit_flags=768, flags_extra=2, ScriptName='drums_people'); holds(9800103, 5287)
creature(9800104, 'Hargul', (4703,), minlevel=45, maxlevel=45, faction=35, unit_flags=768, HealthModifier=2, DamageModifier=1.15, mingold=900, maxgold=1500, ScriptName='drums_turncoat'); holds(9800104, 5287)
creature(9800105, 'Dorgun', (15651,), gossip_menu_id=9800032, minlevel=43, maxlevel=43, npcflag=1, ScriptName='drums_people', **{**soldier, 'faction': 35}); holds(9800105, 1904)
creature(9800106, 'Stonard Orc', STONARD[864], minlevel=42, maxlevel=44, ScriptName='drums_people', **{**soldier, 'faction': 35}); holds(9800106, 1904, 2081)
creature(9800111, 'Stonard Orc', STONARD[864], minlevel=42, maxlevel=44, **soldier); holds(9800111, 1904)
creature(9800112, 'Kargath Scout', STONARD[861][:1], minlevel=45, maxlevel=45, **{**soldier, 'faction': 35}); holds(9800112, 2023)
creature(9800113, 'Urgok', (14362,), minlevel=51, maxlevel=51, faction=35, unit_flags=768, HealthModifier=1.8, DamageModifier=1.15, mingold=1200, maxgold=2000, ScriptName='drums_turncoat'); holds(9800113, 10611)
creature(9800114, 'Greth', (9281,), subname='Stable Master', minlevel=51, maxlevel=51, faction=85, npcflag=2, HealthModifier=3, ScriptName='drums_comrade'); holds(9800114, 1904)
for e in (9800115, 9800116): creature(e, "Urgok's Wolf", (2328,), minlevel=50, maxlevel=50, faction=35, unit_flags=768, type=1, flags_extra=2, ScriptName='drums_people')
for e, n in ((9800107, 'Dorgun'), (9800108, 'Stonard Scout'), (9800109, 'Stonard Explorer'), (9800110, "Tok'Kar"), (9800117, 'Initiate Amakkar'), (9800118, "Razal'blade"), (9800119, 'Dispatch Commander Ruag')): creature(e, n, (11686,), unit_flags=33554432 | 768, flags_extra=128)
spawn(9800601, 9800101, -10490.258, -3248.7751, 21.034311, 3.8082247, map=0); spawn(9800602, 9800103, -10402.693, -2623.4104, 35.811882, 0.96507764, map=0, stand=1)
spawn(9800603, 9800104, -10437.539, -2368.813, 70.32291, 3.8357093, map=0, stand=8, time=120); spawn(9800604, 9800105, -10433.776, -2367.5874, 70.933044, 3.7885854, map=0, time=60)
spawn(9800605, 9800106, -10435.949, -2361.8655, 72.16832, 4.21663, map=0, time=60); spawn(9800606, 9800106, -10434.547, -2355.5288, 73.48381, 4.6564517, map=0, time=60, stand=1); spawn(9800607, 9800106, -10436.978, -2356.2505, 73.12967, 5.284765, map=0, time=60, stand=1)
spawn(9800608, 9800113, -6657.008, -2261.3909, 262.78424, 5.2187943, map=0, time=120); spawn(9800609, 9800115, -6681.3, -2169.0, 244.2, 4.6, map=0); spawn(9800610, 9800116, -6681.3, -2169.0, 244.2, 4.6, map=0, stand=3)

# ---------------------------------------------------------------- the Burning Steppes
STEPPES = {k: tuple(int(r['CreatureDisplayID']) for r in ask(f'look{k}', f'select CreatureDisplayID from creature_template_model where CreatureID={k} order by Idx')) for k in (9043, 9201, 9267, 9583)}
fireside = dict(faction=35, npcflag=1, unit_flags=768, flags_extra=2, ScriptName='drums_fireside')
creature(9800121, 'Sergeant Burzul', STEPPES[9583][:1], gossip_menu_id=9800061, minlevel=59, maxlevel=59, **{**fireside, 'npcflag': 3}); holds(9800121, 12290, 10611)
creature(9800122, 'Blackrock Soldier', STEPPES[9043][:2], gossip_menu_id=9800061, minlevel=55, maxlevel=56, **fireside); holds(9800122, 1909)
creature(9800123, 'Spirestone Ogre', STEPPES[9201][:1], gossip_menu_id=9800061, minlevel=55, maxlevel=55, **fireside)
creature(9800124, 'Smolderthorn Troll', STEPPES[9267][2:3], gossip_menu_id=9800061, minlevel=55, maxlevel=55, **fireside); holds(9800124, 12294)
creature(9800125, 'Dorgun', (15651,), subname='Blackrock Stronghold', gossip_menu_id=9800061, minlevel=56, maxlevel=56, **{**fireside, 'npcflag': 3}); holds(9800125, 1904)
creature(9800126, 'Dorgun', (15651,), minlevel=56, maxlevel=56, faction=85, npcflag=2, HealthModifier=3, ScriptName='drums_comrade'); holds(9800126, 1904)
creature(9800127, 'Morgash', (4699,), minlevel=57, maxlevel=57, faction=35, unit_flags=768, HealthModifier=2.2, DamageModifier=1.15, lootid=9800127, mingold=2200, maxgold=3600, ScriptName='drums_morgash'); holds(9800127, 5303)
# the one in the sky: one of the black drakes that Blizzard lets fly, a good deal larger
creature(9800128, 'Umbrion', (6378,), minlevel=63, maxlevel=63, faction=103, rank=3, type=2, HealthModifier=400, flags_extra=2 | 64, ScriptName='drums_wings'); own['creature_template_model'][-1]['DisplayScale'] = 1.6
creature(9800129, 'Burning Ground', (11686,), unit_flags=33554432 | 768, type=10, flags_extra=128)
for i, (e, *at) in enumerate(((9800121, -7761.9614, -1518.7863, 131.93196, 5.6340036), (9800122, -7753.9385, -1515.6361, 131.93196, 4.4127164), (9800123, -7764.6914, -1530.9084, 131.93196, 0.08908746), (9800122, -7758.88, -1533.328, 131.93196, 2.280349), (9800124, -7759.9663, -1527.1998, 131.93196, 0.8352158),
        (9800125, -7699.328, -1536.0231, 131.85997, 5.5593753), (9800122, -7691.707, -1536.1993, 131.60703, 4.1967187), (9800122, -7691.5137, -1546.5378, 131.98132, 2.0290232), (9800122, -7703.457, -1544.4429, 131.9147, 0.9216113), (9800122, -7706.5923, -1559.5366, 131.75945, 0.68599176))):
    spawn(9800701 + i, e, *at, map=0)
spawn(9800711, 9800127, -7691.83, -1441.8079, 140.93619, 4.9973112, map=0, time=60)

# ---------------------------------------------------------------- Blackrock, and Stonard afterward
band = dict(faction=85, HealthModifier=4, ScriptName='drums_warband')
creature(9800131, 'Dorgun', (15651,), minlevel=57, maxlevel=57, faction=85, HealthModifier=4, DamageModifier=1.2, ScriptName='drums_comrade'); holds(9800131, 1904)
creature(9800132, 'Dorgun', (15651,), subname='Bloodaxe Captain', gossip_menu_id=9800111, minlevel=59, maxlevel=59, faction=35, npcflag=1, rank=1, unit_flags=768, HealthModifier=10, DamageModifier=3.5, lootid=9800132, mingold=9000, maxgold=14000, ScriptName='drums_dorgun'); holds(9800132, 1904)
creature(9800133, 'Blackrock Soldier', STEPPES[9043][:2], minlevel=56, maxlevel=57, faction=35, unit_flags=768, flags_extra=2, ScriptName='drums_people'); holds(9800133, 1909)
creature(9800134, 'Mankrik', (3855,), minlevel=58, maxlevel=60, DamageModifier=1.2, **band); holds(9800134, 11019, 2052)
creature(9800135, 'Tonga Runetotem', (3914,), minlevel=58, maxlevel=60, unit_class=2, **band); holds(9800135, 12328)
creature(9800136, "Thal'trak Proudtusk", (8335,), minlevel=58, maxlevel=60, DamageModifier=1.25, **band); holds(9800136, 5303)
creature(9800137, 'Quinn Yorick', (3541,), minlevel=58, maxlevel=60, DamageModifier=1.2, BaseAttackTime=1500, **{**band, 'HealthModifier': 3.2}); holds(9800137, 2184, 2184)
creature(9800138, 'Mirveda', (15930,), minlevel=58, maxlevel=60, unit_class=8, **{**band, 'HealthModifier': 3}); holds(9800138, 12328)
creature(9800139, 'Stonard Orc', STONARD[864], gossip_menu_id=9800115, minlevel=43, maxlevel=44, npcflag=1, ScriptName='drums_people', **soldier); holds(9800139, 1904)
creature(9800140, 'Young Grunt', (15652,), minlevel=40, maxlevel=40, ScriptName='drums_people', **soldier)
creature(9800141, 'Young Grunt', (15652,), gossip_menu_id=9800117, minlevel=40, maxlevel=40, npcflag=1, ScriptName='drums_people', **soldier); holds(9800141, 1904)
spawn(9800721, 9800132, -53.0246, -419.1841, 77.75311, 1.5703402, map=229, time=120)
for i, at in enumerate(((-52.863194, -433.56586, 78.28548, 1.5232162), (-56.403687, -428.0837, 77.74842, 1.5507052), (-48.775227, -428.23697, 77.74888, 1.5507052))): spawn(9800722 + i, 9800133, *at, map=229, time=120)
spawn(9800731, 9800139, *(float(x) for x in ask('post34152', 'select position_x, position_y, position_z, orientation from creature where guid=34152')[0].values()), map=0); spawn(9800732, 9800139, *(float(x) for x in ask('post34155', 'select position_x, position_y, position_z, orientation from creature where guid=34155')[0].values()), map=0)
spawn(9800733, 9800140, -10465.021, -3323.5808, 39.852608, 1.558558, map=0); spawn(9800734, 9800141, -10465.021, -3323.5808, 39.852608, 1.558558, map=0)

# ---------------------------------------------------------------- the camp of the Crossroads, the centaurs, the harpies, the dragon in Dustwallow
creature(9800046, 'Mankrik', (3855,), gossip_menu_id=2861, minlevel=15, maxlevel=15, faction=29, npcflag=3, unit_flags=512, flags_extra=2, ScriptName='drums_people'); holds(9800046, 11019, 2052)
for e, n in ((9800145, 'Coyote Thieves'), (9800146, 'Broken Alliances'), (9800147, 'KILL ON SIGHT: Dark Iron Dwarves'), (9800148, 'KILL ON SIGHT: High Ranking Dark Iron Officials'), (9800149, "Commander Gor'shak"), (9800150, 'The Shadowforge Key')): creature(e, n, (11686,), unit_flags=33554432 | 768, flags_extra=128)
creature(9800151, 'Kanati Greycloud', (10057,), gossip_menu_id=9800121, minlevel=30, maxlevel=30, faction=35, npcflag=1, unit_flags=768, flags_extra=2, ScriptName='drums_people'); holds(9800151, 12290, 12456)
creature(9800152, 'Kanati Greycloud', (10057,), minlevel=27, maxlevel=32, faction=85, HealthModifier=4, DamageModifier=1.2, ScriptName='drums_comrade'); holds(9800152, 12290, 12456)
creature(9800153, 'Khan Zhurak', (9441,), subname='Khan of the Galak', minlevel=31, maxlevel=31, faction=131, HealthModifier=2.6, DamageModifier=1.25, lootid=4095, pickpocketloot=4095, mingold=400, maxgold=900, ScriptName='drums_khan'); holds(9800153, 5289)
creature(9800154, 'Cliffwatcher Longhorn', (9899,), gossip_menu_id=9800122, minlevel=55, maxlevel=55, faction=35, npcflag=1, unit_flags=768, flags_extra=2, ScriptName='drums_people'); holds(9800154, 11542)
creature(9800155, 'Nataka Longhorn', (11469,), minlevel=42, maxlevel=42, faction=85, HealthModifier=5, DamageModifier=1.1, unit_flags=0, ScriptName='drums_brother'); holds(9800155, 10612)
creature(9800156, 'Cliffwatcher Longhorn', (9899,), minlevel=45, maxlevel=45, faction=85, HealthModifier=5, DamageModifier=1.1, ScriptName='drums_brother'); holds(9800156, 11542)
creature(9800157, 'Maraudine War Horn', (11686,), unit_flags=33554432 | 768, type=10, flags_extra=128, ScriptName='drums_horn')
creature(9800161, 'Darsok Swiftdagger', (3849,), minlevel=26, maxlevel=26, faction=35, npcflag=2, unit_flags=768, flags_extra=2, ScriptName='drums_people'); holds(9800161, 2711)
creature(9800162, 'Darsok Swiftdagger', (3849,), minlevel=24, maxlevel=29, faction=85, HealthModifier=4, DamageModifier=1.2, ScriptName='drums_comrade'); holds(9800162, 2711)
creature(9800163, 'Sister Riven', (10875,), minlevel=28, maxlevel=28, faction=514, unit_class=2, HealthModifier=3.2, DamageModifier=1.35, lootid=5930, mingold=300, maxgold=700, ScriptName='drums_riven')
creature(9800164, 'Mankrik', (3855,), gossip_menu_id=9800123, minlevel=60, maxlevel=60, faction=35, npcflag=1, unit_flags=768, flags_extra=2, ScriptName='drums_people'); holds(9800164, 11019, 2052)
creature(9800165, 'Mankrik', (3855,), minlevel=60, maxlevel=60, faction=85, HealthModifier=12, DamageModifier=3.2, ScriptName='drums_comrade'); holds(9800165, 11019, 2052)
spawn(9800801, 9800151, -5049.6274, -2354.2847, -53.215042, 2.6081464); spawn(9800802, 9800153, -4930.6016, -2317.6438, -69.38646, 1.6617336, time=180)
spawn(9800803, 9800154, -1190.218, 1729.6233, 96.4994, 5.363314); spawn(9800804, 9800155, -1138.1324, 2883.1628, 199.88426, 2.5727944); spawn(9800805, 9800156, -1142.9368, 2900.7717, 199.3874, 4.0297146)
spawn(9800806, 9800161, 927.083, 935.119, 105.33854, 0.1993284); spawn(9800807, 9800164, -5015.1924, -3846.2231, 45.747417, 0.39724088)
VALE = {4022: 'Bloodfury Harpy', 4023: 'Bloodfury Roguefeather', 4024: 'Bloodfury Slayer', 4025: 'Bloodfury Ambusher', 4026: 'Bloodfury Windcaller', 4027: 'Bloodfury Storm Witch'}
for i, (k, name) in enumerate(VALE.items()):
    e = 9800171 + i; creature(e, name, tuple(int(r['CreatureDisplayID']) for r in ask(f'look{k}', f'select CreatureDisplayID from creature_template_model where CreatureID={k} order by Idx'))[:1], minlevel=25, maxlevel=25, faction=514, unit_flags=768 | 2, dynamicflags=32, flags_extra=2, ScriptName='drums_fallen'); addon(e, auras='29266')
nest = []
for r in sorted(ask('vale', 'select guid, id, position_x x, position_y y, position_z z from creature where map=1 and id in (4022,4023,4024,4025,4026,4027) order by guid'), key=lambda r: (int(r['guid']) * 7919) % 1009):
    x, y, z = (float(r[c]) for c in 'xyz')
    if len(nest) < 26 and all(math.hypot(x - a[1], y - a[2]) > 22 for a in nest): nest.append((int(r['id']), x, y, z, round((int(r['guid']) * 2.399963) % 6.283, 3)))
for i, (k, x, y, z, o) in enumerate(nest): spawn(9800821 + i, 9800171 + list(VALE).index(k), x, y, z, o, time=60)

# ---------------------------------------------------------------- the quests
def hull(p):
    p = sorted(set(p))
    def half(p):
        h = []
        for a in p:
            while len(h) > 1 and (h[-1][0] - h[-2][0]) * (a[1] - h[-2][1]) - (h[-1][1] - h[-2][1]) * (a[0] - h[-2][0]) <= 0: h.pop()
            h.append(a)
        return h
    h = half(p)[:-1] + half(p[::-1])[:-1] if len(p) > 2 else p
    while len(h) > 12: h.pop(min(range(len(h)), key=lambda i: math.dist(h[i], h[i - 1])))
    return h
def places(name, ids, box=None, map=1): return hull([(float(r['x']), float(r['y'])) for r in ask(name, f"select position_x x, position_y y from creature where map={map} and id in ({','.join(str(i) for i in ids)})" + (f' and position_x between {box[0]} and {box[1]} and position_y between {box[2]} and {box[3]}' if box else ''))])
def markers(k, *marks, map=1):
    for i, (idx, zone, pts) in enumerate(marks):
        own['quest_poi'].append(dict(QuestID=k, id=i, ObjectiveIndex=idx, MapID=1 if zone in (11, 43, 101, 321, 4, 61, 81, 362, 141) else map, WorldMapAreaId=zone, Floor=0, Priority=0, Flags=3 if idx == -1 else 1, VerifiedBuild=0))
        for j, (x, y) in enumerate(pts): own['quest_poi_points'].append(dict(QuestID=k, Idx1=i, Idx2=j, X=round(x), Y=round(y), VerifiedBuild=0))
XP = {}; BLANK = dict(StartItem=0, RewardMoney=0, Flags=8, RewardSpell=0, RewardDisplaySpell=0, RewardFactionID1=76, RewardFactionValue1=5, AllowableRaces=690, QuestCompletionLog='', RewardNextQuest=0)
for i in (1, 2, 3): BLANK |= {f'RewardChoiceItemID{i}': 0, f'RewardChoiceItemQuantity{i}': 0}
for i in (1, 2, 3, 4): BLANK |= {f'RequiredNpcOrGo{i}': 0, f'RequiredNpcOrGoCount{i}': 0, f'ObjectiveText{i}': ''}
for i in (1, 2): BLANK |= {f'RequiredItemId{i}': 0, f'RequiredItemCount{i}': 0}
def quest(k, title, level, low, zone, giver, taker, xp, after=0, money=0, choice=(), kills=(), items=(), log='', provided=0, **c):
    n = Q[str(k)]; d = dict(ID=k, QuestType=2, QuestLevel=level, MinLevel=low, QuestSortID=zone, RewardXPDifficulty=5, **BLANK, LogTitle=title, LogDescription=n['objective'], QuestDescription=text(n['offer']), AreaDescription='', VerifiedBuild=0)
    for i, x in enumerate(choice, 1): d |= {f'RewardChoiceItemID{i}': x, f'RewardChoiceItemQuantity{i}': 1}
    for i, x in enumerate(kills, 1): d |= {f'RequiredNpcOrGo{i}': x[0], f'RequiredNpcOrGoCount{i}': x[1], f'ObjectiveText{i}': x[2] if len(x) > 2 else ''}
    for i, x in enumerate(items, 1): d |= {f'RequiredItemId{i}': x[0], f'RequiredItemCount{i}': x[1]}
    d |= dict(RewardMoney=money, StartItem=provided, QuestCompletionLog=log or n['objective']) | c; own['quest_template'].append(d); XP[k] = xp
    own['quest_template_addon'].append(dict(ID=k, PrevQuestID=after, ProvidedItemCount=1 if provided else 0))
    own['quest_details'].append(dict(ID=k, **gestures(n['offer']), VerifiedBuild=0)); own['quest_offer_reward'].append(dict(ID=k, **gestures(n['reward']), RewardText=text(n['reward']), VerifiedBuild=0))
    if 'progress' in n: own['quest_request_items'].append(dict(ID=k, EmoteOnComplete=1, EmoteOnIncomplete=n['progress'][0][0], CompletionText=text(n['progress']), VerifiedBuild=0))
    own['creature_queststarter'].append(dict(id=giver, quest=k)); own['creature_questender'].append(dict(id=taker, quest=k))
LETTER, IRON, BLADE, LIST, REPORT, PLANS, INSIGNIA = 3504, 807, 3109, 3677, 3519, 23798, 14544
THRALL, KADRAK, VALUSHA, KARGAL, LOGMAR, TATTERNACK, MANGLETOOTH = 4949, 8582, 17355, 3337, 5911, 3433, 3430
BRISTLE = (3258, 3260, 3261, 3263); KRAUL = [(-4465, -1666)]; TAURAJO = [(-2390, -1895)]; WARCHIEF = [(1920, -4124)]; TOWER = [(1246, -2253)]
quest(NEW, 'Missing Recruits', 13, 9, 17, KARGAL, KARGAL, 1000, 924, 600, (3489, 4246, 4310), ((3379, 12), (3380, 8)), ((LETTER, 5),), 'Return to Kargal Battlescar at Far Watch Post in The Barrens.')
area = places('peak', (3379, 3380), (280, 420, -2300, -2050)); markers(NEW, (0, 11, area), (1, 11, area), (4, 11, area), (-1, 11, [(303, -3686)]))
quest(130002, 'The Warchief Calls', 20, 20, 331, THRALL, KADRAK, 700, 5730, 1000, provided=INSIGNIA, Flags=0); markers(130002, (-1, 11, TOWER))
quest(130003, 'A New Lieutenant', 22, 19, 331, KADRAK, 9800060, 950, 130002, 1200, Flags=0); markers(130003, (-1, 43, [(2595, -3239)]))
quest(130004, 'No More Recruits', 24, 20, 331, 9800060, KADRAK, 2700, 130003, 1500, (7027, 4252, 3484), ((9800066, 1, 'Speak with Dorgun'),), ((LIST, 1),), "Return to Kadrak at The Mor'shan Rampart in The Barrens.", LIST, Flags=0); markers(130004, (0, 43, [(2409, -3296)]), (-1, 11, TOWER))
quest(130005, 'The Second Scout', 30, 27, 331, VALUSHA, VALUSHA, 3800, 0, 4000, (), ((9800064, 1, "Search the scout's body"),), ((REPORT, 1),), 'Return to Valusha at Splintertree Post in Ashenvale.'); markers(130005, (0, 43, [(1507, -2830)]), (-1, 43, [(2352, -2523)]))
quest(130006, "Hellscream's Stone", 32, 27, 331, VALUSHA, THRALL, 4500, 9536, 5000, (7915, 7374, 7058), ((9800065, 1, 'Read the monument to Grom Hellscream'),), ((PLANS, 1), (REPORT, 1)), 'Speak with Thrall in Orgrimmar.', PLANS, Flags=0); markers(130006, (0, 43, [(1633, -3075)]), (-1, 321, WARCHIEF))
quest(130007, 'Into the Kraul', 27, 22, 17, 9800042, 9800043, 3600, 0, 3000, (7914, 4255, 7050), ((4421, 1),), (), 'Speak with Mankrik in Razorfen Kraul.', QuestInfoID=81); markers(130007, (0, 11, KRAUL), (-1, 11, KRAUL))
quest(130011, 'The Road South', 23, 18, 17, LOGMAR, LOGMAR, 2250, 0, 900, (3482, 4251, 4318), ((3458, 8), (3459, 8)), (), 'Return to Grunt Logmar at Camp Taurajo in The Barrens.')
for q in own['quest_template']: q.setdefault('QuestInfoID', 0)
markers(130011, (0, 11, places('seers', (3458,))), (1, 11, places('warfrenzies', (3459,))), (-1, 11, TAURAJO))
quest(130012, 'The Voices of the Dead', 27, 22, 17, MANGLETOOTH, MANGLETOOTH, 3300, 0, 0, (), ((4428, 1), (4424, 1)), (), 'Return to Mangletooth at Camp Taurajo in The Barrens.', QuestInfoID=81, RewardSpell=16612, RewardDisplaySpell=16612); markers(130012, (0, 11, KRAUL), (1, 11, KRAUL), (-1, 11, TAURAJO))
quest(130013, "Agamaggan's Children", 27, 22, 17, MANGLETOOTH, MANGLETOOTH, 3300, 0, 0, (), ((4422, 1), (4512, 3)), (), 'Return to Mangletooth at Camp Taurajo in The Barrens.', QuestInfoID=81, RewardSpell=16610, RewardDisplaySpell=16610); markers(130013, (0, 11, KRAUL), (1, 11, KRAUL), (-1, 11, TAURAJO))
quest(130014, 'Quilboar Steel', 26, 22, 17, TATTERNACK, TATTERNACK, 3200, 893, 1500, (3849, 3492, 5541), (), ((IRON, 1), (BLADE, 6)), 'Return to Tatternack Steelforge at Camp Taurajo in The Barrens.', QuestInfoID=81); markers(130014, (4, 11, KRAUL), (5, 11, KRAUL), (-1, 11, TAURAJO))
quest(130015, 'Shield Against Shield', 27, 22, 17, LOGMAR, LOGMAR, 3300, 0, 2000, (3840, 4254, 7047), ((4420, 1), (4442, 8), (4623, 8)), (), 'Return to Grunt Logmar at Camp Taurajo in The Barrens.', QuestInfoID=81); markers(130015, (0, 11, KRAUL), (1, 11, KRAUL), (2, 11, KRAUL), (-1, 11, TAURAJO))
PAGES, NOTE, EYE = 3707, 5174, 6852; TAKATA, MAURIN = 5641, 4498; POST = [(-1165, 1877)]; RAVINE_AT = [(-1896, 606)]; DOWNS = [(-4658, -2523)]
quest(130008, 'Among the Blade', 33, 30, 405, MAURIN, MAURIN, 2900, 1435, 3500, (), ((9800081, 1, 'Speak with Morgash'),), (), 'Return to Maurin Bonesplitter at Ghost Walker Post in Desolace.', INSIGNIA, Flags=0); markers(130008, (0, 101, [(-346, 1748)]), (-1, 101, POST))
quest(130009, 'Names in the Ledger', 38, 33, 405, MAURIN, MAURIN, 3900, 130008, 4500, (7963, 8175, 7063), (), ((PAGES, 6),), 'Return to Maurin Bonesplitter at Ghost Walker Post in Desolace.'); markers(130009, (4, 101, places('pages', (4668, 4705), (-2030, -1780, 480, 720))), (-1, 101, POST))
quest(130010, 'The Master of the Blade', 40, 35, 405, TAKATA, TAKATA, 4300, 130009, 6000, (3856, 7943, 10019), ((9800082, 1),), ((NOTE, 1),), 'Return to Takata Steelblade at Ghost Walker Post in Desolace.', INSIGNIA); markers(130010, (0, 101, [(-1848, 593)]), (4, 101, [(-1848, 593)]), (-1, 101, POST))
quest(130016, "The Warchief's Letter", 40, 35, 405, TAKATA, THRALL, 2200, 130010, 3000, (5965, 4327), (), ((NOTE, 1),), '', NOTE, Flags=0); markers(130016, (-1, 321, WARCHIEF))
quest(130021, 'The New Allies', 41, 35, 17, 9800042, 9800044, 4600, 130007, 6000, (7929, 8192, 7064), ((7358, 1),), (), 'Speak with Mankrik in Razorfen Downs.', QuestInfoID=81); markers(130021, (0, 11, DOWNS), (-1, 11, DOWNS))
quest(130022, 'Meat for Glutton', 40, 35, 17, MANGLETOOTH, MANGLETOOTH, 4200, 0, 0, (), ((8567, 1), (7329, 6), (7328, 6)), (), 'Return to Mangletooth at Camp Taurajo in The Barrens.', QuestInfoID=81, RewardSpell=16618, RewardDisplaySpell=16618); markers(130022, (0, 11, DOWNS), (1, 11, DOWNS), (2, 11, DOWNS), (-1, 11, TAURAJO))
quest(130023, 'The Fire That Never Goes Out', 39, 35, 17, TATTERNACK, TATTERNACK, 4000, 130014, 2500, (7942, 3854, 12260), (), ((EYE, 1),), 'Return to Tatternack Steelforge at Camp Taurajo in The Barrens.', QuestInfoID=81); markers(130023, (4, 11, DOWNS), (-1, 11, TAURAJO))
quest(130024, 'In Rank and File', 39, 35, 17, LOGMAR, LOGMAR, 4100, 130015, 3500, (7920, 7391, 4329), ((7345, 1), (7346, 10), (7344, 8)), (), 'Return to Grunt Logmar at Camp Taurajo in The Barrens.', QuestInfoID=81); markers(130024, (0, 11, DOWNS), (1, 11, DOWNS), (2, 11, DOWNS), (-1, 11, TAURAJO))
BONES, WATCH, MARCH = 7135, 6491, 6495; HELGRUM, KARAKUL, NEEKA, GORETOOTH, GRETH = 1442, 6930, 5394, 9077, 10058
TOWN, INN, KARGATH, STABLE = [(-10465, -3318)], [(-10487, -3259)], [(-6675, -2232)], [(-6679, -2170)]; SWAMP, BAD = 38, 17
quest(130031, 'Eyes on Stonard', 40, 35, 8, THRALL, HELGRUM, 2200, 130016, 3000, Flags=0); markers(130031, (-1, SWAMP, TOWN), map=0)
quest(130032, 'Gone in the Night', 41, 36, 8, HELGRUM, HELGRUM, 4400, 0, 5500, (7926, 8192, 10001), ((767, 12), (858, 10)), (), 'Return to Helgrum the Swift at Stonard in Swamp of Sorrows.')
markers(130032, (0, SWAMP, places('jaguars', (767,), map=0)), (1, SWAMP, places('spinners', (858,), map=0)), (-1, SWAMP, TOWN), map=0)
quest(130033, 'Paid in Full', 42, 36, 8, KARAKUL, KARAKUL, 3700, 130032, 5500, (), ((9800108, 1, 'Speak with a Stonard Scout at Splinterspear Junction'), (9800109, 1, 'Speak with the Stonard Explorer north of the Pool of Tears'), (9800110, 1, "Speak with Tok'Kar")), (), 'Return to Innkeeper Karakul at Stonard in Swamp of Sorrows.')
markers(130033, (0, SWAMP, [(-10387, -2645)]), (1, SWAMP, [(-10479, -3604)]), (2, SWAMP, [(-10859, -4088)]), (-1, SWAMP, INN), map=0)
quest(130034, 'A Soldier at Last', 43, 38, 8, 9800101, 9800102, 4600, 130033, 6000, (7941, 7945, 10027), ((922, 8),), (), 'Speak with Dorgun.'); beach = places('crawlers', (922,), (-11070, -10800, -4300, -4050), map=0); markers(130034, (0, SWAMP, beach), (-1, SWAMP, beach), map=0)
quest(130035, 'The Man at Splinterspear', 43, 38, 8, 9800101, 9800103, 2300, 130034, 2500, provided=INSIGNIA, Flags=0); markers(130035, (-1, SWAMP, [(-10403, -2623)]), map=0)
quest(130036, 'The Changed Watch', 44, 38, 8, 9800103, HELGRUM, 2400, 130035, 3000, (), (), ((WATCH, 1),), '', WATCH, Flags=0); markers(130036, (-1, SWAMP, TOWN), map=0)
quest(130037, 'The West Road', 45, 39, 8, HELGRUM, HELGRUM, 5100, 130036, 7500, (7930, 8193, 10024), ((9800104, 1), (9800107, 1, 'Speak with the leader of the deserters')), (), 'Return to Helgrum the Swift at Stonard in Swamp of Sorrows.', Flags=0); markers(130037, (0, SWAMP, [(-10437, -2367)]), (1, SWAMP, [(-10437, -2367)]), (-1, SWAMP, TOWN), map=0)
quest(130038, 'No Blood, No Bodies', 45, 39, 8, HELGRUM, THRALL, 3800, 130037, 5000, (7933, 8197, 10026), Flags=0); markers(130038, (-1, 321, WARCHIEF))
quest(130039, 'The Dispatch Commander', 55, 52, 8, HELGRUM, HELGRUM, 5200, 0, 9500, (12775, 15077, 13858), ((9800119, 1, 'Confront Dispatch Commander Ruag'),), ((MARCH, 1),), 'Speak with Helgrum the Swift.', Flags=0); markers(130039, (0, SWAMP, TOWN), (-1, SWAMP, TOWN), map=0)
quest(130041, 'Safe Passage', 46, 43, 3, NEEKA, NEEKA, 5300, 130038, 7000, (7946, 8203, 8201), (), ((BONES, 8),), 'Return to Neeka Bloodscar at Kargath in the Badlands.'); markers(130041, (4, BAD, places('dustbelcher', (2719, 2720), map=0)), (-1, BAD, KARGATH), map=0)
quest(130042, 'Nobody Talks', 50, 47, 3, GORETOOTH, GORETOOTH, 3200, 130044, 5000, (), ((9800117, 1, 'Speak with Initiate Amakkar'), (9800118, 1, "Speak with Razal'blade")), (), 'Return to Warlord Goretooth at Kargath in the Badlands.')
markers(130042, (0, BAD, [(-6690, -2160)]), (1, BAD, [(-6690, -2160)]), (-1, BAD, KARGATH), map=0)
quest(130043, 'The Man on the Hill', 51, 48, 3, GRETH, 9800114, 5900, 130042, 8500, (12408, 15083, 13856), ((9800113, 1),), (), 'Speak with Greth.', Flags=0); markers(130043, (0, BAD, [(-6657, -2261)]), (-1, BAD, [(-6657, -2261)]), map=0)
ROLL, STEPPE, STRONGHOLD, THAURISSAN = 6492, 29, [(-7762, -1519)], (-7900, -7690, -2350, -1800); LEXLORT, BURZUL, DORGUN_FIRE, DORGUN_RUINS = 9080, 9800121, 9800125, 9800126; FIRE2 = [(-7699, -1536)]
quest(130051, 'A Recruit for Blackrock', 55, 52, 46, LEXLORT, BURZUL, 3300, 130039, 5000, (), (), ((MARCH, 1),), '', MARCH, Flags=0); markers(130051, (-1, STEPPE, STRONGHOLD), map=0)
quest(130052, 'Earning Your Bread', 55, 52, 46, BURZUL, BURZUL, 6600, 130051, 9500, (12409, 15078, 13864), ((7036, 6), (7037, 6), (7038, 4)), (), 'Return to Sergeant Burzul at Blackrock Stronghold in the Burning Steppes.')
markers(130052, *((i, STEPPE, places(f'thaurissan{e}', (e,), map=0)) for i, e in enumerate((7036, 7037, 7038))), (-1, STEPPE, STRONGHOLD), map=0)
quest(130053, 'A Horde Worth Serving', 56, 53, 46, DORGUN_FIRE, DORGUN_RUINS, 6800, 130052, 10000, (12410, 15071, 13863), ((7039, 10),), (), 'Speak with Dorgun.'); reavers = places('reavers', (7039,), map=0); markers(130053, (0, STEPPE, reavers), (-1, STEPPE, reavers), map=0)
quest(130054, 'The Wrong Face', 57, 54, 46, DORGUN_FIRE, LEXLORT, 8300, 130053, 11000, (12779, 15079, 13865), ((9800127, 1),), ((ROLL, 1),), 'Escape to Lexlort in Kargath in the Badlands.', Flags=0); markers(130054, (0, STEPPE, [(-7692, -1442)]), (4, STEPPE, [(-7692, -1442)]), (-1, BAD, KARGATH), map=0)
quest(130055, 'The Muster Roll', 58, 55, 46, GORETOOTH, THRALL, 5400, 130054, 8500, (), (), ((ROLL, 1),), '', ROLL, Flags=0); markers(130055, (-1, 321, WARCHIEF))
AXE, MOUNTAIN = 3128, [(-7524, -1229)]
quest(130061, 'On Opposite Sides', 60, 57, 1583, LEXLORT, LEXLORT, 9900, 130055, 0, (12633, 15051, 14139), ((9800132, 1),), ((AXE, 1),), 'Return to Lexlort at Kargath in the Badlands.', QuestInfoID=81, Flags=0, RewardItem1=AXE, RewardAmount1=1); markers(130061, (0, STEPPE, MOUNTAIN), (4, STEPPE, MOUNTAIN), (-1, BAD, KARGATH), map=0)
quest(130062, "Dorgun's Axe", 60, 57, 8, THRALL, HELGRUM, 6600, 4974, 0, (12784, 12783, 14140), (), ((AXE, 1),), '', Flags=0); markers(130062, (-1, SWAMP, TOWN), map=0)
# the endgame as one chain
quest(130044, 'Two Loudmouths', 48, 45, 3, GORETOOTH, GORETOOTH, 3000, 130041, 5000, (), ((9800145, 1, 'Coyote Thieves, for Neeka'), (9800146, 1, 'Broken Alliances, for Gorn')), (), 'Return to Warlord Goretooth at Kargath in the Badlands.', Flags=0); markers(130044, (0, BAD, KARGATH), (1, BAD, [(-6651, -2135)]), (-1, BAD, KARGATH), map=0)
quest(130045, "Stonard's Seal", 53, 50, 8, GORETOOTH, HELGRUM, 3300, 0, 5500, (), (), ((MARCH, 1),), '', MARCH, Flags=0); markers(130045, (-1, SWAMP, TOWN), map=0)
quest(130056, 'Start at the Bottom', 58, 55, 1584, GORETOOTH, GORETOOTH, 9000, 130055, 12000, (14798, 8300, 8289), ((9800147, 1, 'KILL ON SIGHT: Dark Iron Dwarves'), (9800148, 1, 'KILL ON SIGHT: High Ranking Dark Iron Officials'), (9800149, 1, "Commander Gor'shak found, Thrall told"), (9800150, 1, 'The Shadowforge Key')), (), 'Return to Warlord Goretooth at Kargath in the Badlands.', Flags=0)
markers(130056, (0, STEPPE, MOUNTAIN), (1, STEPPE, MOUNTAIN), (2, STEPPE, MOUNTAIN), (3, STEPPE, MOUNTAIN), (-1, BAD, KARGATH), map=0)
quest(130057, 'The Flying Grunt', 55, 52, 25, 9086, 8888, 2600, 0, 0, Flags=0); markers(130057, (-1, STEPPE, [(-7596, -1115)]), map=0)
# the centaurs
NEEDLES, PEAKS, DESOLACE, BLUFF = 61, 81, 101, 362; FREEWIND, CRAG, WALKER, SPEARS = [(-5455, -2443)], [(-4930, -2318)], [(-1221, 1742)], [(-1150, 2891)]
REGTHAR, ZANGEN, CLIFFWATCHER, NATAKA, CAIRNE, JINZIL, MAGGRAN, DARSOK = 3389, 4721, 10537, 11259, 3057, 3995, 11860, 9800161; TB = dict(RewardFactionID1=81)
quest(130071, 'Not a Kolkar Banner', 20, 17, 17, REGTHAR, ZANGEN, 850, 4021, 700, (), (), ((11227, 1),), '', 11227, Flags=0, **TB); markers(130071, (-1, BLUFF, [(-1208, -57)]))
quest(130072, 'The Rider', 27, 24, 400, CLIFFWATCHER, CLIFFWATCHER, 2400, 4841, 1800, (), (), ((12564, 1),), 'Return to Cliffwatcher Longhorn at Freewind Post in Thousand Needles.', **TB); markers(130072, (4, NEEDLES, [(-5128, -2081)]), (-1, NEEDLES, FREEWIND))
quest(130073, 'Splithoof Crag', 30, 26, 400, CLIFFWATCHER, CLIFFWATCHER, 4200, 1197, 3500, (14751, 4455, 7065), ((9800153, 1), (4095, 10), (4099, 10), (4097, 6)), (), 'Return to Cliffwatcher Longhorn at Freewind Post in Thousand Needles.', **TB)
splithoof = lambda e: places(f'crag{e}', (e,), (-5080, -4850, -2420, -2200)); markers(130073, (0, NEEDLES, CRAG), (1, NEEDLES, splithoof(4095)), (2, NEEDLES, splithoof(4099)), (3, NEEDLES, splithoof(4097)), (-1, NEEDLES, FREEWIND))
quest(130074, 'The Fifth Clan', 40, 38, 405, NATAKA, NATAKA, 4300, 1366, 5500, (14781, 14656, 14430), ((4654, 8), (4657, 10), (4656, 8)), (), 'Return to Nataka Longhorn at Ghost Walker Post in Desolace.', **TB); markers(130074, *((i, DESOLACE, places(f'spears{e}', (e,))) for i, e in enumerate((4654, 4657, 4656))), (-1, DESOLACE, WALKER))
quest(130075, 'One Khan', 42, 38, 405, NATAKA, CAIRNE, 5600, 130074, 8500, (8157, 14601, 14417), ((5402, 1),), ((5869, 1),), 'Bring the Cloven Hoof to Cairne Bloodhoof in Thunder Bluff.', Flags=0, ItemDrop1=6074, ItemDropQuantity1=1, **TB, RewardFactionOverride1=100000); markers(130075, (0, DESOLACE, SPEARS), (4, DESOLACE, SPEARS), (-1, BLUFF, [(-1210, -113)]))
# the harpies
quest(130076, 'Ask the Feathers', 20, 17, 406, JINZIL, MAGGRAN, 550, 1060, 400, Flags=0, **TB); markers(130076, (-1, PEAKS, [(925, 941)]))
quest(130077, 'Against the Wind', 26, 23, 406, MAGGRAN, MAGGRAN, 3000, 6282, 1600, (), ((4026, 10), (4027, 8)), (), 'Return to Maggran Earthbinder at Sun Rock Retreat in the Stonetalon Mountains.', **TB); markers(130077, (0, PEAKS, places('windcallers', (4026,))), (1, PEAKS, places('witches', (4027,))), (-1, PEAKS, [(925, 941)]))
quest(130078, 'The Last Nest', 26, 23, 406, DARSOK, MAGGRAN, 3700, 6283, 2500, (4835, 6399, 6395), ((9800163, 1),), (), 'Speak with Maggran Earthbinder at Sun Rock Retreat in the Stonetalon Mountains.', Flags=0, **TB); markers(130078, (0, PEAKS, [(632, 1822)]), (-1, PEAKS, [(925, 941)]))
for q in own['quest_template']:
    for c in ('ItemDrop1', 'ItemDropQuantity1', 'RewardFactionOverride1'): q.setdefault(c, 0)
    q['RewardNextQuest'] = {130044: 130042, 130051: 130052, 130074: 130075, 130036: 130037, 130037: 130038, 130034: 130035}.get(q['ID'], 0)
for q in own['quest_template']: q.setdefault('QuestInfoID', 0); q.setdefault('RewardItem1', 0); q.setdefault('RewardAmount1', 0)
for i, q in enumerate(own['quest_template']): own['quest_template'][i] = {c: q[c] for c in sorted(q, key=lambda c: (c != 'ID', c))}
drop = lambda e, item, chance, what: own['creature_loot_template'].append(dict(Entry=e, Item=item, Reference=0, Chance=chance, QuestRequired=1, LootMode=1, GroupId=0, MinCount=1, MaxCount=1, Comment='Drums of War - ' + what))
for e in (3379, 3380): drop(e, LETTER, 45, 'Signed Recruitment Letter')
drop(6168, IRON, 100, "Roogug's Iron")
for e in (4442, 4623, 4436, 4437, 4435): drop(e, BLADE, 40, 'Razorfen Blade')
for e in (4668, 4705): drop(e, PAGES, 65, 'Torn Ledger Page')
for e in (2719, 2720): drop(e, BONES, 65, 'Marked Bone')
drop(9800127, ROLL, 100, 'Blackrock Muster Roll'); drop(9800132, AXE, 100, "Dorgun's Axe"); drop(9800082, NOTE, 100, "Neeru's Letter"); drop(7357, EYE, 100, 'Burning Eye of Mordresh')
# whoever comes along, and Mankrik in his new place
own['creature_queststarter'] += [dict(id=9800102, quest=130035)]; own['creature_questender'] += [dict(id=9800101, quest=130034), dict(id=GRETH, quest=130043), dict(id=DORGUN_FIRE, quest=130053)]      # should he lose them on the way
own['creature_queststarter'] += [dict(id=9800040, quest=880), dict(id=9800042, quest=4921), dict(id=9800046, quest=4921), dict(id=9800046, quest=899)]; own['creature_questender'] += [dict(id=9800040, quest=877), dict(id=9800041, quest=899), dict(id=9800042, quest=4921), dict(id=9800046, quest=4921)]
for m, t in ((9800011, 9800011), (9800012, 9800012), (9800013, 9800013), (9800014, 9800015), (9800021, 9800021), (9800022, 9800022), (9800023, 9800023), (9800024, 9800024), (9800025, 9800025), *((i, i) for i in range(9800031, 9800036)), (9800061, 9800061), (9800111, 9800111), (9800115, 9800115), (9800117, 9800117), (9800121, 9800121), (9800122, 9800122), (9800123, 9800123)): own['gossip_menu'].append(dict(MenuID=m, TextID=t))
for m, o, to in ((9800011, "Morgash sent me. It's tonight.", 9800012), (9800012, "Wait for my word. Don't go anywhere until then.", 9800013), (9800021, "Morgash. It's been a while.", 9800022), (9800022, 'Is he still sending people east?', 9800023), (9800023, 'The Warchief?', 9800024), (9800025, 'Thrall sends me.', 0),
        (9800032, 'You told me about Hargul yourself.', 9800033), (9800033, "He isn't the Warchief you think he is.", 9800034), (9800034, '<Let them go.>', 9800035), (9800121, "I'm ready.", 0), (9800123, 'There is a dragon down there. I could use a hand.', 0)):
    own['gossip_menu_option'].append(dict(MenuID=m, OptionID=0, OptionIcon=0, OptionText=o, OptionBroadcastTextID=0, OptionType=1, OptionNpcFlag=1, ActionMenuID=to, ActionPoiID=0, BoxCoded=0, BoxMoney=0, BoxText='', BoxBroadcastTextID=0, VerifiedBuild=0))
# ---------------------------------------------------------------- what opens what
GATES = {5726: (829, 809, 924, NEW), 5761: (829,), 899: (4921,), 9534: (130004, 6503, 6544), 130003: (6543,), 130005: (130004, 9535), 130006: (130005,), 130007: (906, 899), 1431: (130006,), 1434: (1432,), 1480: (1433,), 130008: (130006,), 130009: (1488,),
    130032: (130031, 1420), 130033: (1422,), 130034: (1428,),
    3821: (130043,), 130045: (3822,), 2784: (130045,), 130039: (2623, 130043), 130051: (3822,), 4122: (130054,), 130055: (4121,),
    4132: (130056,), 4903: (130055, 4132, 4004), 130061: (4132, 4004), 4941: (130061, 4742), 7761: (4941,), 130062: (130061,),
    4021: (855,), 1195: (130071,), 4841: (1196,), 4881: (130072,), 1197: (4966,), 5361: (130073,), 1362: (130073,), 1365: (5361,), 1367: (1366,), 1368: (1366,), 6282: (130076,), 6283: (130077,)}
def when(kind, group, entry, cond, v1, v2=0, no=0, why='', block=0): own['conditions'].append(dict(SourceTypeOrReferenceId=kind, SourceGroup=group, SourceEntry=entry, SourceId=0, ElseGroup=block, ConditionTypeOrReference=cond, ConditionTarget=0, ConditionValue1=v1, ConditionValue2=v2, ConditionValue3=0, NegativeCondition=no, ErrorType=0, ErrorTextId=0, ScriptName='', Comment='mod-drums-of-war - ' + why))
for k, need in GATES.items():
    for q in need: when(19, 0, k, 8, q, why=f'quest {k} after quest {q}')
for k in (832, 5761): when(19, 0, k, 8, 130006, no=1, why=f'quest {k} not after quest 130006')
KNOWN = 2 | 8 | 64      # done, in the log, or handed in
BOTH = {int(r['ID']) for r in ask('both', 'select ID from quest_template where AllowableRaces=0 or (AllowableRaces&690 and AllowableRaces&1101)')}
def opens(k, *ways):
    """The quest opens when one of the ways is open: each of them is a list of (condition, quest, mask, not). For the Alliance nothing changes."""
    for b, way in enumerate(ways):
        for cond, q, mask, no in way: when(19, 0, k, cond, q, mask, no, f'quest {k} and quest {q}', b)
    if k in BOTH: when(19, 0, k, 6, 469, why=f'quest {k} for the Alliance as ever', block=len(ways))
# Blizzard's quests in the mountain wait until the campaign sends the player in, so that nobody has to go twice. Whoever has been there before keeps them
for k in (3907, 3981, 4061, 4081, 4082, 4123, 4133, 4134, 4136, 4324, 7201, 7487, 130057): opens(k, [(47, 130056, KNOWN, 0)], [(8, 4132, 0, 0)])
opens(3906, [(8, 130055, 0, 0)], [(8, 4132, 0, 0)]); opens(3801, [(47, 130057, KNOWN, 0)], [(8, 4132, 0, 0)])
for k in (4724, 4729, 4862, 4866, 4867, 4981, 4742, 4769, 4768): opens(k, [(47, 4903, KNOWN, 0)])
opens(130044, [(8, 130042, 0, 1)]); own['conditions'][-1]['Comment'] = 'mod-drums-of-war - quest 130044 not after quest 130042'
when(19, 0, 130045, 8, 130039, no=1, why='quest 130045 not after quest 130039')
# the centaurs
when(19, 0, 4542, 47, 1196, KNOWN, why='quest 4542 once quest 1196 is taken'); when(19, 0, 1362, 47, 1365, KNOWN, no=1, why='quest 1362 until quest 1365 is taken')
when(19, 0, 1367, 8, 1368, no=1, why='quest 1367 or quest 1368'); when(19, 0, 1368, 8, 1367, no=1, why='quest 1368 or quest 1367')
opens(130074, [(8, 1374, 0, 0)], [(8, 1375, 0, 0)])
for k in (1380, 1381): opens(k, [(47, 130075, KNOWN, 0)])
opens(7067, [(8, 130075, 0, 0)])
when(15, 9800121, 0, 47, 130073, 8, why='Kanati, while quest 130073 is open'); when(15, 9800123, 0, 47, 4743, 8, why='Mankrik, while quest 4743 is open')
# what helps with another quest is over with it
for k, q in ((6545, 6543), (6546, 6543), (6547, 6543), (6581, 6571), (5421, 5386)): when(19, 0, k, 8, q, no=1, why=f'quest {k} not after quest {q}')
when(19, 0, 130022, 47, 130021, KNOWN, why='quest 130022 once quest 130021 is taken')
for e in (4668, 4705): when(1, e, PAGES, 23, 2198, why='the pages only in Shadowbreak Ravine')
SKIN = (4663, 4664, 4665, 4666, 4667, 4668, 4705, 13019)
for e in SKIN: when(1, e, 20310, 8, 1433, why='the skin after quest 1433'); when(1, e, 20310, 47, 1480, 1, why='the skin before quest 1480')
when(15, 9800021, 0, 47, 130008, 8, why='Morgash, while quest 130008 is open'); when(15, 9800025, 0, 47, 130010, 8, why='Neeru, while quest 130010 is open')
when(1, 9046, 18987, 8, 4941, why='the letter after quest 4941')
for k in (130012, 130013, 130015): when(19, 0, k, 47, 130007, KNOWN, why=f'quest {k} once quest 130007 is taken')
for e in (6073, 6115, 11697): when(1, e, 23797, 47, 9534, KNOWN, why='the plans once quest 9534 is taken')
when(15, 9800011, 0, 47, 130004, 8, why='Dorgun, while quest 130004 is open'); when(14, 3664, 9800016, 8, 130006, why='Thrall after quest 130006'); when(14, 3664, 9800016, 47, 1431, 1, why='Thrall before quest 1431')
own['gossip_menu'].append(dict(MenuID=3664, TextID=9800016))
# ---------------------------------------------------------------- Neeru's dialogue: texts of our own, so that no client shows an old one from its cache
menus = []
for i, (m, w) in enumerate(NEERU.items()):
    g = [a for a, _ in w if a]; t = 9800001 + i
    own['npc_text'].append({'ID': t, 'text0_0': text(w), 'text0_1': text(w), 'BroadcastTextID0': 0, 'lang0': 0, 'Probability0': 1, **{f'em0_{2*j+1}': g[j] if j < len(g) else 0 for j in range(3)}, **{f'em0_{2*j}': 600 if 0 < j < len(g) else 0 for j in range(3)}, 'VerifiedBuild': 0})
    menus.append((int(m), t))
for r in own['creature']: r['equipment_id'] = int(any(x['CreatureID'] == r['id'] for x in own['creature_equip_template']))
for t, w in GOSSIP.items():
    g = [a for a, _ in w if a]
    own['npc_text'].append({'ID': int(t), 'text0_0': text(w), 'text0_1': text(w), 'BroadcastTextID0': 0, 'lang0': 0, 'Probability0': 1, **{f'em0_{2*j+1}': g[j] if j < len(g) else 0 for j in range(3)}, **{f'em0_{2*j}': 600 if 0 < j < len(g) else 0 for j in range(3)}, 'VerifiedBuild': 0})
old_menus = {int(r['MenuID']): int(r['TextID']) for r in ask('menus', f'select MenuID, TextID from gossip_menu where MenuID in ({",".join(NEERU)})')}
# ---------------------------------------------------------------- rows of Blizzard's
hard = []      # (table, key, id, {column: new}, stock row or None)
for k in REWRITTEN:
    w, qt = Q[str(k)], info[k]
    if 'objective' in w and k not in (877, 899): hard.append(('quest_template', 'ID', k, {'LogDescription': w['objective']}, qt))
    if 'offer' in w:
        hard.append(('quest_template', 'ID', k, {'QuestDescription': text(w['offer'])}, qt)); hard.append(('quest_details', 'ID', k, gestures(w['offer']), tables['quest_details'].get(k)))
    if 'reward' in w: hard.append(('quest_offer_reward', 'ID', k, {**gestures(w['reward']), 'RewardText': text(w['reward'])}, tables['quest_offer_reward'].get(k)))
    if 'progress' in w: hard.append(('quest_request_items', 'ID', k, {'EmoteOnComplete': 1, 'EmoteOnIncomplete': w['progress'][0][0], 'CompletionText': text(w['progress'])}, tables['quest_request_items'].get(k)))
hard.append(('quest_template', 'ID', 1499, {'AllowableRaces': 690}, info[1499]))
hard.append(('item_template', 'entry', LETTER, {'name': 'Signed Recruitment Letter', 'Flags': 0, 'maxcount': 0, 'stackable': 20, 'LanguageID': 0}, ask('letter', f'select * from item_template where entry={LETTER}')[0]))
for i, ch in ((IRON, dict(name="Roogug's Iron", Flags=0, bonding=4, stackable=1, maxcount=1, BuyPrice=0, SellPrice=0)), (BLADE, dict(name='Razorfen Blade', Flags=0, bonding=4, stackable=20, maxcount=0, BuyPrice=0, SellPrice=0)),
        (LIST, dict(name="Morgash's List", Flags=0, bonding=4, maxcount=1, PageText=0)), (REPORT, dict(name="Scout's Report", Flags=0, bonding=4, maxcount=1, PageText=0)),
        (PAGES, dict(name='Torn Ledger Page', bonding=4, maxcount=0, stackable=20)), (NOTE, dict(name="Neeru's Letter", bonding=4, maxcount=1, PageText=0)), (EYE, {'name': 'Burning Eye of Mordresh', 'class': 12, 'bonding': 4, 'maxcount': 1, 'stackable': 1})):
    hard.append(('item_template', 'entry', i, ch, ask(f'item{i}', f'select * from item_template where entry={i}')[0]))
hard.append(('quest_template', 'ID', 899, dict(LogDescription=Q['899']['objective'], QuestCompletionLog='Speak with Mankrik.', RequiredItemId1=0, RequiredItemCount1=0, RequiredNpcOrGo1=9800030, RequiredNpcOrGoCount1=30, ObjectiveText1='Bristleback quilboar slain'), info[899]))
hard.append(('quest_template', 'ID', 877, dict(LogDescription=Q['877']['objective'], QuestCompletionLog='Speak with Tonga Runetotem.'), info[877]))
for i, ch in ((BONES, dict(name='Marked Bone', Quality=1, Flags=0, bonding=4, maxcount=0, stackable=20)), (WATCH, dict(name='Changed Watch Order', bonding=4)), (MARCH, dict(name='Marching Order', bonding=4)), (ROLL, dict(name='Blackrock Muster Roll', bonding=4)), (AXE, dict(name="Dorgun's Axe", Flags=0, bonding=4, maxcount=0, stackable=1, BuyPrice=0, SellPrice=0))): hard.append(('item_template', 'entry', i, ch, ask(f'item{i}', f'select * from item_template where entry={i}')[0]))
LINK = {3981: dict(PrevQuestID=0), 4122: dict(PrevQuestID=0), 4132: dict(PrevQuestID=0), 4082: dict(PrevQuestID=0, NextQuestID=0), 3508: dict(SpecialFlags=2)}      # their order is ours now (see GATES)
LINK |= {k: dict(SpecialFlags=0) for k in (822, 1192, 7604, 6642, 6643, 6644, 6645, 6646)} | {k: dict(SpecialFlags=0, RequiredMaxRepFaction=0, RequiredMaxRepValue=0) for k in (7736, 7737, 8241, 8242, 13662)}      # once, and then it is over
addons = {int(r['ID']): r for r in ip('addon', f"select * from quest_template_addon where ID in ({','.join(map(str, LINK))})")}
for k, ch in LINK.items(): hard.append(('quest_template_addon', 'ID', k, ch, addons[k]))
LEVELS = {1195: (25, 22), 1196: (25, 22), 4542: (25, 22), 4841: (25, 22), 4881: (28, 24), 4966: (28, 24), 1197: (29, 26), 5361: (35, 32), 1365: (35, 32), 1366: (34, 32), 1367: (35, 32), 1368: (35, 32), 1060: (20, 17), 6282: (26, 23), 6283: (26, 23)}
CHANGE = {k: dict(QuestLevel=a, MinLevel=b) for k, (a, b) in LEVELS.items()}
for k, ch in {4021: dict(RewardNextQuest=130071), 4841: dict(RewardNextQuest=130072), 1060: dict(RewardNextQuest=130076), 6282: dict(RewardNextQuest=130077, RequiredNpcOrGoCount2=5), 1365: dict(RewardNextQuest=1366), 1373: dict(LogTitle='The Red Crystal'), 5052: dict(RequiredItemCount1=10, RewardSpell=16610, RewardDisplaySpell=16610), 7737: dict(RequiredItemCount1=30)}.items(): CHANGE[k] = CHANGE.get(k, {}) | ch
# the Warsong Outriders: every quest of Ashenvale, in a place of the row that Blizzard and Individual Progression leave free. The Thorium Brotherhood: its own quests
OUTRIDERS = {q: 750 for q in (6442, 6543, 6383, 6641, 216, 6462, 6482, 6503, 6544, 25, 6441, 6621, 824, 6571, 6504, 9534, 9536, 247, 130002, 130003, 130004, 130005, 130006)} | {q: 750 for q in (2, 23, 24, 1918, 9535)}
THORIUM = {q: 1500 for q in (7701, 7702, 7704, 7722, 7723, 7724, 7727, 7728, 7729, 7736, 7737, 8241, 8242, 13662)} | {q: 500 for q in (6642, 6643, 6644, 6645, 6646)}
assert sum(OUTRIDERS.values()) == 21000 == sum(v for v in THORIUM.values() if v > 500)
for k, n in OUTRIDERS.items():
    if k >= 130000: next(q for q in own['quest_template'] if q['ID'] == k).update(RewardFactionID5=889, RewardFactionOverride5=n * 100)
    else: CHANGE[k] = CHANGE.get(k, {}) | dict(RewardFactionID5=889, RewardFactionValue5=0, RewardFactionOverride5=n * 100)
for q in own['quest_template']: q.setdefault('RewardFactionID5', 0); q.setdefault('RewardFactionOverride5', 0)
for k, n in THORIUM.items(): CHANGE[k] = CHANGE.get(k, {}) | dict(RewardFactionOverride1=n * 100)
kept = {int(r['ID']): r for r in ip('changed', f"select * from quest_template where ID in ({','.join(map(str, CHANGE))})")}
assert not theirs & set(CHANGE), theirs & set(CHANGE); assert all(kept[k]['RewardFactionID5'] == '0' for k in OUTRIDERS if k < 130000) and all(kept[k]['RewardFactionID1'] == '59' for k in THORIUM) and kept[6282]['RequiredNpcOrGo2'] == '4025'
for k, ch in CHANGE.items(): hard.append(('quest_template', 'ID', k, ch, kept[k]))
hard.append(('item_template', 'entry', 12564, dict(startquest=0), ip('note', 'select * from item_template where entry=12564')[0]))
hard.append(('item_template', 'entry', 19505, dict(RequiredReputationFaction=889, RequiredReputationRank=5, BuyPrice=50000), ip('tabard', 'select * from item_template where entry=19505')[0]))
hard.append(('item_template', 'entry', 30498, dict(BuyPrice=200000, SellPrice=40000), ip('legs', 'select * from item_template where entry=30498')[0]))
hard.append(('creature', 'guid', 14348, dict(id=9800046), ask('mankrik', 'select * from creature where guid=14348')[0]))      # Mankrik at the Crossroads is one of our own people now, who leaves when he comes along
# the battlemasters in the hall get a place, instead of walking about
for g, x, y, z, o in ((5529, -7694.702, -1437.9425, 140.93636, 1.5192971), (5532, -7698.9185, -1436.087, 140.93636, 0.61216223), (5524, -7703.427, -1450.7699, 140.93655, 1.0991029), (5531, -7706.4453, -1446.143, 140.93652, 0.2822832), (5530, -7700.7173, -1446.3306, 139.7863, 1.1540786)):
    hard.append(('creature', 'guid', g, dict(position_x=x, position_y=y, position_z=z, orientation=o, wander_distance=0, MovementType=0), ask(f'spawn{g}', f'select * from creature where guid={g}')[0]))
for e, f in ((861, 1), (862, 1), (9083, 1), (9085, 1), (KARAKUL, 2), (GRETH, 2), (5592, 1), (7623, 1), (9086, 2)):      # they have something to say, or a quest
    row = ask(f'npc{e}', f'select entry, npcflag from creature_template where entry={e}')[0]; hard.append(('creature_template', 'entry', e, {'npcflag': int(row['npcflag']) | f}, row))
GREET = {3139: 25, 3188: 1, 3337: 5, 5887: 2}
for r in ask('greeting', f"select * from quest_greeting where type=0 and GreetEmoteType=0 and ID in ({ids})"):
    e = int(r['ID']); hard.append(('quest_greeting', 'ID', e, {'GreetEmoteType': GREET.get(e) or choose(r['Greeting'], e not in ORCS)[0]}, r))
# rows that leave, and rows that take their place: whoever comes along takes the quest himself, and the marker on the map goes with him
gone = [('creature_questender', f'`id`={i} AND `quest`={q}', dict(id=i, quest=q)) for i, q in ((3432, 899), (3448, 877), *((MANGLETOOTH, q) for q in (889, 5042, 5043, 5044, 5045, 5046)))]
gone[2:] = [('creature_queststarter', *x[1:]) for x in gone[2:]]
# rows of our own in tables of Blizzard's, outside of our numbers
added = [('creature_queststarter', dict(id=CLIFFWATCHER, quest=4881), 2), ('npc_vendor', dict(entry=12246, slot=0, item=4392, maxcount=0, incrtime=0, ExtendedCost=0, VerifiedBuild=0), 3),
    ('creature_loot_template', dict(Entry=4642, Item=6190, Reference=0, Chance=20, QuestRequired=1, LootMode=1, GroupId=0, MinCount=1, MaxCount=1, Comment='Drums of War - Draenethyst Shard'), 2)]
poi = {t: ask(t, f'select * from {t} where QuestID in (877,899)') for t in ('quest_poi', 'quest_poi_points')}
loot = {(e, 23797): 8 for e in (6073, 6115, 11697)} | {(e, 20310): 2 for e in SKIN}      # the Diabolical Plans, the Flayed Demon Skin
horn = [int(r['Entry']) for r in ask('mouthpiece', 'select Entry from creature_loot_template where Item=6074 and Chance=8 order by Entry')]

# ================================================================ writing it down
v = lambda x: 'NULL' if x is None else str(x) if isinstance(x, (int, float)) else "'" + str(x).replace('\\', '\\\\').replace("'", "''").replace('\n', '\\n') + "'"
v2 = v
extra = lambda t: ' AND `type`=0' if t == 'quest_greeting' else ''
put = lambda t, k, i, ch: f"UPDATE `{t}` SET {', '.join(f'`{c}`={v(x)}' for c, x in ch.items())} WHERE `{k}`={i}{extra(t)};"
def insert(t, rows, how='INSERT INTO'):
    cols = list(rows[0]); assert all(list(r) == cs for r in rows for cs in (cols,)), t
    return f"{how} `{t}` ({', '.join(f'`{c}`' for c in cols)}) VALUES\n" + ',\n'.join('(' + ', '.join(v(r[c]) for c in cols) + ')' for r in rows) + ';'
clean = ["-- The module's own numbers, emptied before they are written again", *(f'DELETE FROM `{t}` WHERE `{c}` {P};' for t, c in (('creature_addon', 'guid'), ('creature', 'guid'), ('creature_template_addon', 'entry'), ('creature_equip_template', 'CreatureID'), ('creature_template_model', 'CreatureID'),
    ('creature_template', 'entry'), ('npc_text', 'ID'))), f'DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` {P};', *(f'DELETE FROM `{t}` WHERE `{c}` {QP};' for t, c in (('creature_queststarter', 'quest'), ('creature_questender', 'quest'), ('quest_poi_points', 'QuestID'), ('quest_poi', 'QuestID'),
    ('quest_details', 'ID'), ('quest_offer_reward', 'ID'), ('quest_request_items', 'ID'), ('quest_template_addon', 'ID'), ('quest_template', 'ID'))), "DELETE FROM `conditions` WHERE `Comment` LIKE 'mod-drums-of-war - %' OR (`SourceTypeOrReferenceId`=19 AND `Comment` LIKE 'Drums of War - %');      -- the second is how 0.1.0 marked them. Blizzard has a spell of that name, so the name alone is not enough", f'DELETE FROM `gossip_menu` WHERE `TextID` {P} AND `MenuID` NOT IN ({",".join(NEERU)});', f'DELETE FROM `gossip_menu_option` WHERE `MenuID` {P};',
    f'DELETE FROM `creature_loot_template` WHERE `Item` IN ({LETTER}, {IRON}, {BLADE}, {PAGES}, {NOTE}, {EYE}, {BONES}, {ROLL}, {AXE});      -- nothing in the original game drops these items', f'DELETE FROM `creature_queststarter` WHERE `id` {P};', f'DELETE FROM `creature_questender` WHERE `id` {P};']
out = [f'-- Drums of War (mod-drums-of-war) {VERSION}', '-- Applied by the AzerothCore database updater. Made by source/build.py: change the texts and places there, not this file.', '', 'START TRANSACTION;', *clean, '']
markers(877, (0, 11, [(-1276, -3012)]), (-1, 11, [(-1276, -3012)])); hunt = places('bristle', BRISTLE); markers(899, (0, 11, hunt), (-1, 11, hunt))
for t, rows in own.items(): out += [insert(t, [r for r in rows if r.get('QuestID') not in (877, 899)]), '']
undo, doc = [], []
out.append("-- Rows of the original game that the module changes. docs/changed-rows.md lists them")
for t, k, i, ch, row in hard:
    if row is None: out.append(insert(t, [{k: i, **ch, 'VerifiedBuild': 0}], 'REPLACE INTO')); undo.append(f'DELETE FROM `{t}` WHERE `{k}`={i};'); doc.append((t, i, 'new row')); continue
    ch = {c: x for c, x in ch.items() if t == 'quest_offer_reward' and False or str(row[c]) != str(x)}
    if not ch: continue
    out.append(put(t, k, i, ch)); undo.append(put(t, k, i, {c: row[c] for c in ch})); doc.append((t, i, ', '.join(ch)))
for t, where_, row in gone: out.append(f'DELETE FROM `{t}` WHERE {where_};'); undo.append(f'DELETE FROM `{t}` WHERE {where_};\n' + insert(t, [row])); doc.append((t, f"{row['id']}, quest {row['quest']}", 'taken out: he takes it himself on the way'))
for (e, i), c in loot.items(): out.append(f'UPDATE `creature_loot_template` SET `Chance`=100 WHERE `Entry`={e} AND `Item`={i};'); undo.append(f'UPDATE `creature_loot_template` SET `Chance`={c} WHERE `Entry`={e} AND `Item`={i};'); doc.append(('creature_loot_template', f'{e}, item {i}', 'Chance'))
mouths = f"`Item`=6074 AND `Entry` IN ({', '.join(map(str, horn))})"; out.append(f'UPDATE `creature_loot_template` SET `Chance`=25 WHERE {mouths};'); undo.append(f'UPDATE `creature_loot_template` SET `Chance`=8 WHERE {mouths};'); doc.append(('creature_loot_template', ', '.join(map(str, horn)) + ': item 6074', 'Chance'))
for n in added:
    t, row, k = n; at_ = ' AND '.join(f'`{c}`={v(row[c])}' for c in ({'npc_vendor': ('entry', 'item', 'ExtendedCost')}.get(t) or list(row)[:k])); out.append(f'DELETE FROM `{t}` WHERE {at_};\n' + insert(t, [row])); undo.append(f'DELETE FROM `{t}` WHERE {at_};'); doc.append((t, ', '.join(str(x) for x in list(row.values())[:k if t != 'npc_vendor' else 3]), 'new row'))
call = ask('horn', 'select * from event_scripts where id=1033 order by delay, x'); out.append('DELETE FROM `event_scripts` WHERE `id`=1033;'); undo.append('DELETE FROM `event_scripts` WHERE `id`=1033;\n' + insert('event_scripts', call)); doc.append(('event_scripts', 1033, 'taken out: the module lets the Maraudine come'))
# the goods of the Warsong Outriders for money, and no more battlegrounds for them. Only Individual Progression has these rows
goods = ip('goods', 'select entry, item, ExtendedCost from npc_vendor where ExtendedCost>0 and (entry=14754 or item=19505) order by entry, item')
for x in goods: out.append(f"UPDATE IGNORE `npc_vendor` SET `ExtendedCost`=0 WHERE `entry`={x['entry']} AND `item`={x['item']} AND `ExtendedCost`={x['ExtendedCost']};"); undo.append(f"UPDATE IGNORE `npc_vendor` SET `ExtendedCost`={x['ExtendedCost']} WHERE `entry`={x['entry']} AND `item`={x['item']} AND `ExtendedCost`=0;")
doc.append(('npc_vendor', '14754, and 19505 wherever it is sold', 'ExtendedCost: money only'))
battles = {115350: (8368, 8389, 8426, 8427, 8428, 8429, 8430, 8431, 8432, 8433, 8434, 8435), 215350: (11342,)}
for who, qs_ in battles.items():
    out.append(f"DELETE FROM `creature_queststarter` WHERE `id`={who} AND `quest` IN ({', '.join(map(str, qs_))});")
    undo.append(f"INSERT IGNORE INTO `creature_queststarter` (`id`, `quest`) SELECT {who}, `ID` FROM `quest_template` WHERE `ID` IN ({', '.join(map(str, qs_))}) AND EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`={who}) AND NOT EXISTS (SELECT 1 FROM (SELECT `ID` FROM `quest_template` WHERE `ID` BETWEEN 96000 AND 101999 LIMIT 1) `ashes`);      -- The Ashes of Lordaeron takes them out as well")
    doc.append(('creature_queststarter', f'{who}, quests ' + ', '.join(map(str, qs_)), 'taken out: the battlegrounds of the Warsong Outriders'))
new_poi = {'quest_poi': [r for r in own['quest_poi'] if r['QuestID'] in (877, 899)], 'quest_poi_points': [r for r in own['quest_poi_points'] if r['QuestID'] in (877, 899)]}
for t in ('quest_poi', 'quest_poi_points'):
    out += [f'DELETE FROM `{t}` WHERE `QuestID` IN (877,899);', insert(t, new_poi[t])]; undo += [f'DELETE FROM `{t}` WHERE `QuestID` IN (877,899);', insert(t, poi[t])]; doc.append((t, '877, 899', 'the markers on the map'))
for m, t in menus:
    out.append(f'UPDATE `gossip_menu` SET `TextID`={t} WHERE `MenuID`={m} AND `TextID` IN ({old_menus[m]}, {t});'); undo.append(f'UPDATE `gossip_menu` SET `TextID`={old_menus[m]} WHERE `MenuID`={m} AND `TextID`={t};'); doc.append(('gossip_menu', m, 'TextID'))
out.append('\n-- Gestures in the quest windows of the people of Durotar, the Barrens, Ashenvale, Desolace, the Swamp of Sorrows, the Badlands and the Burning Steppes. A window that another mod has given gestures is left alone')
new = [{'ID': k, **g, 'VerifiedBuild': 0} for t, k, row, g in soft if row is None]; out.append(insert('quest_details', new, 'INSERT IGNORE INTO'))
undo += [f"DELETE FROM `quest_details` WHERE {' AND '.join(f'`{c}`={v(x)}' for c, x in r.items())};" for r in new]
for t, k, row, g in soft:
    if row is None: continue
    ch = {c: x for c, x in g.items() if str(row[c]) != str(x)}
    if not ch: continue
    same = lambda d: ' AND '.join(f'`{c}`={v(x)}' for c, x in d.items())
    was = {c: int(row[c]) for c in g}
    out.append(f"UPDATE `{t}` SET {', '.join(f'`{c}`={v(x)}' for c, x in ch.items())} WHERE `ID`={k} AND {same(was)};"); undo.append(f"UPDATE `{t}` SET {', '.join(f'`{c}`={v(int(row[c]))}' for c in ch)} WHERE `ID`={k} AND {same(g)};")
out += ['', 'COMMIT;', '']
(R / 'data/sql/db-world/zz_drums_of_war_00_world.sql').write_text('\n'.join(out))
(R / 'tools/uninstall-world.sql').write_text('\n'.join([f'-- Drums of War (mod-drums-of-war) {VERSION} - takes the module out of the world database', "-- Run it on the world database with the server stopped, after the module's folder is gone and the server is built again.",
    '-- Every other mod stays as it is. What characters have done stays too, for a later installation.', '', 'START TRANSACTION;', *clean, '', '-- The rows of the original game, as they were', *undo, '', "DELETE FROM `updates` WHERE `name` LIKE 'zz\\_drums\\_of\\_war\\_%';", 'COMMIT;', '']))
(R / 'tools/reapply.sql').write_text(f"""-- Drums of War (mod-drums-of-war) {VERSION} - writes its rows again at the next start of the server
-- Run it on the world database after an update of mod-individual-progression, whose SQL can put some of them back.
-- Characters and finished quests are not touched.

DELETE FROM `updates` WHERE `name` LIKE 'zz\\_drums\\_of\\_war\\_%';
""")
count = collections.Counter(t for t, *_ in soft)
(R / 'docs/changed-rows.md').write_text('# Rows of the original game that this module changes\n\nEverything else it writes lies inside its own numbers (`docs/numbers.md`). `tools/uninstall-world.sql` puts all of this back.\n\n| Table | Row | What |\n|---|---|---|\n'
    + ''.join(f'| `{t}` | {k} | {w} |\n' for t, k, w in doc) + '| `conditions` | ' + ', '.join(map(str, GATES)) + ' | new rows: which quests come first; also when the Diabolical Plans (23797) and the Flayed Demon Skin (20310) drop, one text in menu 3664, and when Blackhand\'s Command (18987) drops |\n| `creature_loot_template` | 3379, 3380, 6168, 4435, 4436, 4437, 4442, 4623, 4668, 4705, 7357, 2719, 2720 | one new row each, for our quest items |\n| `gossip_menu` | 3664 | one new row |\n'
    + ''.join(f'| `{t}` | {c} rows | gestures only, and only where the row is still as Blizzard made it |\n' for t, c in count.items())
    + f'\nLeft alone, because The Ashes of Lordaeron or Children of the Sun own these quests: {", ".join(map(str, sorted(theirs)))}.\n')
(R / 'src/drums_experience.h').write_text('// Made by source/build.py: the experience of every quest of this module, in the values of the original game.\n#pragma once\n#include "Define.h"\nnamespace Drums { struct Experience { uint32 quest, value; }; constexpr Experience Values[] = {\n' + ''.join(f'    {{ {a}, {b} }},\n' for a, b in sorted(XP.items())) + '}; }\n')
was = lambda k: int(kept[k]['RewardFactionOverride1']) // 100 if int(kept[k]['RewardFactionOverride1']) else {5: 250, 3: 75, 2: 25, 6: 350, 7: 500, 8: 1000}[int(kept[k]['RewardFactionValue1'])]
(R / 'src/drums_reputation.h').write_text('// Made by source/build.py: what the quests of Ashenvale and of the Thorium Brotherhood give, and what a character who had done them before has already been given.\n#pragma once\n#include "Define.h"\nnamespace Drums { struct Regard { uint32 quest, faction; int32 points; }; constexpr Regard Regards[] = {\n'
    + ''.join(f'    {{ {k}, 889, {n} }},\n' for k, n in sorted(OUTRIDERS.items())) + ''.join(f'    {{ {k}, 59, {n - was(k)} }},\n' for k, n in sorted(THORIUM.items()) if n > 500) + '}; }\n')
if '--show' in sys.argv:
    names = {int(p['entry']): p['name'] for p in people}
    for t, k, row, g in soft: print(t[6:], k, info[k]['LogTitle'], '|', [names[int(r['id'])] for r in (start if t == 'quest_details' else end) if int(r['quest']) == k][:1], list(g.values())[:4], '' if row is None or t == 'quest_request_items' else [row[e] for e in E4])
print(len(own['quest_template']), 'quests,', len(lying), 'dead in the ravine,', len(dead), 'dead at the camp,', len(people), 'people,', dict(count), 'gesture rows,', len(hard) + len(menus), 'changed rows,', len(fallen), 'fallen,', 'left to others:', sorted(theirs))
if STOCK: CACHE.write_text(json.dumps(cache, indent=0, ensure_ascii=False))
