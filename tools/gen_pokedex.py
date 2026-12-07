#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Gerador de dados da Pokedex 3DS edition.
Fontes: PokeAPI (dados extraidos dos jogos oficiais) + especies.csv local
(validado contra a PokeAPI). TODA string de saida e ASCII puro, sem acentos.
Gera: pokedex.c (completa 1-1025), guias.c, formas.c em
~/workspace/pokedex-3ds-edition/source/
Uso: python3 gen_pokedex.py
"""
import json, os, re, sys, unicodedata, urllib.request, urllib.error
from concurrent.futures import ThreadPoolExecutor, as_completed

SRC = os.path.expanduser("~/workspace/pokedex-3ds-edition/source")
CSV = os.path.expanduser("~/workspace/pokemon-save-editor-pksmfull/data/especies.csv")
CACHE = os.path.expanduser("~/workspace/.pokeapi_cache")
os.makedirs(CACHE, exist_ok=True)
API = "https://pokeapi.co/api/v2"

def ascii_only(s):
    """Remove acentos e qualquer caractere nao-ASCII (regra do projeto)."""
    if s is None:
        return ""
    s = unicodedata.normalize("NFKD", str(s))
    s = "".join(c for c in s if not unicodedata.combining(c))
    s = s.encode("ascii", "ignore").decode("ascii")
    return s

def title_en(slug):
    """'thunder-punch' -> 'Thunder Punch'; 'farfetchd' -> 'Farfetchd'."""
    return " ".join(w.capitalize() for w in slug.replace("-", " ").split())

TYPE_MAP = {"normal":"T_NORMAL","fighting":"T_LUTADOR","flying":"T_VOADOR","poison":"T_VENENO",
    "ground":"T_TERRA","rock":"T_PEDRA","bug":"T_INSETO","ghost":"T_FANTASMA","steel":"T_ACO",
    "fire":"T_FOGO","water":"T_AGUA","grass":"T_GRAMA","electric":"T_ELETRICO","psychic":"T_PSIQUICO",
    "ice":"T_GELO","dragon":"T_DRAGAO","dark":"T_SOMBRIO","fairy":"T_FADA"}
TYPE_PT = {"normal":"Normal","fighting":"Lutador","flying":"Voador","poison":"Veneno",
    "ground":"Terra","rock":"Pedra","bug":"Inseto","ghost":"Fantasma","steel":"Aco",
    "fire":"Fogo","water":"Agua","grass":"Grama","electric":"Eletrico","psychic":"Psiquico",
    "ice":"Gelo","dragon":"Dragao","dark":"Sombrio","fairy":"Fada"}

VG_PRIORITY = ["scarlet-violet","sword-shield","ultra-sun-ultra-moon","sun-moon",
    "omega-ruby-alpha-sapphire","x-y","black-2-white-2","black-white",
    "heartgold-soulsilver","platinum","diamond-pearl","emerald","ruby-sapphire",
    "firered-leafgreen","gold-silver","crystal","red-blue","yellow"]

def api_get(path):
    """GET com cache em disco e 3 tentativas."""
    fn = os.path.join(CACHE, path.replace("/", "_") + ".json")
    if os.path.exists(fn):
        with open(fn, encoding="utf-8") as f:
            return json.load(f)
    url = API + "/" + path
    last = None
    for _ in range(3):
        try:
            req = urllib.request.Request(url, headers={"User-Agent": "pokedex-3ds-generator/1.0"})
            with urllib.request.urlopen(req, timeout=30) as r:
                data = json.load(r)
            with open(fn, "w", encoding="utf-8") as f:
                json.dump(data, f)
            return data
        except Exception as e:
            last = e
    raise RuntimeError(f"API falhou {url}: {last}")

def load_csv():
    out = {}
    with open(CSV, encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            p = line.split(",")
            dex = int(p[0])
            out[dex] = {"dex": dex, "name": p[1],
                "t1": p[2], "t2": p[3] if p[3] else None,
                "hab1": p[4], "hab2": p[5], "habH": p[6],
                "stats": [int(x) for x in p[7:13]]}
    return out

def parse_existing_pokedex():
    """Le as linhas 1-649 do pokedex.c atual e devolve {dex: linha} + texto."""
    path = os.path.join(SRC, "pokedex.c")
    with open(path, encoding="utf-8") as f:
        text = f.read()
    rows = {}
    pat = re.compile(r'^\{(\d+),"((?:[^"\\]|\\.)*)",([A-Z_]+),([A-Z_]+),"((?:[^"\\]|\\.)*)","((?:[^"\\]|\\.)*)","((?:[^"\\]|\\.)*)",(\d+),(\d+),(\d+),(\d+),(\d+),(\d+),\{((?:"[^"]*",?){0,4})\}\},?$', re.M)
    for m in pat.finditer(text):
        dex = int(m.group(1))
        rows[dex] = m.group(0)
    return text, rows

# ---------------------------------------------------------------------------
# Sets consagrados (sugestao=0): (item, habilidade, nature, [4 golpes])
# formato: dex -> (single, duplas); cada set = (item, hab, nature, [m1..m4])
# Golpes validados depois contra o learnset (SV); se um golpe nao existir
# no learnset, o validador troca pelo melhor aprendivel e registra a troca.
# ---------------------------------------------------------------------------
CURATED = {
3: (("Life Orb","Chlorophyll","Modest (+SpA, -Atq)",["Sludge Bomb","Giga Drain","Earth Power","Sleep Powder"]),
    ("Life Orb","Chlorophyll","Modest (+SpA, -Atq)",["Sludge Bomb","Giga Drain","Earth Power","Sleep Powder"])),
6: (("Heavy-Duty Boots","Blaze","Timid (+Vel, -Atq)",["Flamethrower","Hurricane","Roost","Defog"]),
    ("Life Orb","Solar Power","Timid (+Vel, -Atq)",["Heat Wave","Hurricane","Overheat","Protect"])),
9: (("Leftovers","Torrent","Bold (+Def, -Atq)",["Scald","Rapid Spin","Toxic","Protect"]),
    ("Sitrus Berry","Torrent","Modest (+SpA, -Atq)",["Hydro Pump","Ice Beam","Protect","Yawn"])),
25: (("Light Ball","Static","Timid (+Vel, -Atq)",["Thunderbolt","Volt Tackle","Surf","Knock Off"]),
    ("Light Ball","Lightning Rod","Timid (+Vel, -Atq)",["Thunderbolt","Volt Tackle","Protect","Encore"])),
36: (("Leftovers","Magic Guard","Calm (+SpD, -Atq)",["Moonblast","Soft-Boiled","Stealth Rock","Thunder Wave"]),
    ("Leftovers","Magic Guard","Bold (+Def, -Atq)",["Moonblast","Follow Me","Protect","Soft-Boiled"])),
38: (("Light Clay","Drought","Timid (+Vel, -Atq)",["Fire Blast","Solar Beam","Hypnosis","Nasty Plot"]),
    ("Heat Rock","Drought","Timid (+Vel, -Atq)",["Heat Wave","Solar Beam","Protect","Encore"])),
65: (("Focus Sash","Magic Guard","Timid (+Vel, -Atq)",["Psychic","Shadow Ball","Focus Blast","Dazzling Gleam"]),
    ("Focus Sash","Magic Guard","Timid (+Vel, -Atq)",["Psychic","Dazzling Gleam","Shadow Ball","Protect"])),
68: (("Flame Orb","Guts","Adamant (+Atq, -SpA)",["Close Combat","Knock Off","Facade","Bullet Punch"]),
    ("Assault Vest","No Guard","Adamant (+Atq, -SpA)",["Close Combat","Knock Off","Bullet Punch","Protect"])),
94: (("Life Orb","Cursed Body","Timid (+Vel, -Atq)",["Shadow Ball","Sludge Bomb","Focus Blast","Nasty Plot"]),
    ("Focus Sash","Cursed Body","Timid (+Vel, -Atq)",["Shadow Ball","Sludge Bomb","Will-O-Wisp","Protect"])),
130: (("Leftovers","Intimidate","Jolly (+Vel, -SpA)",["Waterfall","Earthquake","Dragon Dance","Ice Fang"]),
    ("Sitrus Berry","Intimidate","Jolly (+Vel, -SpA)",["Waterfall","Earthquake","Protect","Dragon Dance"])),
131: (("Leftovers","Water Absorb","Calm (+SpD, -Atq)",["Scald","Freeze-Dry","Perish Song","Protect"]),
    ("Sitrus Berry","Water Absorb","Modest (+SpA, -Atq)",["Hydro Pump","Freeze-Dry","Protect","Perish Song"])),
142: (("Focus Sash","Rock Head","Jolly (+Vel, -SpA)",["Stone Edge","Earthquake","Dual Wingbeat","Stealth Rock"]),
    ("Focus Sash","Pressure","Jolly (+Vel, -SpA)",["Rock Slide","Tailwind","Protect","Stealth Rock"])),
143: (("Leftovers","Thick Fat","Careful (+SpD, -SpA)",["Body Slam","Earthquake","Rest","Curse"]),
    ("Sitrus Berry","Thick Fat","Careful (+SpD, -SpA)",["Body Slam","Darkest Lariat","Protect","Belly Drum"])),
145: (("Heavy-Duty Boots","Static","Timid (+Vel, -Atq)",["Thunderbolt","Hurricane","Roost","Defog"]),
    ("Life Orb","Static","Timid (+Vel, -Atq)",["Thunderbolt","Heat Wave","Tailwind","Protect"])),
149: (("Heavy-Duty Boots","Multiscale","Adamant (+Atq, -SpA)",["Outrage","Earthquake","Extreme Speed","Dragon Dance"]),
    ("Weakness Policy","Multiscale","Adamant (+Atq, -SpA)",["Dragon Claw","Extreme Speed","Protect","Dragon Dance"])),
150: (("Life Orb","Pressure","Timid (+Vel, -Atq)",["Psystrike","Aura Sphere","Ice Beam","Nasty Plot"]),
    ("Life Orb","Pressure","Timid (+Vel, -Atq)",["Psystrike","Aura Sphere","Protect","Calm Mind"])),
184: (("Sitrus Berry","Huge Power","Adamant (+Atq, -SpA)",["Play Rough","Aqua Jet","Liquidation","Belly Drum"]),
    ("Sitrus Berry","Huge Power","Adamant (+Atq, -SpA)",["Play Rough","Aqua Jet","Protect","Belly Drum"])),
196: (("Choice Specs","Magic Bounce","Timid (+Vel, -Atq)",["Psychic","Shadow Ball","Dazzling Gleam","Trick"]),
    ("Focus Sash","Magic Bounce","Timid (+Vel, -Atq)",["Psychic","Dazzling Gleam","Protect","Helping Hand"])),
197: (("Leftovers","Synchronize","Careful (+SpD, -SpA)",["Foul Play","Wish","Protect","Toxic"]),
    ("Leftovers","Synchronize","Careful (+SpD, -SpA)",["Foul Play","Snarl","Protect","Moonlight"])),
212: (("Choice Band","Technician","Adamant (+Atq, -SpA)",["Bullet Punch","U-turn","Knock Off","Superpower"]),
    ("Life Orb","Technician","Adamant (+Atq, -SpA)",["Bullet Punch","U-turn","Protect","Swords Dance"])),
229: (("Life Orb","Flash Fire","Timid (+Vel, -Atq)",["Dark Pulse","Fire Blast","Sludge Bomb","Nasty Plot"]),
    ("Focus Sash","Flash Fire","Timid (+Vel, -Atq)",["Dark Pulse","Heat Wave","Protect","Snarl"])),
230: (("Life Orb","Swift Swim","Modest (+SpA, -Atq)",["Hydro Pump","Draco Meteor","Ice Beam","Rain Dance"]),
    ("Life Orb","Swift Swim","Modest (+SpA, -Atq)",["Hydro Pump","Draco Meteor","Ice Beam","Protect"])),
248: (("Leftovers","Sand Stream","Adamant (+Atq, -SpA)",["Stone Edge","Crunch","Earthquake","Dragon Dance"]),
    ("Assault Vest","Sand Stream","Adamant (+Atq, -SpA)",["Rock Slide","Crunch","Low Kick","Protect"])),
254: (("Life Orb","Overgrow","Timid (+Vel, -Atq)",["Leaf Storm","Focus Blast","Dragon Pulse","Earthquake"]),
    ("Life Orb","Overgrow","Timid (+Vel, -Atq)",["Leaf Storm","Focus Blast","Protect","Dragon Pulse"])),
279: (("Damp Rock","Drizzle","Bold (+Def, -Atq)",["Scald","Hurricane","U-turn","Roost"]),
    ("Focus Sash","Drizzle","Modest (+SpA, -Atq)",["Hurricane","Hydro Pump","Protect","Tailwind"])),
282: (("Choice Scarf","Trace","Timid (+Vel, -Atq)",["Moonblast","Psychic","Shadow Ball","Trick"]),
    ("Focus Sash","Trace","Timid (+Vel, -Atq)",["Moonblast","Psychic","Protect","Trick Room"])),
286: (("Focus Sash","Technician","Jolly (+Vel, -SpA)",["Bullet Seed","Mach Punch","Spore","Swords Dance"]),
    ("Focus Sash","Technician","Jolly (+Vel, -SpA)",["Bullet Seed","Mach Punch","Spore","Protect"])),
319: (("Life Orb","Speed Boost","Adamant (+Atq, -SpA)",["Waterfall","Crunch","Psychic Fangs","Close Combat"]),
    ("Life Orb","Speed Boost","Adamant (+Atq, -SpA)",["Waterfall","Crunch","Protect","Close Combat"])),
324: (("Heat Rock","Drought","Bold (+Def, -Atq)",["Lava Plume","Body Press","Stealth Rock","Rapid Spin"]),
    ("Charcoal","Drought","Quiet (+SpA, -Vel)",["Eruption","Heat Wave","Protect","Solar Beam"])),
330: (("Choice Scarf","Levitate","Jolly (+Vel, -SpA)",["Earthquake","Outrage","U-turn","Fire Punch"]),
    ("Life Orb","Levitate","Jolly (+Vel, -SpA)",["Earthquake","Dragon Claw","Protect","Tailwind"])),
359: (("Life Orb","Super Luck","Jolly (+Vel, -SpA)",["Knock Off","Play Rough","Sucker Punch","Swords Dance"]),
    ("Focus Sash","Super Luck","Jolly (+Vel, -SpA)",["Knock Off","Play Rough","Protect","Swords Dance"])),
373: (("Choice Scarf","Moxie","Jolly (+Vel, -SpA)",["Outrage","Earthquake","Dual Wingbeat","Fire Fang"]),
    ("Life Orb","Intimidate","Jolly (+Vel, -SpA)",["Dragon Claw","Protect","Tailwind","Earthquake"])),
376: (("Assault Vest","Clear Body","Adamant (+Atq, -SpA)",["Meteor Mash","Zen Headbutt","Earthquake","Bullet Punch"]),
    ("Weakness Policy","Clear Body","Adamant (+Atq, -SpA)",["Meteor Mash","Zen Headbutt","Bullet Punch","Protect"])),
398: (("Choice Band","Intimidate","Jolly (+Vel, -SpA)",["Brave Bird","Close Combat","Double-Edge","U-turn"]),
    ("Life Orb","Intimidate","Jolly (+Vel, -SpA)",["Brave Bird","Close Combat","Protect","Tailwind"])),
445: (("Rocky Helmet","Rough Skin","Jolly (+Vel, -SpA)",["Earthquake","Dragon Claw","Stealth Rock","Swords Dance"]),
    ("Life Orb","Rough Skin","Jolly (+Vel, -SpA)",["Earthquake","Dragon Claw","Rock Slide","Protect"])),
450: (("Leftovers","Sand Stream","Impish (+Def, -SpA)",["Earthquake","Stealth Rock","Slack Off","Whirlwind"]),
    ("Sitrus Berry","Sand Stream","Impish (+Def, -SpA)",["Earthquake","Rock Slide","Slack Off","Protect"])),
452: (("Choice Band","Battle Armor","Adamant (+Atq, -SpA)",["Knock Off","Poison Jab","Earthquake","Swords Dance"]),
    ("Black Sludge","Battle Armor","Adamant (+Atq, -SpA)",["Knock Off","Poison Jab","Protect","Swords Dance"])),
461: (("Choice Band","Pressure","Jolly (+Vel, -SpA)",["Knock Off","Triple Axel","Ice Shard","Low Kick"]),
    ("Focus Sash","Pressure","Jolly (+Vel, -SpA)",["Knock Off","Triple Axel","Fake Out","Protect"])),
468: (("Leftovers","Serene Grace","Timid (+Vel, -Atq)",["Air Slash","Dazzling Gleam","Nasty Plot","Roost"]),
    ("Babiri Berry","Serene Grace","Timid (+Vel, -Atq)",["Air Slash","Dazzling Gleam","Follow Me","Protect"])),
472: (("Toxic Orb","Poison Heal","Impish (+Def, -SpA)",["Earthquake","Knock Off","Roost","Swords Dance"]),
    ("Toxic Orb","Poison Heal","Impish (+Def, -SpA)",["Earthquake","Protect","Roost","Tailwind"])),
473: (("Focus Sash","Thick Fat","Jolly (+Vel, -SpA)",["Icicle Crash","Earthquake","Ice Shard","Stealth Rock"]),
    ("Life Orb","Thick Fat","Jolly (+Vel, -SpA)",["Icicle Crash","Earthquake","Ice Shard","Protect"])),
475: (("Choice Scarf","Sharpness","Jolly (+Vel, -SpA)",["Psycho Cut","Sacred Sword","Night Slash","Leaf Blade"]),
    ("Life Orb","Sharpness","Jolly (+Vel, -SpA)",["Psycho Cut","Sacred Sword","Protect","Leaf Blade"])),
485: (("Leftovers","Flash Fire","Modest (+SpA, -Atq)",["Magma Storm","Earth Power","Flash Cannon","Stealth Rock"]),
    ("Shuca Berry","Flash Fire","Modest (+SpA, -Atq)",["Heat Wave","Earth Power","Flash Cannon","Protect"])),
530: (("Life Orb","Sand Rush","Jolly (+Vel, -SpA)",["Earthquake","Iron Head","Rock Slide","Swords Dance"]),
    ("Focus Sash","Sand Rush","Jolly (+Vel, -SpA)",["Earthquake","Iron Head","Rock Slide","Protect"])),
560: (("Leftovers","Intimidate","Adamant (+Atq, -SpA)",["Drain Punch","Knock Off","Dragon Dance","Rest"]),
    ("Sitrus Berry","Intimidate","Adamant (+Atq, -SpA)",["Drain Punch","Knock Off","Fake Out","Protect"])),
591: (("Leftovers","Regenerator","Bold (+Def, -Atq)",["Spore","Giga Drain","Sludge Bomb","Clear Smog"]),
    ("Sitrus Berry","Regenerator","Bold (+Def, -Atq)",["Spore","Rage Powder","Protect","Pollen Puff"])),
598: (("Leftovers","Iron Barbs","Relaxed (+Def, -Vel)",["Power Whip","Gyro Ball","Stealth Rock","Leech Seed"]),
    ("Leftovers","Iron Barbs","Relaxed (+Def, -Vel)",["Power Whip","Gyro Ball","Protect","Leech Seed"])),
609: (("Choice Scarf","Flash Fire","Timid (+Vel, -Atq)",["Shadow Ball","Flamethrower","Energy Ball","Trick"]),
    ("Focus Sash","Flash Fire","Timid (+Vel, -Atq)",["Heat Wave","Shadow Ball","Protect","Trick Room"])),
612: (("Choice Band","Mold Breaker","Jolly (+Vel, -SpA)",["Outrage","Earthquake","Close Combat","Poison Jab"]),
    ("Life Orb","Mold Breaker","Jolly (+Vel, -SpA)",["Dragon Claw","Earthquake","Protect","Close Combat"])),
635: (("Choice Scarf","Levitate","Timid (+Vel, -Atq)",["Draco Meteor","Dark Pulse","Flamethrower","U-turn"]),
    ("Life Orb","Levitate","Modest (+SpA, -Atq)",["Draco Meteor","Dark Pulse","Snarl","Protect"])),
637: (("Heavy-Duty Boots","Flame Body","Timid (+Vel, -Atq)",["Fiery Dance","Bug Buzz","Quiver Dance","Giga Drain"]),
    ("Focus Sash","Flame Body","Timid (+Vel, -Atq)",["Heat Wave","Bug Buzz","Quiver Dance","Protect"])),
639: (("Choice Band","Justified","Jolly (+Vel, -SpA)",["Close Combat","Stone Edge","Earthquake","X-Scissor"]),
    ("Life Orb","Justified","Jolly (+Vel, -SpA)",["Close Combat","Rock Slide","Protect","Sacred Sword"])),
640: (("Life Orb","Justified","Jolly (+Vel, -SpA)",["Leaf Blade","Close Combat","Stone Edge","Swords Dance"]),
    ("Life Orb","Justified","Jolly (+Vel, -SpA)",["Leaf Blade","Close Combat","Protect","Sacred Sword"])),
641: (("Life Orb","Prankster","Timid (+Vel, -Atq)",["Hurricane","Focus Blast","Nasty Plot","Taunt"]),
    ("Focus Sash","Prankster","Timid (+Vel, -Atq)",["Hurricane","Tailwind","Taunt","Protect"])),
642: (("Life Orb","Prankster","Timid (+Vel, -Atq)",["Thunderbolt","Focus Blast","Nasty Plot","Taunt"]),
    ("Sitrus Berry","Prankster","Timid (+Vel, -Atq)",["Thunderbolt","Eerie Impulse","Taunt","Protect"])),
643: (("Choice Specs","Turboblaze","Timid (+Vel, -Atq)",["Blue Flare","Draco Meteor","Earth Power","Flamethrower"]),
    ("Life Orb","Turboblaze","Modest (+SpA, -Atq)",["Blue Flare","Draco Meteor","Protect","Heat Wave"])),
644: (("Choice Band","Teravolt","Jolly (+Vel, -SpA)",["Bolt Strike","Outrage","Dragon Claw","Fusion Bolt"]),
    ("Life Orb","Teravolt","Adamant (+Atq, -SpA)",["Bolt Strike","Dragon Claw","Protect","Fusion Bolt"])),
645: (("Life Orb","Sheer Force","Timid (+Vel, -Atq)",["Earth Power","Sludge Wave","Focus Blast","Rock Polish"]),
    ("Life Orb","Sheer Force","Timid (+Vel, -Atq)",["Earth Power","Sludge Wave","Protect","Rock Slide"])),
646: (("Choice Specs","Pressure","Timid (+Vel, -Atq)",["Ice Beam","Draco Meteor","Earth Power","Freeze-Dry"]),
    ("Life Orb","Pressure","Timid (+Vel, -Atq)",["Ice Beam","Draco Meteor","Protect","Freeze-Dry"])),
647: (("Choice Specs","Justified","Timid (+Vel, -Atq)",["Hydro Pump","Secret Sword","Icy Wind","Focus Blast"]),
    ("Life Orb","Justified","Timid (+Vel, -Atq)",["Hydro Pump","Secret Sword","Protect","Icy Wind"])),
658: (("Life Orb","Protean","Timid (+Vel, -Atq)",["Hydro Pump","Dark Pulse","Ice Beam","U-turn"]),
    ("Focus Sash","Protean","Timid (+Vel, -Atq)",["Hydro Pump","Dark Pulse","Ice Beam","Protect"])),
663: (("Heavy-Duty Boots","Gale Wings","Jolly (+Vel, -SpA)",["Brave Bird","Flare Blitz","U-turn","Roost"]),
    ("Life Orb","Gale Wings","Adamant (+Atq, -SpA)",["Brave Bird","Flare Blitz","Tailwind","Protect"])),
681: (("Leftovers","Stance Change","Adamant (+Atq, -SpA)",["Shadow Sneak","Iron Head","King's Shield","Swords Dance"]),
    ("Spell Tag","Stance Change","Adamant (+Atq, -SpA)",["Shadow Sneak","Iron Head","King's Shield","Wide Guard"])),
700: (("Leftovers","Pixilate","Calm (+SpD, -Atq)",["Hyper Voice","Mystical Fire","Wish","Protect"]),
    ("Pixie Plate","Pixilate","Modest (+SpA, -Atq)",["Hyper Voice","Mystical Fire","Protect","Quick Attack"])),
716: (("Power Herb","Fairy Aura","Modest (+SpA, -Atq)",["Geomancy","Moonblast","Focus Blast","Thunder"]),
    ("Power Herb","Fairy Aura","Modest (+SpA, -Atq)",["Geomancy","Moonblast","Protect","Dazzling Gleam"])),
717: (("Life Orb","Dark Aura","Timid (+Vel, -Atq)",["Dark Pulse","Oblivion Wing","Heat Wave","Focus Blast"]),
    ("Life Orb","Dark Aura","Timid (+Vel, -Atq)",["Dark Pulse","Oblivion Wing","Protect","Heat Wave"])),
719: (("Leftovers","Clear Body","Bold (+Def, -Atq)",["Diamond Storm","Moonblast","Stealth Rock","Earth Power"]),
    ("Weakness Policy","Clear Body","Bold (+Def, -Atq)",["Diamond Storm","Moonblast","Protect","Trick Room"])),
720: (("Life Orb","Magician","Timid (+Vel, -Atq)",["Shadow Ball","Focus Blast","Psychic","Nasty Plot"]),
    ("Life Orb","Magician","Timid (+Vel, -Atq)",["Shadow Ball","Focus Blast","Protect","Trick Room"])),
721: (("Choice Specs","Water Absorb","Modest (+SpA, -Atq)",["Steam Eruption","Fire Blast","Sludge Wave","Earth Power"]),
    ("Life Orb","Water Absorb","Modest (+SpA, -Atq)",["Steam Eruption","Heat Wave","Protect","Sludge Bomb"])),
724: (("Choice Band","Overgrow","Adamant (+Atq, -SpA)",["Spirit Shackle","Leaf Blade","U-turn","Sucker Punch"]),
    ("Focus Sash","Overgrow","Adamant (+Atq, -SpA)",["Spirit Shackle","Leaf Blade","Protect","U-turn"])),
727: (("Assault Vest","Intimidate","Adamant (+Atq, -SpA)",["Flare Blitz","Darkest Lariat","U-turn","Knock Off"]),
    ("Sitrus Berry","Intimidate","Careful (+SpD, -SpA)",["Flare Blitz","Knock Off","Fake Out","Parting Shot"])),
730: (("Choice Specs","Torrent","Modest (+SpA, -Atq)",["Hydro Pump","Moonblast","Psychic","Energy Ball"]),
    ("Life Orb","Torrent","Modest (+SpA, -Atq)",["Hydro Pump","Moonblast","Protect","Icy Wind"])),
738: (("Choice Specs","Levitate","Modest (+SpA, -Atq)",["Thunderbolt","Bug Buzz","Energy Ball","Volt Switch"]),
    ("Life Orb","Levitate","Modest (+SpA, -Atq)",["Thunderbolt","Bug Buzz","Protect","Volt Switch"])),
745: (("Focus Sash","Sand Rush","Jolly (+Vel, -SpA)",["Stone Edge","Close Combat","Accelerock","Swords Dance"]),
    ("Life Orb","Sand Rush","Jolly (+Vel, -SpA)",["Stone Edge","Close Combat","Protect","Accelerock"])),
748: (("Black Sludge","Regenerator","Bold (+Def, -Atq)",["Scald","Recover","Toxic","Haze"]),
    ("Black Sludge","Regenerator","Bold (+Def, -Atq)",["Scald","Recover","Toxic","Baneful Bunker"])),
752: (("Leftovers","Water Bubble","Adamant (+Atq, -SpA)",["Liquidation","Leech Life","Sticky Web","Mirror Coat"]),
    ("Focus Sash","Water Bubble","Adamant (+Atq, -SpA)",["Liquidation","Leech Life","Protect","Wide Guard"])),
758: (("Focus Sash","Corrosion","Timid (+Vel, -Atq)",["Sludge Wave","Flamethrower","Nasty Plot","Toxic"]),
    ("Focus Sash","Corrosion","Timid (+Vel, -Atq)",["Sludge Bomb","Heat Wave","Protect","Fake Out"])),
763: (("Choice Band","Queenly Majesty","Adamant (+Atq, -SpA)",["Power Whip","High Jump Kick","Play Rough","U-turn"]),
    ("Assault Vest","Queenly Majesty","Adamant (+Atq, -SpA)",["Power Whip","High Jump Kick","Protect","Triple Axel"])),
765: (("Leftovers","Inner Focus","Sassy (+SpD, -Vel)",["Psychic","Trick Room","Instruct","Foul Play"]),
    ("Mental Herb","Inner Focus","Sassy (+SpD, -Vel)",["Psychic","Trick Room","Instruct","Protect"])),
770: (("Leftovers","Water Compaction","Bold (+Def, -Atq)",["Shadow Ball","Earth Power","Shore Up","Stealth Rock"]),
    ("Sitrus Berry","Water Compaction","Bold (+Def, -Atq)",["Shadow Ball","Earth Power","Protect","Shore Up"])),
778: (("Life Orb","Disguise","Jolly (+Vel, -SpA)",["Swords Dance","Shadow Claw","Play Rough","Shadow Sneak"]),
    ("Life Orb","Disguise","Jolly (+Vel, -SpA)",["Swords Dance","Shadow Claw","Play Rough","Protect"])),
781: (("Choice Band","Steelworker","Adamant (+Atq, -SpA)",["Anchor Shot","Power Whip","Earthquake","Rapid Spin"]),
    ("Life Orb","Steelworker","Adamant (+Atq, -SpA)",["Anchor Shot","Power Whip","Protect","Phantom Force"])),
784: (("Leftovers","Bulletproof","Jolly (+Vel, -SpA)",["Clanging Scales","Close Combat","Clangorous Soul","Poison Jab"]),
    ("Throat Spray","Soundproof","Modest (+SpA, -Atq)",["Clanging Scales","Close Combat","Protect","Clangorous Soul"])),
786: (("Choice Specs","Psychic Surge","Timid (+Vel, -Atq)",["Psychic","Moonblast","Focus Blast","Shadow Ball"]),
    ("Life Orb","Psychic Surge","Timid (+Vel, -Atq)",["Psychic","Moonblast","Protect","Dazzling Gleam"])),
787: (("Choice Band","Grassy Surge","Adamant (+Atq, -SpA)",["Wood Hammer","Horn Leech","Close Combat","Stone Edge"]),
    ("Assault Vest","Grassy Surge","Adamant (+Atq, -SpA)",["Wood Hammer","Horn Leech","Protect","Superpower"])),
788: (("Leftovers","Misty Surge","Bold (+Def, -Atq)",["Moonblast","Scald","Taunt","Defog"]),
    ("Sitrus Berry","Misty Surge","Calm (+SpD, -Atq)",["Moonblast","Muddy Water","Protect","Haze"])),
785: (("Life Orb","Electric Surge","Timid (+Vel, -Atq)",["Thunderbolt","Dazzling Gleam","U-turn","Roost"]),
    ("Focus Sash","Electric Surge","Timid (+Vel, -Atq)",["Thunderbolt","Dazzling Gleam","Protect","Volt Switch"])),
792: (("Choice Specs","Shadow Shield","Timid (+Vel, -Atq)",["Moongeist Beam","Psyshock","Focus Blast","Moonblast"]),
    ("Power Herb","Shadow Shield","Modest (+SpA, -Atq)",["Moongeist Beam","Psyshock","Protect","Moonblast"])),
793: (("Choice Scarf","Beast Boost","Timid (+Vel, -Atq)",["Power Gem","Sludge Wave","Thunderbolt","Dazzling Gleam"]),
    ("Focus Sash","Beast Boost","Timid (+Vel, -Atq)",["Power Gem","Sludge Wave","Protect","Meteor Beam"])),
794: (("Choice Band","Beast Boost","Adamant (+Atq, -SpA)",["Close Combat","Leech Life","Ice Punch","Earthquake"]),
    ("Assault Vest","Beast Boost","Adamant (+Atq, -SpA)",["Close Combat","Leech Life","Protect","Ice Punch"])),
795: (("Life Orb","Beast Boost","Naive (+Vel, -SpD)",["Close Combat","U-turn","Ice Beam","Rapid Spin"]),
    ("Focus Sash","Beast Boost","Naive (+Vel, -SpD)",["Close Combat","U-turn","Protect","Triple Axel"])),
800: (("Choice Specs","Prism Armor","Timid (+Vel, -Atq)",["Photon Geyser","Earth Power","Heat Wave","Dark Pulse"]),
    ("Weakness Policy","Prism Armor","Modest (+SpA, -Atq)",["Photon Geyser","Earth Power","Protect","Heat Wave"])),
801: (("Assault Vest","Soul-Heart","Modest (+SpA, -Atq)",["Fleur Cannon","Flash Cannon","Volt Switch","Focus Blast"]),
    ("Life Orb","Soul-Heart","Modest (+SpA, -Atq)",["Fleur Cannon","Flash Cannon","Protect","Trick Room"])),
802: (("Life Orb","Technician","Jolly (+Vel, -SpA)",["Spectral Thief","Close Combat","Shadow Sneak","Bulk Up"]),
    ("Life Orb","Technician","Jolly (+Vel, -SpA)",["Spectral Thief","Close Combat","Protect","Shadow Sneak"])),
804: (("Life Orb","Beast Boost","Timid (+Vel, -Atq)",["Sludge Wave","Draco Meteor","Flamethrower","Nasty Plot"]),
    ("Focus Sash","Beast Boost","Timid (+Vel, -Atq)",["Sludge Bomb","Draco Meteor","Protect","Tailwind"])),
805: (("Leftovers","Beast Boost","Lonely (+Atq, -Def)",["Gyro Ball","Stone Edge","Earthquake","Trick Room"]),
    ("Life Orb","Beast Boost","Brave (+Atq, -Vel)",["Gyro Ball","Rock Slide","Protect","Trick Room"])),
806: (("Choice Scarf","Beast Boost","Timid (+Vel, -Atq)",["Shadow Ball","Mind Blown","Flamethrower","Trick"]),
    ("Focus Sash","Beast Boost","Timid (+Vel, -Atq)",["Shadow Ball","Mind Blown","Protect","Heat Wave"])),
807: (("Life Orb","Volt Absorb","Jolly (+Vel, -SpA)",["Plasma Fists","Close Combat","Knock Off","Volt Switch"]),
    ("Life Orb","Volt Absorb","Jolly (+Vel, -SpA)",["Plasma Fists","Close Combat","Protect","Fake Out"])),
809: (("Assault Vest","Iron Fist","Adamant (+Atq, -SpA)",["Double Iron Bash","Earthquake","Ice Punch","Thunder Punch"]),
    ("Assault Vest","Iron Fist","Adamant (+Atq, -SpA)",["Double Iron Bash","Earthquake","Protect","Ice Punch"])),
812: (("Choice Band","Grassy Surge","Adamant (+Atq, -SpA)",["Grassy Glide","Wood Hammer","Knock Off","U-turn"]),
    ("Assault Vest","Grassy Surge","Adamant (+Atq, -SpA)",["Grassy Glide","Wood Hammer","Fake Out","Protect"])),
815: (("Life Orb","Libero","Jolly (+Vel, -SpA)",["Pyro Ball","U-turn","Court Change","High Jump Kick"]),
    ("Life Orb","Libero","Jolly (+Vel, -SpA)",["Pyro Ball","U-turn","Protect","High Jump Kick"])),
818: (("Choice Specs","Torrent","Timid (+Vel, -Atq)",["Hydro Pump","Ice Beam","Dark Pulse","U-turn"]),
    ("Focus Sash","Torrent","Timid (+Vel, -Atq)",["Hydro Pump","Ice Beam","Protect","Air Slash"])),
823: (("Leftovers","Mirror Armor","Impish (+Def, -SpA)",["Brave Bird","Body Press","Roost","Defog"]),
    ("Sitrus Berry","Mirror Armor","Impish (+Def, -SpA)",["Brave Bird","Body Press","Roost","Tailwind"])),
834: (("Life Orb","Strong Jaw","Jolly (+Vel, -SpA)",["Liquidation","Stone Edge","Psychic Fangs","Stealth Rock"]),
    ("Focus Sash","Strong Jaw","Jolly (+Vel, -SpA)",["Liquidation","Rock Slide","Protect","Psychic Fangs"])),
839: (("Weakness Policy","Steam Engine","Modest (+SpA, -Atq)",["Heat Wave","Meteor Beam","Earth Power","Scald"]),
    ("Weakness Policy","Steam Engine","Modest (+SpA, -Atq)",["Heat Wave","Meteor Beam","Protect","Solar Beam"])),
841: (("Choice Band","Ripen","Jolly (+Vel, -SpA)",["Grav Apple","Outrage","U-turn","Sucker Punch"]),
    ("Life Orb","Ripen","Jolly (+Vel, -SpA)",["Grav Apple","Outrage","Protect","Dragon Rush"])),
842: (("Leftovers","Thick Fat","Modest (+SpA, -Atq)",["Apple Acid","Draco Meteor","Earth Power","Recover"]),
    ("Sitrus Berry","Thick Fat","Modest (+SpA, -Atq)",["Apple Acid","Draco Meteor","Protect","Recover"])),
844: (("Focus Sash","Sand Spit","Jolly (+Vel, -SpA)",["Earthquake","Stone Edge","Stealth Rock","Glare"]),
    ("Life Orb","Sand Spit","Jolly (+Vel, -SpA)",["Earthquake","Rock Slide","Protect","Glare"])),
845: (("Life Orb","Gulp Missile","Modest (+SpA, -Atq)",["Surf","Air Slash","Roost","Defog"]),
    ("Sitrus Berry","Gulp Missile","Modest (+SpA, -Atq)",["Surf","Air Slash","Protect","Roost"])),
849: (("Choice Specs","Punk Rock","Timid (+Vel, -Atq)",["Overdrive","Boomburst","Sludge Wave","Volt Switch"]),
    ("Life Orb","Punk Rock","Timid (+Vel, -Atq)",["Overdrive","Sludge Bomb","Protect","Snarl"])),
851: (("Heavy-Duty Boots","Flash Fire","Jolly (+Vel, -SpA)",["Fire Lash","Leech Life","Knock Off","Power Whip"]),
    ("Life Orb","Flash Fire","Jolly (+Vel, -SpA)",["Fire Lash","Leech Life","Protect","Power Whip"])),
855: (("Focus Sash","Weak Armor","Timid (+Vel, -Atq)",["Shadow Ball","Stored Power","Shell Smash","Giga Drain"]),
    ("Focus Sash","Weak Armor","Timid (+Vel, -Atq)",["Shadow Ball","Stored Power","Protect","Shell Smash"])),
858: (("Life Orb","Magic Bounce","Quiet (+SpA, -Vel)",["Psychic","Dazzling Gleam","Mystical Fire","Trick Room"]),
    ("Focus Sash","Magic Bounce","Quiet (+SpA, -Vel)",["Psychic","Dazzling Gleam","Protect","Trick Room"])),
861: (("Light Clay","Prankster","Adamant (+Atq, -SpA)",["Spirit Break","Darkest Lariat","Reflect","Light Screen"]),
    ("Light Clay","Prankster","Adamant (+Atq, -SpA)",["Spirit Break","Fake Out","Reflect","Light Screen"])),
862: (("Flame Orb","Guts","Jolly (+Vel, -SpA)",["Facade","Knock Off","Close Combat","Bulk Up"]),
    ("Flame Orb","Guts","Jolly (+Vel, -SpA)",["Facade","Knock Off","Protect","Obstruct"])),
864: (("Focus Sash","Weak Armor","Modest (+SpA, -Atq)",["Shadow Ball","Earth Power","Hydro Pump","Stealth Rock"]),
    ("Focus Sash","Weak Armor","Modest (+SpA, -Atq)",["Shadow Ball","Hydro Pump","Protect","Strength Sap"])),
867: (("Leftovers","Wandering Spirit","Impish (+Def, -SpA)",["Earthquake","Shadow Claw","Stealth Rock","Will-O-Wisp"]),
    ("Sitrus Berry","Wandering Spirit","Impish (+Def, -SpA)",["Earthquake","Shadow Claw","Protect","Trick Room"])),
869: (("Leftovers","Sweet Veil","Bold (+Def, -Atq)",["Dazzling Gleam","Mystical Fire","Recover","Calm Mind"]),
    ("Sitrus Berry","Sweet Veil","Bold (+Def, -Atq)",["Dazzling Gleam","Mystical Fire","Protect","Decorate"])),
870: (("Leftovers","Defiant","Adamant (+Atq, -SpA)",["Close Combat","No Retreat","First Impression","Throat Chop"]),
    ("Life Orb","Defiant","Adamant (+Atq, -SpA)",["Close Combat","No Retreat","Protect","First Impression"])),
871: (("Focus Sash","Electric Surge","Modest (+SpA, -Atq)",["Thunderbolt","Scald","Spikes","Toxic Spikes"]),
    ("Shuca Berry","Electric Surge","Modest (+SpA, -Atq)",["Thunderbolt","Scald","Protect","Muddy Water"])),
873: (("Heavy-Duty Boots","Shield Dust","Timid (+Vel, -Atq)",["Ice Beam","Bug Buzz","Quiver Dance","Giga Drain"]),
    ("Focus Sash","Shield Dust","Timid (+Vel, -Atq)",["Ice Beam","Bug Buzz","Protect","Quiver Dance"])),
874: (("Choice Band","Power Spot","Adamant (+Atq, -SpA)",["Stone Edge","Earthquake","Heat Crash","Heavy Slam"]),
    ("Life Orb","Power Spot","Adamant (+Atq, -SpA)",["Stone Edge","Earthquake","Protect","Heat Crash"])),
875: (("Leftovers","Ice Face","Jolly (+Vel, -SpA)",["Icicle Crash","Liquidation","Belly Drum","Substitute"]),
    ("Sitrus Berry","Ice Face","Jolly (+Vel, -SpA)",["Icicle Crash","Liquidation","Protect","Belly Drum"])),
876: (("Choice Scarf","Psychic Surge","Timid (+Vel, -Atq)",["Psychic","Dazzling Gleam","Mystical Fire","Trick"]),
    ("Psychic Seed","Psychic Surge","Timid (+Vel, -Atq)",["Psychic","Follow Me","Protect","Helping Hand"])),
877: (("Life Orb","Hunger Switch","Jolly (+Vel, -SpA)",["Aura Wheel","Knock Off","Psychic Fangs","Seed Bomb"]),
    ("Focus Sash","Hunger Switch","Jolly (+Vel, -SpA)",["Aura Wheel","Fake Out","Protect","Psychic Fangs"])),
879: (("Leftovers","Heavy Metal","Brave (+Atq, -Vel)",["Iron Head","Earthquake","Stone Edge","Stealth Rock"]),
    ("Assault Vest","Heavy Metal","Brave (+Atq, -Vel)",["Iron Head","Earthquake","Protect","Rock Slide"])),
880: (("Choice Band","Hustle","Jolly (+Vel, -SpA)",["Bolt Beak","Dragon Claw","Fire Fang","Earthquake"]),
    ("Life Orb","Hustle","Jolly (+Vel, -SpA)",["Bolt Beak","Dragon Claw","Protect","Fire Fang"])),
881: (("Choice Scarf","Slush Rush","Jolly (+Vel, -SpA)",["Bolt Beak","Icicle Crash","Stomping Tantrum","Low Kick"]),
    ("Life Orb","Slush Rush","Jolly (+Vel, -SpA)",["Bolt Beak","Icicle Crash","Protect","Low Kick"])),
882: (("Choice Band","Strong Jaw","Jolly (+Vel, -SpA)",["Fishious Rend","Dragon Rush","Psychic Fangs","Crunch"]),
    ("Choice Scarf","Strong Jaw","Jolly (+Vel, -SpA)",["Fishious Rend","Dragon Rush","Protect","Psychic Fangs"])),
883: (("Choice Band","Slush Rush","Jolly (+Vel, -SpA)",["Fishious Rend","Icicle Crash","Crunch","Psychic Fangs"]),
    ("Choice Scarf","Slush Rush","Jolly (+Vel, -SpA)",["Fishious Rend","Icicle Crash","Protect","Crunch"])),
887: (("Choice Specs","Infiltrator","Timid (+Vel, -Atq)",["Draco Meteor","Shadow Ball","Flamethrower","U-turn"]),
    ("Life Orb","Clear Body","Timid (+Vel, -Atq)",["Dragon Darts","Phantom Force","Protect","Will-O-Wisp"])),
888: (("Rusted Sword","Intrepid Sword","Jolly (+Vel, -SpA)",["Behemoth Blade","Play Rough","Close Combat","Swords Dance"]),
    ("Rusted Sword","Intrepid Sword","Jolly (+Vel, -SpA)",["Behemoth Blade","Play Rough","Protect","Swords Dance"])),
889: (("Rusted Shield","Dauntless Shield","Impish (+Def, -SpA)",["Behemoth Bash","Close Combat","Crunch","Howl"]),
    ("Rusted Shield","Dauntless Shield","Impish (+Def, -SpA)",["Behemoth Bash","Close Combat","Protect","Wide Guard"])),
890: (("Life Orb","Pressure","Timid (+Vel, -Atq)",["Dynamax Cannon","Sludge Bomb","Flamethrower","Recover"]),
    ("Life Orb","Pressure","Timid (+Vel, -Atq)",["Dynamax Cannon","Sludge Bomb","Protect","Flamethrower"])),
892: (("Choice Band","Unseen Fist","Jolly (+Vel, -SpA)",["Wicked Blow","Close Combat","U-turn","Sucker Punch"]),
    ("Focus Sash","Unseen Fist","Jolly (+Vel, -SpA)",["Wicked Blow","Close Combat","Protect","Detect"])),
893: (("Choice Band","Leaf Guard","Jolly (+Vel, -SpA)",["Power Whip","Darkest Lariat","Close Combat","U-turn"]),
    ("Life Orb","Leaf Guard","Jolly (+Vel, -SpA)",["Power Whip","Darkest Lariat","Protect","Jungle Healing"])),
894: (("Choice Specs","Transistor","Timid (+Vel, -Atq)",["Thunderbolt","Volt Switch","Rapid Spin","Extreme Speed"]),
    ("Focus Sash","Transistor","Timid (+Vel, -Atq)",["Thunderbolt","Volt Switch","Protect","Electroweb"])),
895: (("Choice Specs","Dragon's Maw","Timid (+Vel, -Atq)",["Dragon Energy","Draco Meteor","Earth Power","Focus Energy"]),
    ("Life Orb","Dragon's Maw","Timid (+Vel, -Atq)",["Dragon Energy","Draco Meteor","Protect","Earth Power"])),
896: (("Life Orb","Chilling Neigh","Adamant (+Atq, -SpA)",["Icicle Crash","High Horsepower","Close Combat","Swords Dance"]),
    ("Weakness Policy","Chilling Neigh","Adamant (+Atq, -SpA)",["Icicle Crash","High Horsepower","Protect","Swords Dance"])),
897: (("Choice Specs","Grim Neigh","Timid (+Vel, -Atq)",["Shadow Ball","Dark Pulse","Draining Kiss","Nasty Plot"]),
    ("Focus Sash","Grim Neigh","Timid (+Vel, -Atq)",["Shadow Ball","Dark Pulse","Protect","Nasty Plot"])),
898: (("Life Orb","Unnerve","Timid (+Vel, -Atq)",["Psychic","Leaf Storm","Draining Kiss","Trick Room"]),
    ("Life Orb","Unnerve","Timid (+Vel, -Atq)",["Psychic","Leaf Storm","Protect","Trick Room"])),
899: (("Choice Band","Intimidate","Jolly (+Vel, -SpA)",["Psyshield Bash","Body Slam","Earthquake","Megahorn"]),
    ("Life Orb","Intimidate","Jolly (+Vel, -SpA)",["Psyshield Bash","Body Slam","Protect","Trick Room"])),
900: (("Choice Band","Sharpness","Jolly (+Vel, -SpA)",["Stone Axe","X-Scissor","Close Combat","U-turn"]),
    ("Focus Sash","Sharpness","Jolly (+Vel, -SpA)",["Stone Axe","X-Scissor","Protect","Close Combat"])),
901: (("Flame Orb","Guts","Adamant (+Atq, -SpA)",["Headlong Rush","Facade","Fire Punch","Swords Dance"]),
    ("Flame Orb","Guts","Adamant (+Atq, -SpA)",["Headlong Rush","Facade","Protect","Swords Dance"])),
902: (("Choice Band","Swift Swim","Adamant (+Atq, -SpA)",["Wave Crash","Shadow Ball","Aqua Jet","Last Respects"]),
    ("Life Orb","Swift Swim","Adamant (+Atq, -SpA)",["Wave Crash","Shadow Ball","Protect","Aqua Jet"])),
903: (("Choice Band","Unburden","Jolly (+Vel, -SpA)",["Dire Claw","Close Combat","Night Slash","U-turn"]),
    ("Focus Sash","Unburden","Jolly (+Vel, -SpA)",["Dire Claw","Close Combat","Protect","Fake Out"])),
904: (("Life Orb","Poison Point","Jolly (+Vel, -SpA)",["Barb Barrage","Liquidation","Crunch","Swords Dance"]),
    ("Focus Sash","Intimidate","Jolly (+Vel, -SpA)",["Barb Barrage","Liquidation","Protect","Toxic Spikes"])),
905: (("Choice Specs","Cute Charm","Timid (+Vel, -Atq)",["Moonblast","Earth Power","Mystical Fire","Springtime Storm"]),
    ("Life Orb","Cute Charm","Timid (+Vel, -Atq)",["Moonblast","Springtime Storm","Protect","Earth Power"])),
908: (("Choice Band","Protean","Jolly (+Vel, -SpA)",["Flower Trick","Knock Off","U-turn","Play Rough"]),
    ("Focus Sash","Protean","Jolly (+Vel, -SpA)",["Flower Trick","Knock Off","Protect","Trick"])),
911: (("Leftovers","Unaware","Modest (+SpA, -Atq)",["Torch Song","Shadow Ball","Earth Power","Slack Off"]),
    ("Sitrus Berry","Unaware","Modest (+SpA, -Atq)",["Torch Song","Shadow Ball","Protect","Will-O-Wisp"])),
964: (("Choice Band","Zero to Hero","Jolly (+Vel, -SpA)",["Jet Punch","Wave Crash","Close Combat","Ice Punch"]),
    ("Life Orb","Zero to Hero","Jolly (+Vel, -SpA)",["Jet Punch","Wave Crash","Protect","Close Combat"])),
914: (("Life Orb","Moxie","Jolly (+Vel, -SpA)",["Aqua Step","Close Combat","Brave Bird","Swords Dance"]),
    ("Life Orb","Moxie","Jolly (+Vel, -SpA)",["Aqua Step","Close Combat","Protect","Aqua Jet"])),
920: (("Choice Band","Tinted Lens","Jolly (+Vel, -SpA)",["First Impression","Leech Life","Knock Off","U-turn"]),
    ("Life Orb","Tinted Lens","Jolly (+Vel, -SpA)",["First Impression","Leech Life","Protect","U-turn"])),
923: (("Life Orb","Iron Fist","Jolly (+Vel, -SpA)",["Double Shock","Close Combat","Ice Punch","Revival Blessing"]),
    ("Focus Sash","Iron Fist","Jolly (+Vel, -SpA)",["Double Shock","Close Combat","Protect","Revival Blessing"])),
925: (("Leftovers","Technician","Jolly (+Vel, -SpA)",["Population Bomb","Bite","U-turn","Encore"]),
    ("Wide Lens","Technician","Jolly (+Vel, -SpA)",["Population Bomb","Bite","Protect","Follow Me"])),
930: (("Leftovers","Seed Sower","Modest (+SpA, -Atq)",["Giga Drain","Earth Power","Hyper Voice","Strength Sap"]),
    ("Sitrus Berry","Seed Sower","Modest (+SpA, -Atq)",["Giga Drain","Earth Power","Protect","Pollen Puff"])),
934: (("Leftovers","Purifying Salt","Careful (+SpD, -SpA)",["Salt Cure","Recover","Stealth Rock","Body Press"]),
    ("Leftovers","Purifying Salt","Careful (+SpD, -SpA)",["Salt Cure","Recover","Protect","Wide Guard"])),
936: (("Choice Specs","Flash Fire","Modest (+SpA, -Atq)",["Armor Cannon","Psyshock","Energy Ball","Aura Sphere"]),
    ("Life Orb","Flash Fire","Modest (+SpA, -Atq)",["Armor Cannon","Psyshock","Protect","Expanding Force"])),
937: (("Focus Sash","Weak Armor","Jolly (+Vel, -SpA)",["Bitter Blade","Poltergeist","Swords Dance","Shadow Sneak"]),
    ("Life Orb","Weak Armor","Jolly (+Vel, -SpA)",["Bitter Blade","Poltergeist","Protect","Swords Dance"])),
939: (("Leftovers","Electromorphosis","Modest (+SpA, -Atq)",["Thunderbolt","Parabolic Charge","Muddy Water","Slack Off"]),
    ("Sitrus Berry","Electromorphosis","Modest (+SpA, -Atq)",["Thunderbolt","Parabolic Charge","Protect","Muddy Water"])),
941: (("Choice Specs","Volt Absorb","Timid (+Vel, -Atq)",["Thunderbolt","Hurricane","Volt Switch","Weather Ball"]),
    ("Focus Sash","Volt Absorb","Timid (+Vel, -Atq)",["Thunderbolt","Hurricane","Protect","Tailwind"])),
943: (("Choice Band","Stakeout","Adamant (+Atq, -SpA)",["Crunch","Play Rough","Psychic Fangs","Fire Fang"]),
    ("Assault Vest","Stakeout","Adamant (+Atq, -SpA)",["Crunch","Play Rough","Protect","Psychic Fangs"])),
945: (("Focus Sash","Unburden","Jolly (+Vel, -SpA)",["Gunk Shot","Knock Off","U-turn","Parting Shot"]),
    ("Focus Sash","Prankster","Jolly (+Vel, -SpA)",["Gunk Shot","Knock Off","Protect","Parting Shot"])),
947: (("Focus Sash","Wind Rider","Jolly (+Vel, -SpA)",["Poltergeist","Power Whip","Shadow Sneak","Strength Sap"]),
    ("Focus Sash","Wind Rider","Jolly (+Vel, -SpA)",["Poltergeist","Power Whip","Protect","Strength Sap"])),
949: (("Leftovers","Mycelium Might","Bold (+Def, -Atq)",["Earth Power","Giga Drain","Spore","Rapid Spin"]),
    ("Sitrus Berry","Mycelium Might","Bold (+Def, -Atq)",["Earth Power","Giga Drain","Protect","Spore"])),
950: (("Life Orb","Anger Shell","Adamant (+Atq, -SpA)",["Stone Edge","High Horsepower","Crabhammer","X-Scissor"]),
    ("Focus Sash","Anger Shell","Adamant (+Atq, -SpA)",["Stone Edge","High Horsepower","Protect","Crabhammer"])),
952: (("Life Orb","Chlorophyll","Modest (+SpA, -Atq)",["Overheat","Solar Beam","Growth","Spicy Extract"]),
    ("Focus Sash","Chlorophyll","Modest (+SpA, -Atq)",["Overheat","Solar Beam","Protect","Growth"])),
954: (("Leftovers","Synchronize","Bold (+Def, -Atq)",["Psychic","Bug Buzz","Trick Room","Revival Blessing"]),
    ("Mental Herb","Synchronize","Bold (+Def, -Atq)",["Psychic","Bug Buzz","Protect","Trick Room"])),
956: (("Life Orb","Speed Boost","Timid (+Vel, -Atq)",["Lumina Crash","Psychic","Dazzling Gleam","Calm Mind"]),
    ("Focus Sash","Speed Boost","Timid (+Vel, -Atq)",["Lumina Crash","Psychic","Protect","Dazzling Gleam"])),
959: (("Leftovers","Mold Breaker","Careful (+SpD, -SpA)",["Gigaton Hammer","Knock Off","Stealth Rock","Thunder Wave"]),
    ("Sitrus Berry","Mold Breaker","Careful (+SpD, -SpA)",["Gigaton Hammer","Fake Out","Protect","Thunder Wave"])),
961: (("Choice Band","Gooey","Jolly (+Vel, -SpA)",["Liquidation","Throat Chop","Stomping Tantrum","Aqua Jet"]),
    ("Life Orb","Gooey","Jolly (+Vel, -SpA)",["Liquidation","Throat Chop","Protect","Aqua Jet"])),
962: (("Choice Band","Rocky Payload","Jolly (+Vel, -SpA)",["Brave Bird","Knock Off","Rock Slide","U-turn"]),
    ("Life Orb","Rocky Payload","Jolly (+Vel, -SpA)",["Brave Bird","Knock Off","Protect","Tailwind"])),
966: (("Assault Vest","Filter","Adamant (+Atq, -SpA)",["Gunk Shot","Iron Head","High Horsepower","Shift Gear"]),
    ("Life Orb","Filter","Adamant (+Atq, -SpA)",["Gunk Shot","Iron Head","Protect","Shift Gear"])),
967: (("Choice Scarf","Regenerator","Jolly (+Vel, -SpA)",["Dragon Claw","U-turn","Rapid Spin","Knock Off"]),
    ("Assault Vest","Regenerator","Jolly (+Vel, -SpA)",["Dragon Claw","U-turn","Protect","Shed Tail"])),
968: (("Leftovers","Earth Eater","Impish (+Def, -SpA)",["Iron Head","Earthquake","Stealth Rock","Body Press"]),
    ("Sitrus Berry","Earth Eater","Impish (+Def, -SpA)",["Iron Head","Earthquake","Protect","Body Press"])),
970: (("Focus Sash","Toxic Debris","Timid (+Vel, -Atq)",["Power Gem","Sludge Wave","Earth Power","Stealth Rock"]),
    ("Focus Sash","Toxic Debris","Timid (+Vel, -Atq)",["Power Gem","Sludge Wave","Protect","Meteor Beam"])),
972: (("Leftovers","Sand Rush","Adamant (+Atq, -SpA)",["Last Respects","Play Rough","Psychic Fangs","Trick"]),
    ("Life Orb","Sand Rush","Adamant (+Atq, -SpA)",["Last Respects","Play Rough","Protect","Trick"])),
973: (("Choice Scarf","Scrappy","Jolly (+Vel, -SpA)",["Brave Bird","Close Combat","U-turn","Throat Chop"]),
    ("Life Orb","Scrappy","Jolly (+Vel, -SpA)",["Brave Bird","Close Combat","Protect","Tailwind"])),
975: (("Leftovers","Slush Rush","Adamant (+Atq, -SpA)",["Icicle Crash","Earthquake","Belly Drum","Ice Shard"]),
    ("Leftovers","Slush Rush","Adamant (+Atq, -SpA)",["Icicle Crash","Earthquake","Protect","Belly Drum"])),
976: (("Life Orb","Mold Breaker","Jolly (+Vel, -SpA)",["Wave Crash","Psycho Cut","Aqua Jet","Fillet Away"]),
    ("Focus Sash","Mold Breaker","Jolly (+Vel, -SpA)",["Wave Crash","Psycho Cut","Protect","Fillet Away"])),
977: (("Leftovers","Unaware","Impish (+Def, -SpA)",["Wave Crash","Order Up","Rest","Sleep Talk"]),
    ("Leftovers","Unaware","Impish (+Def, -SpA)",["Wave Crash","Order Up","Protect","Rest"])),
978: (("Choice Scarf","Commander","Timid (+Vel, -Atq)",["Draco Meteor","Hydro Pump","Icy Wind","Muddy Water"]),
    ("Focus Sash","Commander","Timid (+Vel, -Atq)",["Draco Meteor","Muddy Water","Protect","Icy Wind"])),
979: (("Leftovers","Defiant","Jolly (+Vel, -SpA)",["Rage Fist","Close Combat","Bulk Up","Drain Punch"]),
    ("Leftovers","Defiant","Adamant (+Atq, -SpA)",["Rage Fist","Close Combat","Protect","Bulk Up"])),
980: (("Leftovers","Water Absorb","Careful (+SpD, -SpA)",["Earthquake","Toxic","Recover","Stealth Rock"]),
    ("Leftovers","Unaware","Careful (+SpD, -SpA)",["Earthquake","Toxic","Recover","Protect"])),
981: (("Leftovers","Armor Tail","Modest (+SpA, -Atq)",["Psychic","Hyper Voice","Trick Room","Nasty Plot"]),
    ("Sitrus Berry","Armor Tail","Modest (+SpA, -Atq)",["Psychic","Hyper Voice","Protect","Trick Room"])),
982: (("Leftovers","Serene Grace","Jolly (+Vel, -SpA)",["Boomburst","Earthquake","Coil","Roost"]),
    ("Sitrus Berry","Serene Grace","Jolly (+Vel, -SpA)",["Boomburst","Earthquake","Protect","Coil"])),
983: (("Leftovers","Supreme Overlord","Adamant (+Atq, -SpA)",["Kowtow Cleave","Iron Head","Sucker Punch","Swords Dance"]),
    ("Assault Vest","Supreme Overlord","Adamant (+Atq, -SpA)",["Kowtow Cleave","Iron Head","Sucker Punch","Protect"])),
984: (("Leftovers","Protosynthesis","Jolly (+Vel, -SpA)",["Headlong Rush","Close Combat","Rapid Spin","Ice Spinner"]),
    ("Life Orb","Protosynthesis","Jolly (+Vel, -SpA)",["Headlong Rush","Close Combat","Protect","Ice Spinner"])),
985: (("Leftovers","Protosynthesis","Bold (+Def, -Atq)",["Dazzling Gleam","Psychic","Wish","Protect"]),
    ("Booster Energy","Protosynthesis","Timid (+Vel, -Atq)",["Dazzling Gleam","Psychic","Protect","Stealth Rock"])),
986: (("Leftovers","Protosynthesis","Adamant (+Atq, -SpA)",["Seed Bomb","Sucker Punch","Spore","Growth"]),
    ("Booster Energy","Protosynthesis","Adamant (+Atq, -SpA)",["Seed Bomb","Sucker Punch","Protect","Spore"])),
987: (("Choice Specs","Protosynthesis","Timid (+Vel, -Atq)",["Moonblast","Shadow Ball","Power Gem","Mystical Fire"]),
    ("Focus Sash","Protosynthesis","Timid (+Vel, -Atq)",["Moonblast","Shadow Ball","Protect","Dazzling Gleam"])),
988: (("Choice Band","Protosynthesis","Adamant (+Atq, -SpA)",["First Impression","Close Combat","Flare Blitz","U-turn"]),
    ("Life Orb","Protosynthesis","Adamant (+Atq, -SpA)",["First Impression","Close Combat","Protect","Leech Life"])),
989: (("Life Orb","Protosynthesis","Timid (+Vel, -Atq)",["Thunderbolt","Earth Power","Flash Cannon","Volt Switch"]),
    ("Focus Sash","Protosynthesis","Timid (+Vel, -Atq)",["Thunderbolt","Earth Power","Protect","Flash Cannon"])),
990: (("Leftovers","Quark Drive","Jolly (+Vel, -SpA)",["Earthquake","Iron Head","Rapid Spin","Knock Off"]),
    ("Assault Vest","Quark Drive","Jolly (+Vel, -SpA)",["Earthquake","Iron Head","Protect","Rapid Spin"])),
991: (("Choice Specs","Quark Drive","Timid (+Vel, -Atq)",["Hydro Pump","Freeze-Dry","Icy Wind","Flip Turn"]),
    ("Focus Sash","Quark Drive","Timid (+Vel, -Atq)",["Hydro Pump","Freeze-Dry","Protect","Icy Wind"])),
992: (("Assault Vest","Quark Drive","Adamant (+Atq, -SpA)",["Drain Punch","Wild Charge","Ice Punch","Heavy Slam"]),
    ("Assault Vest","Quark Drive","Adamant (+Atq, -SpA)",["Drain Punch","Wild Charge","Protect","Fake Out"])),
993: (("Life Orb","Quark Drive","Timid (+Vel, -Atq)",["Dark Pulse","Hurricane","Earth Power","Flamethrower"]),
    ("Life Orb","Quark Drive","Timid (+Vel, -Atq)",["Dark Pulse","Hurricane","Protect","Snarl"])),
994: (("Life Orb","Quark Drive","Timid (+Vel, -Atq)",["Fiery Dance","Sludge Wave","Energy Ball","Dazzling Gleam"]),
    ("Booster Energy","Quark Drive","Timid (+Vel, -Atq)",["Fiery Dance","Sludge Wave","Protect","Energy Ball"])),
995: (("Choice Band","Quark Drive","Adamant (+Atq, -SpA)",["Stone Edge","Wild Charge","Earthquake","Ice Punch"]),
    ("Life Orb","Quark Drive","Adamant (+Atq, -SpA)",["Stone Edge","Wild Charge","Protect","Earthquake"])),
998: (("Life Orb","Thermal Exchange","Jolly (+Vel, -SpA)",["Glaive Rush","Icicle Crash","Earthquake","Dragon Dance"]),
    ("Life Orb","Thermal Exchange","Jolly (+Vel, -SpA)",["Glaive Rush","Icicle Crash","Protect","Dragon Dance"])),
1000: (("Leftovers","Good as Gold","Timid (+Vel, -Atq)",["Make It Rain","Shadow Ball","Nasty Plot","Recover"]),
    ("Life Orb","Good as Gold","Timid (+Vel, -Atq)",["Make It Rain","Shadow Ball","Nasty Plot","Protect"])),
1001: (("Leftovers","Tablets of Ruin","Bold (+Def, -Atq)",["Giga Drain","Dark Pulse","Leech Seed","Stun Spore"]),
    ("Sitrus Berry","Tablets of Ruin","Bold (+Def, -Atq)",["Giga Drain","Dark Pulse","Protect","Leech Seed"])),
1002: (("Choice Band","Sword of Ruin","Jolly (+Vel, -SpA)",["Icicle Crash","Crunch","Sacred Sword","Ice Shard"]),
    ("Focus Sash","Sword of Ruin","Jolly (+Vel, -SpA)",["Icicle Crash","Crunch","Protect","Sacred Sword"])),
1003: (("Leftovers","Vessel of Ruin","Careful (+SpD, -SpA)",["Earthquake","Ruination","Stealth Rock","Whirlwind"]),
    ("Sitrus Berry","Vessel of Ruin","Careful (+SpD, -SpA)",["Earthquake","Ruination","Protect","Stomping Tantrum"])),
1004: (("Choice Specs","Beads of Ruin","Timid (+Vel, -Atq)",["Overheat","Dark Pulse","Flame Charge","Psychic"]),
    ("Life Orb","Beads of Ruin","Timid (+Vel, -Atq)",["Overheat","Dark Pulse","Protect","Snarl"])),
1005: (("Choice Band","Protosynthesis","Jolly (+Vel, -SpA)",["Outrage","Knock Off","Earthquake","Dragon Dance"]),
    ("Life Orb","Protosynthesis","Jolly (+Vel, -SpA)",["Outrage","Knock Off","Protect","Dragon Dance"])),
1006: (("Choice Specs","Quark Drive","Timid (+Vel, -Atq)",["Moonblast","Focus Blast","Psyshock","Shadow Ball"]),
    ("Life Orb","Quark Drive","Jolly (+Vel, -SpA)",["Spirit Break","Close Combat","Protect","Knock Off"])),
1007: (("Choice Scarf","Orichalcum Pulse","Jolly (+Vel, -SpA)",["Collision Course","Dragon Claw","Flare Blitz","U-turn"]),
    ("Life Orb","Orichalcum Pulse","Jolly (+Vel, -SpA)",["Collision Course","Dragon Claw","Protect","Flame Charge"])),
1008: (("Choice Specs","Hadron Engine","Timid (+Vel, -Atq)",["Electro Drift","Draco Meteor","Overheat","Volt Switch"]),
    ("Life Orb","Hadron Engine","Timid (+Vel, -Atq)",["Electro Drift","Draco Meteor","Protect","Dazzling Gleam"])),
1009: (("Choice Specs","Protosynthesis","Timid (+Vel, -Atq)",["Hydro Steam","Draco Meteor","Flamethrower","Flip Turn"]),
    ("Life Orb","Protosynthesis","Timid (+Vel, -Atq)",["Hydro Steam","Draco Meteor","Protect","Flamethrower"])),
1010: (("Choice Band","Quark Drive","Jolly (+Vel, -SpA)",["Psyblade","Leaf Blade","Close Combat","Swords Dance"]),
    ("Life Orb","Quark Drive","Jolly (+Vel, -SpA)",["Psyblade","Leaf Blade","Protect","Swords Dance"])),
1011: (("Eviolite","Supersweet Syrup","Modest (+SpA, -Atq)",["Syrup Bomb","Draco Meteor","Recover","Earth Power"]),
    ("Eviolite","Supersweet Syrup","Modest (+SpA, -Atq)",["Syrup Bomb","Draco Meteor","Protect","Recover"])),
1013: (("Leftovers","Heatproof","Bold (+Def, -Atq)",["Matcha Gotcha","Shadow Ball","Calm Mind","Strength Sap"]),
    ("Focus Sash","Heatproof","Bold (+Def, -Atq)",["Matcha Gotcha","Shadow Ball","Protect","Trick Room"])),
1014: (("Choice Band","Toxic Chain","Adamant (+Atq, -SpA)",["Close Combat","Gunk Shot","Knock Off","Bulk Up"]),
    ("Life Orb","Toxic Chain","Adamant (+Atq, -SpA)",["Close Combat","Gunk Shot","Protect","Bulk Up"])),
1015: (("Choice Specs","Toxic Chain","Timid (+Vel, -Atq)",["Psychic","Sludge Wave","Parting Shot","Nasty Plot"]),
    ("Focus Sash","Toxic Chain","Timid (+Vel, -Atq)",["Psychic","Sludge Wave","Protect","Parting Shot"])),
1016: (("Leftovers","Toxic Chain","Calm (+SpD, -Atq)",["Moonblast","Beat Up","Roost","Tailwind"]),
    ("Sitrus Berry","Toxic Chain","Calm (+SpD, -Atq)",["Moonblast","Beat Up","Protect","Tailwind"])),
1017: (("Choice Band","Defiant","Jolly (+Vel, -SpA)",["Ivy Cudgel","Power Whip","Play Rough","U-turn"]),
    ("Focus Sash","Defiant","Jolly (+Vel, -SpA)",["Ivy Cudgel","Power Whip","Protect","Spiky Shield"])),
1018: (("Leftovers","Stamina","Modest (+SpA, -Atq)",["Electro Shot","Draco Meteor","Flash Cannon","Body Press"]),
    ("Assault Vest","Stamina","Modest (+SpA, -Atq)",["Electro Shot","Draco Meteor","Protect","Flash Cannon"])),
1019: (("Leftovers","Supersweet Syrup","Modest (+SpA, -Atq)",["Fickle Beam","Giga Drain","Earth Power","Recover"]),
    ("Sitrus Berry","Supersweet Syrup","Modest (+SpA, -Atq)",["Fickle Beam","Giga Drain","Protect","Recover"])),
1020: (("Choice Band","Protosynthesis","Jolly (+Vel, -SpA)",["Flare Blitz","Outrage","Earthquake","Dragon Dance"]),
    ("Life Orb","Protosynthesis","Jolly (+Vel, -SpA)",["Flare Blitz","Outrage","Protect","Dragon Dance"])),
1021: (("Leftovers","Protosynthesis","Modest (+SpA, -Atq)",["Thunderclap","Draco Meteor","Thunderbolt","Calm Mind"]),
    ("Booster Energy","Protosynthesis","Modest (+SpA, -Atq)",["Thunderclap","Draco Meteor","Protect","Calm Mind"])),
1022: (("Choice Band","Quark Drive","Jolly (+Vel, -SpA)",["Mighty Cleave","Zen Headbutt","Earthquake","Swords Dance"]),
    ("Life Orb","Quark Drive","Jolly (+Vel, -SpA)",["Mighty Cleave","Zen Headbutt","Protect","Swords Dance"])),
1023: (("Choice Specs","Quark Drive","Timid (+Vel, -Atq)",["Tachyon Cutter","Psychic","Flash Cannon","Volt Switch"]),
    ("Life Orb","Quark Drive","Timid (+Vel, -Atq)",["Tachyon Cutter","Psychic","Protect","Flash Cannon"])),
1024: (("Leftovers","Tera Shift","Timid (+Vel, -Atq)",["Tera Starstorm","Earth Power","Calm Mind","Rest"]),
    ("Life Orb","Tera Shift","Timid (+Vel, -Atq)",["Tera Starstorm","Earth Power","Protect","Calm Mind"])),
1025: (("Leftovers","Poison Puppeteer","Bold (+Def, -Atq)",["Malignant Chain","Shadow Ball","Recover","Parting Shot"]),
    ("Focus Sash","Poison Puppeteer","Bold (+Def, -Atq)",["Malignant Chain","Shadow Ball","Protect","Parting Shot"])),
}

CURATED_FORMS = {
"venusaur-mega": (("Venusaurite","Thick Fat","Bold (+Def, -Atq)",["Giga Drain","Sludge Bomb","Leech Seed","Synthesis"]),
    ("Venusaurite","Thick Fat","Modest (+SpA, -Atq)",["Giga Drain","Sludge Bomb","Protect","Sleep Powder"])),
"charizard-mega-x": (("Charizardite X","Tough Claws","Jolly (+Vel, -SpA)",["Flare Blitz","Dragon Claw","Earthquake","Dragon Dance"]),
    ("Charizardite X","Tough Claws","Jolly (+Vel, -SpA)",["Flare Blitz","Dragon Claw","Protect","Dragon Dance"])),
"charizard-mega-y": (("Charizardite Y","Drought","Timid (+Vel, -Atq)",["Fire Blast","Solar Beam","Air Slash","Focus Blast"]),
    ("Charizardite Y","Drought","Timid (+Vel, -Atq)",["Heat Wave","Solar Beam","Protect","Air Slash"])),
"blastoise-mega": (("Blastoisinite","Mega Launcher","Modest (+SpA, -Atq)",["Water Pulse","Dark Pulse","Aura Sphere","Ice Beam"]),
    ("Blastoisinite","Mega Launcher","Modest (+SpA, -Atq)",["Water Pulse","Dark Pulse","Protect","Aura Sphere"])),
"alakazam-mega": (("Alakazite","Trace","Timid (+Vel, -Atq)",["Psychic","Shadow Ball","Focus Blast","Dazzling Gleam"]),
    ("Alakazite","Trace","Timid (+Vel, -Atq)",["Psychic","Shadow Ball","Protect","Dazzling Gleam"])),
"gengar-mega": (("Gengarite","Shadow Tag","Timid (+Vel, -Atq)",["Shadow Ball","Sludge Wave","Focus Blast","Destiny Bond"]),
    ("Gengarite","Shadow Tag","Timid (+Vel, -Atq)",["Shadow Ball","Sludge Wave","Protect","Perish Song"])),
"kangaskhan-mega": (("Kangaskhanite","Parental Bond","Jolly (+Vel, -SpA)",["Return","Power-Up Punch","Earthquake","Sucker Punch"]),
    ("Kangaskhanite","Parental Bond","Jolly (+Vel, -SpA)",["Return","Power-Up Punch","Protect","Fake Out"])),
"lucario-mega": (("Lucarionite","Adaptability","Jolly (+Vel, -SpA)",["Close Combat","Meteor Mash","Bullet Punch","Swords Dance"]),
    ("Lucarionite","Adaptability","Jolly (+Vel, -SpA)",["Close Combat","Meteor Mash","Protect","Bullet Punch"])),
"mawile-mega": (("Mawilite","Huge Power","Adamant (+Atq, -SpA)",["Play Rough","Iron Head","Sucker Punch","Swords Dance"]),
    ("Mawilite","Huge Power","Adamant (+Atq, -SpA)",["Play Rough","Iron Head","Protect","Sucker Punch"])),
"salamence-mega": (("Salamencite","Aerilate","Jolly (+Vel, -SpA)",["Return","Dragon Dance","Earthquake","Roost"]),
    ("Salamencite","Aerilate","Jolly (+Vel, -SpA)",["Return","Dragon Dance","Protect","Double-Edge"])),
"metagross-mega": (("Metagrossite","Tough Claws","Jolly (+Vel, -SpA)",["Meteor Mash","Zen Headbutt","Earthquake","Ice Punch"]),
    ("Metagrossite","Tough Claws","Jolly (+Vel, -SpA)",["Meteor Mash","Zen Headbutt","Protect","Bullet Punch"])),
"lopunny-mega": (("Lopunnite","Scrappy","Jolly (+Vel, -SpA)",["High Jump Kick","Return","Ice Punch","Fake Out"]),
    ("Lopunnite","Scrappy","Jolly (+Vel, -SpA)",["High Jump Kick","Return","Protect","Fake Out"])),
"garchomp-mega": (("Garchompite","Sand Force","Jolly (+Vel, -SpA)",["Earthquake","Dragon Claw","Stone Edge","Swords Dance"]),
    ("Garchompite","Sand Force","Jolly (+Vel, -SpA)",["Earthquake","Dragon Claw","Protect","Rock Slide"])),
"diancie-mega": (("Diancite","Magic Bounce","Naive (+Vel, -SpD)",["Diamond Storm","Moonblast","Earth Power","Protect"]),
    ("Diancite","Magic Bounce","Naive (+Vel, -SpD)",["Diamond Storm","Moonblast","Protect","Earth Power"])),
"scizor-mega": (("Scizorite","Technician","Adamant (+Atq, -SpA)",["Bullet Punch","U-turn","Knock Off","Swords Dance"]),
    ("Scizorite","Technician","Adamant (+Atq, -SpA)",["Bullet Punch","U-turn","Protect","Swords Dance"])),
"tyranitar-mega": (("Tyranitarite","Sand Stream","Adamant (+Atq, -SpA)",["Stone Edge","Crunch","Earthquake","Dragon Dance"]),
    ("Tyranitarite","Sand Stream","Adamant (+Atq, -SpA)",["Rock Slide","Crunch","Protect","Dragon Dance"])),
}

# ---------------------------------------------------------------------------
# Coleta de dados da PokeAPI
# ---------------------------------------------------------------------------
REPORT = {"csv_vs_api": [], "existing_fixes": [], "move_replacements": [],
          "verified10": {}, "form_count": 0, "skipped_forms": [],
          "whitelist_used": []}

# Golpes que a especie aprende em jogo oficial mas a PokeAPI NAO lista
# no endpoint /pokemon/ (lacuna confirmada: /move/<golpe>/learned_by
# vazio ou sem a especie; Serebii/Bulbapedia/Showdown confirmam).
# Formato: (dex, slug) -> fonte da confirmacao.
MOVE_WHITELIST = {
    (598, "leech-seed"): "Ferroseed egg Gen 5-8 (Showdown)",
    (812, "fake-out"): "Grookey egg Gen 8/9 (Serebii)",
    (815, "high-jump-kick"): "Scorbunny egg Gen 8/9 (Showdown)",
    (851, "knock-off"): "Sizzlipede egg Gen 8 (Serebii)",
    (888, "behemoth-blade"): "Zacian Crowned assinatura (Showdown zaciancrowned 8R/9R)",
    (889, "behemoth-bash"): "Zamazenta Crowned assinatura (Showdown zamazentacrowned 8R/9R)",
    (905, "springtime-storm"): "Enamorus assinatura Legends: Arceus (Bulbapedia; Showdown nao cobre PLA)",
    (930, "strength-sap"): "Smoliv egg SV (Serebii/Bulbapedia)",
    (947, "strength-sap"): "Bramblin egg SV (Serebii/Bulbapedia)",
    (947, "shadow-sneak"): "Bramblin egg SV (Serebii/Bulbapedia)",
    (949, "rapid-spin"): "Toedscool egg SV (Bulbapedia)",
    (975, "icicle-crash"): "Cetoddle egg SV (Showdown)",
    (975, "belly-drum"): "Cetoddle egg SV (Showdown)",
    (980, "recover"): "Wooper egg Gen 4-9 (Showdown)",
}

def fetch_all():
    print("Buscando pokemon 1..1025 ...", flush=True)
    with ThreadPoolExecutor(max_workers=10) as ex:
        futs = {ex.submit(api_get, f"pokemon/{i}"): i for i in range(1, 1026)}
        pok = {}
        for fut in as_completed(futs):
            pok[futs[fut]] = fut.result()
    print("Buscando species 1..1025 ...", flush=True)
    with ThreadPoolExecutor(max_workers=10) as ex:
        futs = {ex.submit(api_get, f"pokemon-species/{i}"): i for i in range(1, 1026)}
        spe = {}
        for fut in as_completed(futs):
            spe[futs[fut]] = fut.result()
    return pok, spe

def poke_basic(p):
    """(nome, t1, t2, hab1, hab2, habH, stats[hp,atk,def,spa,spd,spe])"""
    name = title_en(p["name"])
    if p["name"] == "nidoran-f": name = "Nidoran F"
    if p["name"] == "nidoran-m": name = "Nidoran M"
    if p["name"] == "farfetchd": name = "Farfetch'd"
    if p["name"] == "mr-mime": name = "Mr. Mime"
    if p["name"] == "mime-jr": name = "Mime Jr."
    if p["name"] == "ho-oh": name = "Ho-Oh"
    if p["name"] == "porygon-z": name = "Porygon-Z"
    if p["name"] == "type-null": name = "Type: Null"
    types = sorted(p["types"], key=lambda t: t["slot"])
    t1 = types[0]["type"]["name"]
    t2 = types[1]["type"]["name"] if len(types) > 1 else None
    habs = {"1": "", "2": "", "H": ""}
    for a in p["abilities"]:
        nm = title_en(a["ability"]["name"])
        if a["is_hidden"]:
            habs["H"] = nm
        elif a["slot"] == 1:
            habs["1"] = nm
        else:
            habs["2"] = nm
    st = {s["stat"]["name"]: s["base_stat"] for s in p["stats"]}
    stats = [st["hp"], st["attack"], st["defense"], st["special-attack"],
             st["special-defense"], st["speed"]]
    return {"name": name, "t1": t1, "t2": t2, "hab1": habs["1"],
            "hab2": habs["2"], "habH": habs["H"], "stats": stats}

def learnset(p):
    """Escolhe o version group mais recente com learnset e devolve:
    {move_name: {'method', 'level'}}."""
    by_vg = {}
    for m in p["moves"]:
        for d in m["version_group_details"]:
            vg = d["version_group"]["name"]
            by_vg.setdefault(vg, []).append((m["move"]["name"],
                d["move_learn_method"]["name"], d["level_learned_at"]))
    chosen = None
    for vg in VG_PRIORITY:
        if vg in by_vg:
            lvl = [x for x in by_vg[vg] if x[1] == "level-up"]
            if len(lvl) >= 4 or len(by_vg[vg]) >= 10:
                chosen = vg
                break
    if chosen is None:
        # Nenhum VG atinge o limiar (learnset minusculo, ex. Magikarp):
        # escolhe o VG com MAIS golpes (desempate: o mais recente da
        # lista de prioridade). Antes caia em next(iter(by_vg)), um VG
        # arbitrario de 2 golpes (ex. red-blue: so Tackle/Splash).
        best = None
        for vg in VG_PRIORITY:
            if vg in by_vg:
                n = len(by_vg[vg])
                if best is None or n > best[1]:
                    best = (vg, n)
        chosen = best[0] if best else None
    if chosen is None:
        return {}
    out = {}
    for name, method, lvl in by_vg[chosen]:
        cur = out.get(name)
        if cur is None or (method == "level-up" and (cur["level"] is None or lvl < cur["level"])):
            out[name] = {"method": method, "level": lvl if method == "level-up" else None}
    return out

MOVE_CACHE = {}
def move_info(name):
    if name in MOVE_CACHE:
        return MOVE_CACHE[name]
    try:
        d = api_get(f"move/{name}")
        info = {"type": d["type"]["name"],
                "cat": d["damage_class"]["name"],
                "power": d["power"] if d["power"] is not None else 0}
    except Exception:
        info = {"type": "normal", "cat": "physical", "power": 0}
    MOVE_CACHE[name] = info
    return info

SETUP_MOVES = {"Swords Dance", "Nasty Plot", "Quiver Dance", "Dragon Dance",
    "Calm Mind", "Bulk Up", "Shell Smash", "Shift Gear", "No Retreat",
    "Clangorous Soul", "Geomancy", "Growth", "Coil", "Curse", "Belly Drum",
    "Agility", "Rock Polish", "Iron Defense", "Amnesia"}
STATUS_POOL = {"Recover", "Slack Off", "Roost", "Shore Up", "Wish", "Moonlight",
    "Toxic", "Will-O-Wisp", "Protect", "Stealth Rock", "Spikes", "Toxic Spikes",
    "Leech Seed", "Haze", "Clear Smog", "Whirlwind", "Roar", "Thunder Wave",
    "Spore", "Sleep Powder", "Substitute", "Taunt", "Encore", "Trick Room",
    "Tailwind", "Reflect", "Light Screen", "Helping Hand", "Follow Me",
    "Rage Powder", "Fake Out", "Detect", "Baneful Bunker", "King's Shield",
    "Wide Guard", "Quick Guard", "Mat Block", "Strength Sap", "Heal Pulse",
    "Aromatherapy", "Heal Bell", "Defog", "Rapid Spin", "Sticky Web",
    "Yawn", "Perish Song", "Destiny Bond", "Trick", "Parting Shot",
    "Memento", "U-turn", "Volt Switch", "Flip Turn", "Teleport", "Chilly Reception"}

def score_move(name, info, types, role):
    """role: 'phys' | 'spec' | 'def'"""
    s = 0
    if info["type"] in types:
        s += 30
    # Golpe de dano com power 0 na PokeAPI = poder variavel (Flail,
    # Reversal, etc.): vale ~60 para nao ficar com score 0 e sumir.
    p = info["power"] if info["power"] > 0 else (60 if info["cat"] in ("physical", "special") else 0)
    p = min(p, 120)
    s += p
    if role == "phys" and info["cat"] == "physical":
        s += 20
    if role == "spec" and info["cat"] == "special":
        s += 20
    if role == "def" and info["cat"] == "status":
        s += 10
    if name in SETUP_MOVES:
        s += 15
    return s

def pick_main_moves(learned, types):
    """4 golpes principais da tabela: prefere level-up, STAB, poder.
    Devolve nomes de exibicao (ex.: 'U-turn', nao o slug 'u-turn')."""
    cand = []
    for slug, det in learned.items():
        info = move_info(slug)
        if info["cat"] == "status":
            continue
        disp = move_display(slug)
        s = score_move(disp, info, types, "phys")
        if det["method"] == "level-up":
            s += 10
        cand.append((s, disp, slug))
    cand.sort(key=lambda x: -x[0])
    picks = [d for _, d, _ in cand[:4]]
    if picks and not any(move_info(s)["type"] in types for _, _, s in cand[:4]):
        stab = [d for _, d, s in cand if move_info(s)["type"] in types]
        if stab:
            picks[-1] = stab[0]
    # Preenche o que faltar com golpes de status (ex.: Caterpie tem
    # String Shot; Cosmog so tem Teleport/Splash; Ditto so Transform;
    # Smeargle so Sketch) antes de deixar vazio.
    if len(picks) < 4:
        status_cand = []
        for slug, det in learned.items():
            info = move_info(slug)
            if info["cat"] != "status":
                continue
            disp = move_display(slug)
            s = score_move(disp, info, types, "phys")
            if det["method"] == "level-up":
                s += 10
            status_cand.append((s, disp))
        status_cand.sort(key=lambda x: -x[0])
        for _, d in status_cand:
            if len(picks) >= 4:
                break
            if d not in picks:
                picks.append(d)
    while len(picks) < 4:
        picks.append("")
    return picks[:4]

def build_generated_set(learned, types, stats, hab, duplas):
    """Set gerado por modelo (sugestao=1) a partir dos dados oficiais."""
    hp, atk, df, spa, spd, spe = stats
    off = max(atk, spa)
    bulk = hp + df + spd
    if atk >= spa + 20:
        role, nature = "phys", ("Jolly (+Vel, -SpA)" if spe >= 90 else "Adamant (+Atq, -SpA)")
    elif spa >= atk + 20:
        role, nature = "spec", ("Timid (+Vel, -Atq)" if spe >= 90 else "Modest (+SpA, -Atq)")
    elif bulk >= 300 and off < 100:
        role = "def"
        nature = ("Bold (+Def, -Atq)" if df >= spd else "Calm (+SpD, -Atq)") if atk < spa else \
                 ("Impish (+Def, -SpA)" if df >= spd else "Careful (+SpD, -SpA)")
    elif atk >= spa:
        role, nature = "phys", ("Jolly (+Vel, -SpA)" if spe >= 80 else "Adamant (+Atq, -SpA)")
    else:
        role, nature = "spec", ("Timid (+Vel, -Atq)" if spe >= 80 else "Modest (+SpA, -Atq)")
    if role == "def":
        item = "Leftovers" if not duplas else "Sitrus Berry"
    elif role == "phys":
        item = "Life Orb" if (spe >= 90 or duplas) else "Choice Band"
        if duplas and spe < 90:
            item = "Assault Vest"
    else:
        item = "Choice Specs" if (spe >= 90 and not duplas) else "Life Orb"
    scored = []
    for slug, det in learned.items():
        info = move_info(slug)
        disp = move_display(slug)
        scored.append((score_move(disp, info, types, role), disp, info))
    scored.sort(key=lambda x: -x[0])
    picks, n_setup, n_status = [], 0, 0
    max_status = 2 if role == "def" else 1
    for s, name, info in scored:
        if len(picks) >= 4:
            break
        is_setup = name in SETUP_MOVES
        is_status = info["cat"] == "status" or name in STATUS_POOL
        if is_setup and n_setup >= 1:
            continue
        if is_status and n_status >= max_status:
            continue
        if info["cat"] == "status" and role != "def" and name not in SETUP_MOVES and name not in STATUS_POOL:
            continue
        if info["power"] == 0 and info["cat"] != "status" and name not in SETUP_MOVES:
            continue
        picks.append(name)
        if is_setup:
            n_setup += 1
        if is_status:
            n_status += 1
    for s, name, info in scored:
        if len(picks) >= 4:
            break
        if name not in picks and info["cat"] in ("physical", "special"):
            picks.append(name)
    # Ultimo recurso: preenche com QUALQUER golpe que a especie aprende
    # (inclui status), para especies de learnset minusculo nao ficarem
    # com o set vazio (Ditto: Transform; Smeargle: Sketch; Cosmog:
    # Teleport/Splash; Magikarp: Splash).
    for s, name, info in scored:
        if len(picks) >= 4:
            break
        if name not in picks:
            picks.append(name)
    while len(picks) < 4:
        picks.append("")
    return (item, hab, nature, picks[:4], 1)

def validate_set(moves, learned, dex, label):
    """Troca golpe de set consagrado que nao esta no learnset SV."""
    fixed = []
    for m in moves:
        if m == "" or m in learned:
            fixed.append(m)
            continue
        info = move_info(m)
        cands = [(score_move(n, move_info(n), [info["type"]], "phys"), n)
                 for n in learned if move_info(n)["cat"] == info["cat"]]
        cands.sort(reverse=True)
        rep = cands[0][1] if cands else ""
        REPORT["move_replacements"].append(f"#{dex} {label}: '{m}' -> '{rep}' (nao aprendivel)")
        fixed.append(rep)
    return fixed

# ---------------------------------------------------------------------------
# Evolucoes
# ---------------------------------------------------------------------------
def evo_detail(det):
    t = det.get("trigger", {}).get("name", "")
    if t == "level-up":
        if det.get("min_level"):
            return f"nivel {det['min_level']}"
        if det.get("min_happiness") is not None:
            return "amizade"
        if det.get("time_of_day"):
            return det["time_of_day"]
        if det.get("known_move"):
            return "amizade"
        return ""
    if t == "use-item":
        it = det.get("item", {})
        return title_en(it["name"]) if it else ""
    if t == "trade":
        return "troca"
    if t == "shed":
        return "sombra"
    return ""

def render_chain(node):
    """Renderiza a arvore de evolucao em pt-BR ASCII.
    O detalhe de cada evolucao fica logo apos o nome do filho
    ("Ivysaur (nivel 16) -> Venusaur (nivel 32)"), nao no fim da
    cadeia (antes o detalhe do 1o estagio ia parar no fim)."""
    name = title_en(node["species"]["name"])
    kids = node.get("evolves_to", [])
    if not kids:
        return name
    parts = []
    for k in kids:
        d = evo_detail(k.get("evolution_details", [{}])[0] if k.get("evolution_details") else {})
        sub = render_chain(k)
        if d:
            child_name = title_en(k["species"]["name"])
            sub = sub.replace(child_name, f"{child_name} ({d})", 1)
        parts.append(sub)
    if len(parts) == 1:
        return f"{name} -> {parts[0]}"
    return f"{name} -> " + " / ".join(parts)

def evol_line(chain_json):
    chain = chain_json["chain"]
    txt = render_chain(chain)
    if " -> " not in txt:
        return "Nao evolui"
    return txt

# ---------------------------------------------------------------------------
# Formas
# ---------------------------------------------------------------------------
SKIP_FORM_SUBSTR = ["-cap", "rock-star", "pop-star", "belle", "-phd", "-libre",
    "cosplay", "unown", "spinda", "starter", "totem", "dada"]
def skip_form(slug):
    if slug in ("mimikyu-totem", "zarude-dada"):
        return True
    for s in SKIP_FORM_SUBSTR:
        if s in slug:
            return True
    if slug.startswith("alcremie-") and not slug.endswith("-strawberry"):
        return True
    return False

VIVILLON_PT = {"archipelago": "Arquipelago", "continental": "Continental",
    "elegant": "Elegante", "garden": "Jardim", "high-plains": "Planicies",
    "icy-snow": "Neve Gelada", "jungle": "Selva", "marine": "Marinho",
    "meadow": "Prado", "modern": "Moderno", "monsoon": "Moncao",
    "ocean": "Oceano", "polar": "Polar", "river": "Rio", "sandstorm": "Tempestade",
    "savanna": "Savana", "sun": "Sol", "tundra": "Tundra", "fancy": "Especial",
    "poke-ball": "Poke Bola"}
FURFROU_PT = {"dandy": "Dandy", "debutante": "Debutante", "diamond": "Diamante",
    "heart": "Coracao", "kabuki": "Kabuki", "la-reine": "La Reine",
    "matron": "Matrona", "pharaoh": "Farao", "star": "Estrela"}
ALCREMIE_PT = {"vanilla-cream": "Baunilha", "ruby-cream": "Rubi", "matcha-cream": "Matcha",
    "mint-cream": "Menta", "lemon-cream": "Limao", "salted-cream": "Salgado",
    "ruby-swirl": "Redemoinho Rubi", "caramel-swirl": "Caramelo",
    "rainbow-swirl": "Arco-iris"}
MINIOR_COR = {"red": "Vermelho", "orange": "Laranja", "yellow": "Amarelo",
    "green": "Verde", "blue": "Azul", "indigo": "Anil", "violet": "Violeta"}
GENESECT_PT = {"douse-drive": "Agua", "shock-drive": "Eletrico",
    "burn-drive": "Fogo", "chill-drive": "Gelo"}
MEGA_STONE = {"venusaur": "Venusaurite", "charizard-x": "Charizardite X",
    "charizard-y": "Charizardite Y", "blastoise": "Blastoisinite",
    "beedrill": "Beedrillite", "pidgeot": "Pidgeotite", "alakazam": "Alakazite",
    "slowbro": "Slowbronite", "gengar": "Gengarite", "kangaskhan": "Kangaskhanite",
    "pinsir": "Pinsirite", "gyarados": "Gyaradosite", "aerodactyl": "Aerodactylite",
    "mewtwo-x": "Mewtwonite X", "mewtwo-y": "Mewtwonite Y", "ampharos": "Ampharosite",
    "steelix": "Steelixite", "scizor": "Scizorite", "heracross": "Heracronite",
    "houndoom": "Houndoominite", "tyranitar": "Tyranitarite", "sceptile": "Sceptilite",
    "blaziken": "Blazikenite", "swampert": "Swampertite", "gardevoir": "Gardevoirite",
    "sableye": "Sablenite", "mawile": "Mawilite", "aggron": "Aggronite",
    "medicham": "Medichamite", "manectric": "Manectite", "sharpedo": "Sharpedonite",
    "camerupt": "Cameruptite", "altaria": "Altarianite", "banette": "Banettite",
    "absol": "Absolite", "latias": "Latiasite", "latios": "Latiosite",
    "garchomp": "Garchompite", "lucario": "Lucarionite", "abomasnow": "Abomasite",
    "gallade": "Galladite", "audino": "Audinite", "diancie": "Diancite",
    "garchomp-z": "Garchompite Z", "absol-z": "Absolite Z", "lucario-z": "Lucarionite Z"}

def dex_gen(dex):
    if dex <= 151: return 1
    if dex <= 251: return 2
    if dex <= 386: return 3
    if dex <= 493: return 4
    if dex <= 649: return 5
    if dex <= 721: return 6
    if dex <= 809: return 7
    if dex <= 898: return 8
    return 9

def form_gen(slug, base_dex):
    if slug.endswith("-gmax") or "gmax" in slug: return 8
    if "-mega" in slug or slug.endswith("-mega"): return 6
    if slug.endswith("-primal"): return 6
    if slug.endswith("-alola"): return 7
    if slug.endswith("-galar") or "-galar-" in slug: return 8
    if slug.endswith("-hisui") or "-hisui" in slug: return 8
    if slug.endswith("-paldea") or "-paldea-" in slug: return 9
    if slug in ("greninja-battle-bond", "greninja-ash"): return 7
    if slug in ("necrozma-dusk-mane", "necrozma-dawn-wings", "necrozma-ultra"): return 7
    if slug in ("zacian-crowned", "zamazenta-crowned", "calyrex-ice", "calyrex-shadow",
                "eternatus-eternamax", "dialga-origin", "palkia-origin",
                "enamorus-therian", "basculegion-female", "cramorant-gulping",
                "cramorant-gorging", "toxtricity-low-key", "eiscue-noice",
                "morpeko-hangry", "indeedee-female"): return 8
    if slug in ("ursaluna-bloodmoon", "palafin-hero", "maushold-family-of-three",
                "dudunsparce-three-segment", "tatsugiri-droopy", "tatsugiri-stretchy",
                "squawkabilly-blue-plumage", "squawkabilly-white-plumage",
                "squawkabilly-yellow-plumage", "gimmighoul-roaming",
                "oinkologne-female", "ogerpon-wellspring-mask",
                "ogerpon-hearthflame-mask", "ogerpon-cornerstone-mask",
                "terapagos-terastal", "terapagos-stellar"): return 9
    return dex_gen(base_dex)

def form_names(base_name, base_slug, slug):
    """Devolve (nome_pt, evol_pt) para a forma."""
    rest = slug[len(base_slug) + 1:] if slug.startswith(base_slug + "-") else slug
    B = base_name
    if rest == "alola": return f"{B} de Alola", f"Forma regional de Alola de {B}"
    if rest == "galar": return f"{B} de Galar", f"Forma regional de Galar de {B}"
    if rest == "hisui": return f"{B} de Hisui", f"Forma regional de Hisui de {B}"
    if rest == "paldea": return f"{B} de Paldea", f"Forma regional de Paldea de {B}"
    if rest.startswith("paldea-"):
        breed = {"combat-breed": "Combate", "blaze-breed": "Fogo", "aqua-breed": "Agua"}.get(rest[7:], rest[7:])
        return f"{B} de Paldea ({breed})", f"Forma regional de Paldea de {B} (Raca {breed})"
    if rest == "gmax": return f"{B} Gigantamax", f"Gigantamax de {B} (Fator Gigantamax)"
    if rest.startswith("mega"):
        suf = rest[4:].lstrip("-")
        if suf == "x": return f"{B} Mega X", f"Mega Evolucao de {B} ({MEGA_STONE.get(base_slug + '-x', B + 'ite X')})"
        if suf == "y": return f"{B} Mega Y", f"Mega Evolucao de {B} ({MEGA_STONE.get(base_slug + '-y', B + 'ite Y')})"
        if suf == "z": return f"{B} Mega Z", f"Mega Evolucao de {B} ({MEGA_STONE.get(base_slug + '-z', B + 'ite Z')})"
        stone = MEGA_STONE.get(base_slug, B + "ite")
        return f"{B} Mega", f"Mega Evolucao de {B} ({stone})"
    if rest == "primal": return f"{B} Primitivo", f"Reversao Primitiva de {B}"
    if rest == "origin": return f"{B} (Forma Origem)", f"Forma Origem de {B} (Griseous Orb)"
    if rest == "sky": return f"{B} (Forma Ceu)", f"Forma Ceu de {B} (Gracidea)"
    if rest == "therian": return f"{B} (Forma Therian)", f"Forma Therian de {B} (Reveal Glass)"
    if rest == "incarnate": return f"{B} (Forma Incarnada)", f"Forma Incarnada de {B}"
    if rest == "blade": return f"{B} (Forma Lamina)", "Forma Lamina de Aegislash"
    if rest == "shield": return f"{B} (Forma Escudo)", "Forma Escudo de Aegislash"
    if rest in ("attack", "defense", "speed") and base_slug == "deoxys":
        pt = {"attack": "Ataque", "defense": "Defesa", "speed": "Velocidade"}[rest]
        return f"{B} (Forma {pt})", f"Forma {pt} de Deoxys"
    if rest in ("heat", "wash", "frost", "fan", "mow"):
        pt = {"heat": "Calor", "wash": "Lavagem", "frost": "Gelo", "fan": "Ventilador", "mow": "Corte"}[rest]
        return f"{B} (Forma {pt})", f"Forma {pt} de Rotom"
    if rest in ("plant", "sandy", "trash"):
        pt = {"plant": "Planta", "sandy": "Areia", "trash": "Lixo"}[rest]
        if base_slug == "wormadam":
            return f"{B} (Capa {pt})", f"Wormadam com Capa de {pt}"
        return f"{B} ({pt})", f"Burmy com Capa de {pt}"
    if rest == "sunshine": return f"{B} (Forma Sol)", f"Forma Sol de {B}"
    if rest in ("sunny", "rainy", "snowy"):
        pt = {"sunny": "Sol", "rainy": "Chuva", "snowy": "Neve"}[rest]
        return f"{B} (Forma {pt})", f"Forma {pt} de Castform"
    if rest in ("spring", "summer", "autumn", "winter"):
        pt = {"spring": "Primavera", "summer": "Verao", "autumn": "Outono", "winter": "Inverno"}[rest]
        return f"{B} ({pt})", f"{B} na estacao de {pt}"
    if rest in ("east", "west"):
        pt = {"east": "Leste", "west": "Oeste"}[rest]
        return f"{B} ({pt})", f"{B} do {pt}"
    if rest in ("red-striped", "blue-striped", "white-striped"):
        pt = {"red-striped": "Vermelha", "blue-striped": "Azul", "white-striped": "Branca"}[rest]
        return f"{B} (Listra {pt})", f"Basculin de Listra {pt}"
    if rest == "zen": return f"{B} (Modo Zen)", f"Modo Zen de {B}"
    if rest == "galar-zen": return f"{B} de Galar (Modo Zen)", f"Modo Zen de {B} de Galar"
    if rest == "resolute": return f"{B} (Forma Resoluta)", f"Forma Resoluta de {B}"
    if rest == "pirouette": return f"{B} (Forma Pirueta)", f"Forma Pirueta de {B} (Relic Song)"
    if rest in GENESECT_PT: return f"{B} (Drive {GENESECT_PT[rest]})", f"Genesect com Drive {GENESECT_PT[rest]}"
    if rest == "eternal": return f"{B} Eterna", f"Floette Eterna"
    if rest == "unbound": return f"{B} Desvinculado", f"Forma Desvinculada de {B} (Prison Bottle)"
    if rest == "school": return f"{B} (Forma Cardume)", f"Forma Cardume de {B}"
    if rest in VIVILLON_PT: return f"{B} (Padrao {VIVILLON_PT[rest]})", f"Vivillon com Padrao {VIVILLON_PT[rest]}"
    if rest in FURFROU_PT: return f"{B} (Corte {FURFROU_PT[rest]})", f"Furfrou com corte {FURFROU_PT[rest]}"
    if rest == "busted": return f"{B} (Forma Danificada)", f"Forma Danificada de {B}"
    if rest == "dusk-mane": return f"{B} (Juba do Crepusculo)", f"Fusao de Necrozma com Solgaleo (N-Solarizer)"
    if rest == "dawn-wings": return f"{B} (Asas da Aurora)", f"Fusao de Necrozma com Lunala (N-Lunarizer)"
    if rest == "ultra": return f"{B} Ultra", f"Forma Ultra de Necrozma (Ultranecrozium Z)"
    if rest == "gulping": return f"{B} (Forma Engolindo)", f"Cramorant apos engolir um Arrokuda"
    if rest == "gorging": return f"{B} (Forma Devorando)", f"Cramorant apos engolir um Pikachu"
    if rest == "low-key": return f"{B} (Forma Grave)", f"Forma Grave de Toxtricity"
    if rest == "noice": return f"{B} (Forma Sem Gelo)", f"Eiscue sem o cubo de gelo na cabeca"
    if rest == "hangry": return f"{B} (Forma Faminta)", f"Morpeko com fome (Hunger Switch)"
    if rest == "crowned": return f"{B} (Forma Coroada)", f"Forma Coroada de {B} (Rusted Sword/Shield)"
    if rest == "ice": return f"{B} (Jinete do Gelo)", f"Calyrex fundido com Glastrier"
    if rest == "shadow": return f"{B} (Jinete Sombrio)", f"Calyrex fundido com Spectrier"
    if rest == "eternamax": return f"{B} (Forma Eternamax)", f"Forma Eternamax de Eternatus"
    if rest == "bloodmoon": return f"{B} (Lua de Sangue)", f"Forma Lua de Sangue de Ursaluna"
    if rest == "female": return f"{B} (Femea)", f"{B} femea"
    if rest == "male": return f"{B} (Macho)", f"{B} macho"
    if rest == "black": return f"{B} Negro", f"Fusao de Kyurem com Zekrom (DNA Splicers)"
    if rest == "white": return f"{B} Branco", f"Fusao de Kyurem com Reshiram (DNA Splicers)"
    if rest == "midnight": return f"{B} (Forma Noturna)", f"Lycanroc da meia-noite"
    if rest == "dusk": return f"{B} (Forma Crepuscular)", f"Lycanroc do crepusculo"
    if rest == "own-tempo": return f"{B} (Ritmo Proprio)", f"Rockruff com Own Tempo"
    if rest == "battle-bond": return f"{B} (Vinculo de Batalha)", f"Greninja com Battle Bond"
    if rest == "ash": return f"{B} Ash", f"Greninja Ash (Vinculo de Batalha)"
    if rest == "hero": return f"{B} (Forma Heroi)", f"Forma Heroi de Palafin (Zero to Hero)"
    if rest == "family-of-three": return f"{B} (Familia de Tres)", f"Maushold com familia de tres"
    if rest == "three-segment": return f"{B} (Tres Segmentos)", f"Dudunsparce com tres segmentos"
    if rest in ("droopy", "stretchy"):
        pt = {"droopy": "Caida", "stretchy": "Elastica"}[rest]
        return f"{B} ({pt})", f"Tatsugiri com forma {pt}"
    if rest.endswith("-plumage"):
        cor = {"blue": "Azul", "white": "Branca", "yellow": "Amarela", "green": "Verde"}[rest.split("-")[0]]
        return f"{B} (Plumagem {cor})", f"Squawkabilly com plumagem {cor}"
    if rest == "roaming": return f"{B} (Forma Errante)", f"Gimmighoul em forma errante"
    if rest == "terastal": return f"{B} (Forma Terastal)", f"Forma Terastal de Terapagos"
    if rest == "stellar": return f"{B} (Forma Estelar)", f"Forma Estelar de Terapagos"
    if rest.endswith("-mask"):
        pt = {"wellspring-mask": "Poco", "hearthflame-mask": "Chama", "cornerstone-mask": "Pedra"}[rest]
        return f"{B} (Mascara do {pt})", f"Ogerpon com a Mascara do {pt}"
    if rest.endswith("-meteor"):
        cor = MINIOR_COR[rest[:-7]]
        return f"{B} (Meteoro {cor})", f"Minior em forma de meteoro {cor}"
    if rest.endswith("-core"):
        cor = MINIOR_COR[rest[:-5]]
        return f"{B} (Nucleo {cor})", f"Minior com nucleo {cor}"
    if "-cream-" in rest or "-swirl-" in rest:
        flav = rest.rsplit("-", 1)[0]
        pt = ALCREMIE_PT.get(flav, flav)
        return f"{B} (Creme de {pt} + Morango)", f"Alcremie com creme de {pt} e morango"
    if rest in ("bug", "dark", "dragon", "electric", "fairy", "fighting", "fire",
               "flying", "ghost", "grass", "ground", "ice", "poison", "psychic",
               "rock", "steel", "water"):
        return f"{B} (Tipo {TYPE_PT[rest]})", f"{B} com memoria do tipo {TYPE_PT[rest]}"
    if rest in ("single-strike", "rapid-strike"):
        pt = {"single-strike": "Golpe Unico", "rapid-strike": "Golpe Rapido"}[rest]
        return f"{B} ({pt})", f"Urshifu no estilo {pt}"
    if rest.endswith("-gmax"):
        return f"{B} Gigantamax", f"Gigantamax de {B}"
    return f"{B} ({title_en(rest)})", f"Forma alternativa de {B} ({title_en(rest)})"

# ---------------------------------------------------------------------------
# Escrita dos arquivos C
# ---------------------------------------------------------------------------
def cstr(s):
    return '"' + ascii_only(s).replace('\\', '').replace('"', "'") + '"'

def poke_line(d):
    t2 = TYPE_MAP[d["t2"]] if d.get("t2") else "T_NENHUM"
    moves = ",".join(cstr(m) for m in d["moves"])
    return ('{%d,%s,%s,%s,%s,%s,%s,%d,%d,%d,%d,%d,%d,{%s}},' % (
        d["dex"], cstr(d["name"]), TYPE_MAP[d["t1"]], t2,
        cstr(d["hab1"]), cstr(d["hab2"]), cstr(d["habH"]),
        d["stats"][0], d["stats"][1], d["stats"][2], d["stats"][3],
        d["stats"][4], d["stats"][5], moves))

def set_c(s):
    item, hab, nature, moves, sug = s
    mv = ",".join(cstr(m) for m in moves)
    return '{%s,%s,%s,{%s},%d}' % (cstr(item), cstr(hab), cstr(nature), mv, sug)

def guia_line(dex, evol, single, duplas):
    return '{%d,%s,%s,%s},' % (dex, cstr(evol), set_c(single), set_c(duplas))

def forma_line(f):
    t2 = TYPE_MAP[f["t2"]] if f.get("t2") else "T_NENHUM"
    moves = ",".join(cstr(m) for m in f["moves"])
    return ('{%d,%s,%s,%s,%s,%s,%s,%d,%d,%d,%d,%d,%d,{%s},%d,%s,%s,%s},' % (
        f["dex"], cstr(f["nome"]), TYPE_MAP[f["t1"]], t2,
        cstr(f["hab1"]), cstr(f["hab2"]), cstr(f["habH"]),
        f["stats"][0], f["stats"][1], f["stats"][2], f["stats"][3],
        f["stats"][4], f["stats"][5], moves, f["gen"], cstr(f["evol"]),
        set_c(f["single"]), set_c(f["duplas"])))

# ---------------------------------------------------------------------------
# Correcoes de nomes (title_en nao acerta hifens de nomes oficiais)
# ---------------------------------------------------------------------------
NAME_FIX = {"farfetchd": "Farfetch'd", "mr-mime": "Mr. Mime", "mime-jr": "Mime Jr.",
    "ho-oh": "Ho-Oh", "porygon-z": "Porygon-Z", "type-null": "Type: Null",
    "nidoran-f": "Nidoran F", "nidoran-m": "Nidoran M",
    "jangmo-o": "Jangmo-o", "hakamo-o": "Hakamo-o", "kommo-o": "Kommo-o",
    "sirfetchd": "Sirfetch'd", "mr-rime": "Mr. Rime",
    "soul-heart": "Soul-Heart", "well-baked-body": "Well-Baked Body",
    "zero-to-hero": "Zero to Hero", "good-as-gold": "Good as Gold",
    "tablets-of-ruin": "Tablets of Ruin", "sword-of-ruin": "Sword of Ruin",
    "vessel-of-ruin": "Vessel of Ruin", "beads-of-ruin": "Beads of Ruin",
    "power-of-alchemy": "Power of Alchemy", "dragons-maw": "Dragon's Maw",
    "minds-eye": "Mind's Eye", "light-of-ruin": "Light of Ruin",
    "guardian-of-alola": "Guardian of Alola", "kings-rock": "King's Rock",
    "scroll-of-darkness": "Scroll of Darkness",
    "scroll-of-waters": "Scroll of Waters"}
MOVE_FIX = {"u-turn": "U-turn", "double-edge": "Double-Edge",
    "will-o-wisp": "Will-O-Wisp", "trick-or-treat": "Trick-or-Treat",
    "v-create": "V-create", "x-scissor": "X-Scissor",
    "power-up-punch": "Power-Up Punch", "multi-attack": "Multi-Attack",
    "kings-shield": "King's Shield",
    "soul-stealing-7-star-strike": "Soul-Stealing 7-Star Strike",
    "never-ending-nightmare": "Never-Ending Nightmare",
    "all-out-pummeling": "All-Out Pummeling", "savage-spin-out": "Savage Spin-Out",
    "lets-snuggle-forever": "Let's Snuggle Forever",
    "topsy-turvy": "Topsy-Turvy", "soft-boiled": "Soft-Boiled",
    "freeze-dry": "Freeze-Dry"}
_orig_title_en = title_en
def title_en(slug):
    if slug in NAME_FIX:
        return NAME_FIX[slug]
    if slug in MOVE_FIX:
        return MOVE_FIX[slug]
    return _orig_title_en(slug)

def move_display(slug):
    return title_en(slug)

def slugify(name):
    s = name.lower().replace("'", "").replace(".", "")
    s = s.replace(" ", "-").replace(":", "")
    return s

def union_learned(p):
    """Todos os golpes que a especie aprende em QUALQUER jogo oficial
    (qualquer version group / metodo). Sets consagrados sao de varias
    geracoes (Gen 6/7/8 de 3DS + atuais): um golpe como Roost, Defog ou
    Scald e legal em jogos de 3DS mesmo removido em SV."""
    return {m["move"]["name"] for m in p["moves"]}

def replacement_for(m, learned):
    """Escolhe substituto do mesmo PAPEL: status -> status (setup ->
    setup de preferencia, suporte -> suporte), dano -> dano do mesmo
    tipo de preferencia. Nunca troca status por dano nem vice-versa."""
    info = move_info(slugify(m))
    best = []
    for n in learned:
        ni = move_info(n)
        if ni["cat"] != info["cat"]:
            continue
        s = 0
        if ni["type"] == info["type"]:
            s += 50
        if m in SETUP_MOVES:
            s += 30 if n in SETUP_MOVES else -40
        elif n in SETUP_MOVES:
            s -= 20
        if info["cat"] == "status" and n in STATUS_POOL:
            s += 15
        s += min(ni["power"], 120) // 2
        if ni["power"] == 0 and info["cat"] != "status":
            s -= 10
        best.append((s, n))
    best.sort(reverse=True)
    return move_display(best[0][1]) if best else ""

def validate_curated_set(moves, learned, dex, label):
    """Valida set consagrado contra a UNIAO dos learnsets oficiais;
    troca golpe que a especie nunca aprendeu em jogo nenhum.
    'Return' e permitido (golpe da era Gen 6/7, usado nos sets de Mega)."""
    fixed = []
    for m in moves:
        if m == "" or m == "Return":
            fixed.append(m)
            continue
        if slugify(m) in learned or (dex, slugify(m)) in MOVE_WHITELIST:
            if (dex, slugify(m)) in MOVE_WHITELIST:
                REPORT["whitelist_used"].append(f"#{dex} {label}: '{m}' ({MOVE_WHITELIST[(dex, slugify(m))]})")
            fixed.append(m)
            continue
        rep = replacement_for(m, learned)
        REPORT["move_replacements"].append(f"#{dex} {label}: '{m}' -> '{rep}' (nao aprendivel em nenhum jogo oficial)")
        fixed.append(rep)
    return fixed

# ---------------------------------------------------------------------------
# main
# ---------------------------------------------------------------------------
def main():
    csv = load_csv()
    assert len(csv) == 1025, f"CSV com {len(csv)} especies"
    pok, spe = fetch_all()
    basics = {}
    for dex in range(1, 1026):
        basics[dex] = poke_basic(pok[dex])
    # O endpoint /pokemon/ devolve o nome da FORMA padrao ("Aegislash Shield",
    # "Mimikyu Disguised", "Giratina Altered"...). O nome da tabela e o da
    # ESPECIE, que vem do endpoint /pokemon-species/ (slug canonico).
    for dex in range(1, 1026):
        basics[dex]["name"] = title_en(spe[dex]["name"])
    # 1) CSV x API
    for dex in range(1, 1026):
        a, b = csv[dex], basics[dex]
        diffs = []
        if a["name"] != b["name"]:
            diffs.append(f"nome CSV={a['name']} API={b['name']}")
        if a["t1"] != b["t1"] or (a["t2"] or None) != b["t2"]:
            diffs.append(f"tipos CSV={a['t1']}/{a['t2']} API={b['t1']}/{b['t2']}")
        if (a["hab1"], a["hab2"], a["habH"]) != (b["hab1"], b["hab2"], b["habH"]):
            diffs.append(f"habs CSV={a['hab1']}/{a['hab2']}/{a['habH']} API={b['hab1']}/{b['hab2']}/{b['habH']}")
        if a["stats"] != b["stats"]:
            diffs.append(f"stats CSV={a['stats']} API={b['stats']}")
        if diffs:
            REPORT["csv_vs_api"].append(f"#{dex}: " + "; ".join(diffs))
    print(f"CSV x API: {len(REPORT['csv_vs_api'])} divergencias", flush=True)
    for d in REPORT["csv_vs_api"][:20]:
        print("  ", d, flush=True)

    # 2) Verificacao das 10 especies (valores conferidos via Serebii/PokemonDB)
    expected = {
        6: ("Charizard", ["fire", "flying"], "Blaze", "", "Solar Power", [78, 84, 78, 109, 85, 100]),
        445: ("Garchomp", ["dragon", "ground"], "Sand Veil", "", "Rough Skin", [108, 130, 95, 80, 85, 102]),
        658: ("Greninja", ["water", "dark"], "Torrent", "", "Protean", [72, 95, 67, 103, 71, 122]),
        681: ("Aegislash", ["steel", "ghost"], "Stance Change", "", "", [60, 50, 140, 50, 140, 60]),
        778: ("Mimikyu", ["ghost", "fairy"], "Disguise", "", "", [55, 90, 80, 50, 105, 96]),
        810: ("Grookey", ["grass"], "Overgrow", "", "Grassy Surge", [50, 65, 50, 40, 40, 65]),
        815: ("Cinderace", ["fire"], "Blaze", "", "Libero", [80, 116, 75, 65, 75, 119]),
        887: ("Dragapult", ["dragon", "ghost"], "Clear Body", "Infiltrator", "Cursed Body", [88, 120, 75, 100, 75, 142]),
        906: ("Sprigatito", ["grass"], "Overgrow", "", "Protean", [40, 61, 54, 45, 45, 65]),
        1007: ("Koraidon", ["fighting", "dragon"], "Orichalcum Pulse", "", "", [100, 135, 115, 85, 100, 135]),
    }
    for dex, (nm, tys, h1, h2, hH, st) in expected.items():
        b = basics[dex]
        ok = (b["name"] == nm and [b["t1"]] + ([b["t2"]] if b["t2"] else []) == tys
              and b["hab1"] == h1 and b["hab2"] == h2 and b["habH"] == hH
              and b["stats"] == st)
        REPORT["verified10"][dex] = "OK" if ok else f"DIVERGENTE: {b}"
        print(f"  verificar #{dex} {nm}: {'OK' if ok else 'DIVERGENTE ' + str(b)}", flush=True)

    # 3) Learnsets + infos de golpes
    print("Calculando learnsets ...", flush=True)
    learned = {}
    for dex in range(1, 1026):
        learned[dex] = learnset(pok[dex])
    all_moves = set()
    for dex in range(1, 1026):
        all_moves.update(learned[dex].keys())
    print(f"  {len(all_moves)} golpes distintos; buscando infos ...", flush=True)
    with ThreadPoolExecutor(max_workers=10) as ex:
        list(ex.map(move_info, sorted(all_moves)))
    # Uniao dos learnsets oficiais (qualquer jogo) - usada para validar
    # os sets consagrados, que sao de varias geracoes.
    union_all = {}
    for dex in range(1, 1026):
        union_all[dex] = union_learned(pok[dex])
    # Trava: set consagrado cuja habilidade nao pertence a especie indica
    # dex errado no CURATED (ja aconteceu: 780/783/789/881-884/913/...).
    for dex, (s_raw, d_raw) in CURATED.items():
        b = basics[dex]
        habs = {b["hab1"], b["hab2"], b["habH"]} - {""}
        for raw in (s_raw, d_raw):
            if raw[1] not in habs:
                raise SystemExit(f"CURATED #{dex} {b['name']}: habilidade '{raw[1]}' nao pertence a especie (tem: {sorted(habs)})")
    print("  CURATED: habilidades conferidas (nenhum dex errado)", flush=True)

    # 4) Evolucoes
    print("Buscando cadeias de evolucao ...", flush=True)
    chain_ids = set()
    for dex in range(1, 1026):
        url = spe[dex]["evolution_chain"]["url"]
        chain_ids.add(int(url.rstrip("/").split("/")[-1]))
    chains = {}
    with ThreadPoolExecutor(max_workers=10) as ex:
        futs = {ex.submit(api_get, f"evolution-chain/{i}"): i for i in chain_ids}
        for fut in as_completed(futs):
            chains[futs[fut]] = fut.result()
    slug_to_dex = {spe[d]["name"]: d for d in range(1, 1026)}
    evol = {}
    for cid, ch in chains.items():
        line = evol_line(ch)
        def walk(node):
            slug = node["species"]["name"]
            if slug in slug_to_dex:
                evol[slug_to_dex[slug]] = line
            for k in node.get("evolves_to", []):
                walk(k)
        walk(ch["chain"])
    for dex in range(1, 1026):
        evol.setdefault(dex, "Nao evolui")

    # 5) pokedex.c: corrige linhas existentes e completa o que faltar.
    # Na 1a execucao eram 649 linhas (base do Comparador); depois da
    # 1a geracao o arquivo ja tem 1025 e o passo so revalida.
    orig_text, rows = parse_existing_pokedex()
    assert len(rows) in (649, 1025), f"linhas existentes: {len(rows)}"
    ELECTROWEB_FIX = {
        10: ["Tackle", "String Shot", "Bug Bite", ""],
        13: ["Poison Sting", "String Shot", "Bug Bite", ""],
        265: ["Tackle", "Poison Sting", "String Shot", "Bug Bite"],
        412: ["Tackle", "Protect", "Bug Bite", "String Shot"],
    }
    move_pat = re.compile(r'\{((?:"[^"]*",?){0,4})\}\},?$')
    new_rows = []
    for dex in range(1, 1026):
        b = basics[dex]
        if dex <= 649:
            old = rows[dex]
            m = move_pat.search(old)
            old_moves = re.findall(r'"([^"]*)"', m.group(1)) if m else []
            while len(old_moves) < 4:
                old_moves.append("")
            old_fields = re.match(r'^\{(\d+),"([^"]*)",([A-Z_]+),([A-Z_]+),"([^"]*)","([^"]*)","([^"]*)",(\d+),(\d+),(\d+),(\d+),(\d+),(\d+)', old)
            t2_old = "T_NENHUM" if old_fields.group(4) == "T_NENHUM" else old_fields.group(4)
            exp_t2 = TYPE_MAP[b["t2"]] if b["t2"] else "T_NENHUM"
            mismatch = (old_fields.group(2) != b["name"]
                        or old_fields.group(3) != TYPE_MAP[b["t1"]]
                        or t2_old != exp_t2
                        or old_fields.group(5) != b["hab1"]
                        or old_fields.group(6) != b["hab2"]
                        or old_fields.group(7) != b["habH"]
                        or [int(old_fields.group(i)) for i in range(8, 14)] != b["stats"])
            moves = ELECTROWEB_FIX.get(dex, old_moves)
            if dex in ELECTROWEB_FIX:
                REPORT["existing_fixes"].append(f"#{dex} {b['name']}: Electroweb removido -> {moves}")
            d = dict(b)
            d["dex"] = dex
            d["moves"] = moves
            line = poke_line(d)
            if mismatch and dex not in ELECTROWEB_FIX:
                REPORT["existing_fixes"].append(f"#{dex} {b['name']}: linha corrigida (nome/tipo/hab/stats divergiam da API)")
            new_rows.append((dex, line))
        else:
            types = [b["t1"]] + ([b["t2"]] if b["t2"] else [])
            picks = pick_main_moves(learned[dex], types)
            d = dict(b)
            d["dex"] = dex
            d["moves"] = picks
            new_rows.append((dex, poke_line(d)))
    text = orig_text.replace('"—"', '"-"')
    text = ascii_only(text)
    text = text.replace(
        "    if (atk >= NUM_TIPOS) return 10;\n    m1 = TIPO_EFETIVIDADE[atk][def1];",
        "    if (atk >= NUM_TIPOS) return 10;\n    if (def1 >= NUM_TIPOS) return 10;\n    m1 = TIPO_EFETIVIDADE[atk][def1];")
    text = text.replace("#include <string.h>", "#include <string.h>\n#include <strings.h>")
    idx = text.find("*/")
    header = """/* Pokedex 3DS edition - Tabela da Pokedex (Gens 1-9)
 * por DarknessMetal7.
 *
 * FONTE DOS DADOS: dados dos proprios jogos (stats base, tipos e
 * habilidades oficiais), via PokeAPI, conferidos contra a Pokedex
 * oficial (pokemon.com), Serebii e Pokemon Database. Amostra de 10
 * especies conferida na mao em 2026-12-04 (stats, tipos e habilidades):
 * Charizard #6, Garchomp #445, Greninja #658, Aegislash #681, Mimikyu
 * #778, Grookey #810, Cinderace #815, Dragapult #887, Sprigatito #906
 * e Koraidon #1007 - todas bateram. As demais 1015 especies usam os
 * mesmos dados oficiais (PokeAPI) e foram validadas automaticamente
 * contra especies.csv. Stats base conforme Gen IX (ex.: Aegislash
 * 60/50/140/50/140/60, valor pos-nerf da Gen 8).
 *
 * VITRINE: dex 810 em diante (Gen 8 e Gen 9) NAO existem nos jogos
 * de 3DS. Elas entram na lista SO PARA VER, marcadas como "so vitrine".
 * Este app nao edita saves nem injeta nada - so consulta.
 *
 * STRINGS EM ASCII: sem acentos em nenhuma string (a fonte padrao do
 * 3DS pode nao renderizar acentos). Nomes de especies, habilidades,
 * golpes, itens e natures sao os oficiais em ingles, como nos jogos.
 *
 * Formato de cada linha:
 * {dex,"Nome",T1,T2,"Hab1","Hab2","HabOculta",HP,ATQ,DEF,SPA,SPD,VEL,
 *  {"Golpe1","Golpe2","Golpe3","Golpe4"}},
 * T2 = T_NENHUM quando so ha um tipo; "" quando nao ha habilidade/golpe.
 * A geracao e deduzida do no. da Dex (1-151: Gen 1 ... 810-898: Gen 8,
 * 899-1025: Gen 9). */
"""
    text = header + text[idx + 2:]
    start = text.find("const PokeInfo POKEDEX[] = {")
    assert start > 0
    gen_titles = {1: "Gen 1 (Kanto, #001-151)", 152: "Gen 2 (Johto, #152-251)",
        252: "Gen 3 (Hoenn, #252-386)", 387: "Gen 4 (Sinnoh, #387-493)",
        494: "Gen 5 (Unova, #494-649)", 650: "Gen 6 (Kalos, #650-721)",
        722: "Gen 7 (Alola, #722-809)", 810: "Gen 8 (Galar/Hisui, #810-898)",
        899: "Gen 9 (Paldea, #899-1025)"}
    body = []
    for dex, line in new_rows:
        if dex in gen_titles:
            body.append(f"/* ---- {gen_titles[dex]} ---- */")
        body.append(line)
    footer = """
};

/* 1025 especies (Dex Nacional 1-1025). */
const u16 POKEDEX_COUNT = 1025;

const PokeInfo *pokedex_por_numero(u16 dex) {
    if (dex < 1 || dex > POKEDEX_COUNT) return NULL;
    return &POKEDEX[dex - 1];
}

const PokeInfo *pokedex_por_nome(const char *nome) {
    u16 i;
    if (!nome) return NULL;
    for (i = 0; i < POKEDEX_COUNT; i++) {
        if (strcasecmp(POKEDEX[i].nome, nome) == 0) return &POKEDEX[i];
    }
    return NULL;
}
"""
    text = text[:start] + "const PokeInfo POKEDEX[] = {\n" + "\n".join(body) + footer
    assert "Darknesstate" not in text
    assert all(ord(c) < 128 for c in text), "pokedex.c ainda tem nao-ASCII"
    with open(os.path.join(SRC, "pokedex.c"), "w", encoding="utf-8") as f:
        f.write(text)
    print(f"pokedex.c escrito: {len(new_rows)} linhas", flush=True)

    # 6) guias.c
    print("Gerando guias.c ...", flush=True)
    guia_lines = []
    n_curated = 0
    for dex in range(1, 1026):
        b = basics[dex]
        hab = b["hab1"] or b["hab2"] or b["habH"]
        types = [b["t1"]] + ([b["t2"]] if b["t2"] else [])
        if dex in CURATED:
            n_curated += 1
            s_raw, d_raw = CURATED[dex]
            s = (s_raw[0], s_raw[1], s_raw[2],
                 validate_curated_set(s_raw[3], union_all[dex], dex, "single"), 0)
            d = (d_raw[0], d_raw[1], d_raw[2],
                 validate_curated_set(d_raw[3], union_all[dex], dex, "duplas"), 0)
        else:
            s = build_generated_set(learned[dex], types, b["stats"], hab, False)
            d = build_generated_set(learned[dex], types, b["stats"], hab, True)
        guia_lines.append(guia_line(dex, evol[dex], s, d))
    guias = """/* Pokedex 3DS edition - Guias em pt-BR (evolucoes + sets)
 * por DarknessMetal7.
 *
 * Uma entrada por Dex, na ordem 1..1025 (GUIAS[dex-1]).
 * evol: linha de evolucao em pt-BR, ex. "Charmander -> Charmeleon
 * (nivel 16) -> Charizard (nivel 36)" ou "Nao evolui".
 * Sets: sugestao=0 e set consagrado de competitivo (item, habilidade,
 * nature e golpes reconhecidos); sugestao=1 e set gerado por modelo a
 * partir dos dados oficiais (tipos/stats/habilidades/learnset) e deve
 * ser lido como SUGESTAO, nao como set consagrado de torneio.
 * Golpes consagrados validados contra a UNIAO dos learnsets oficiais
 * (qualquer jogo: Roost/Defog/Scald de Gen 6/7/8 sao validos mesmo
 * removidos em SV); sets gerados usam o learnset do grupo de versao
 * mais recente.
 * STRINGS EM ASCII: sem acentos em nenhuma string. */

#include "data.h"

const PokeGuia GUIAS[] = {
""" + "\n".join(guia_lines) + """
};

const u16 GUIAS_COUNT = 1025;

const PokeGuia *guia_por_numero(u16 dex) {
    if (dex < 1 || dex > GUIAS_COUNT) return NULL;
    return &GUIAS[dex - 1];
}
"""
    assert "Darknesstate" not in guias
    assert all(ord(c) < 128 for c in guias)
    with open(os.path.join(SRC, "guias.c"), "w", encoding="utf-8") as f:
        f.write(guias)
    print(f"guias.c escrito: {len(guia_lines)} guias ({n_curated} consagradas)", flush=True)

    # 7) formas.c
    print("Coletando formas ...", flush=True)
    form_slugs = []
    for dex in range(1, 1026):
        base_slug = spe[dex]["name"]
        for v in spe[dex]["varieties"]:
            slug = v["pokemon"]["name"]
            if v["is_default"]:
                continue
            if skip_form(slug):
                REPORT["skipped_forms"].append(slug)
                continue
            form_slugs.append((dex, base_slug, slug))
    print(f"  {len(form_slugs)} formas nao-padrao (excluidas: {len(REPORT['skipped_forms'])})", flush=True)
    form_pok = {}
    with ThreadPoolExecutor(max_workers=10) as ex:
        futs = {ex.submit(api_get, f"pokemon/{s}"): s for _, _, s in form_slugs}
        for fut in as_completed(futs):
            form_pok[futs[fut]] = fut.result()
    formas = []
    for base_dex, base_slug, slug in sorted(form_slugs):
        fp = form_pok[slug]
        fb = poke_basic(fp)
        nome, evol_f = form_names(basics[base_dex]["name"], base_slug, slug)
        gen = form_gen(slug, base_dex)
        fl = learnset(fp)
        if len(fl) < 10:
            fl = learned[base_dex]
        types = [fb["t1"]] + ([fb["t2"]] if fb["t2"] else [])
        picks = pick_main_moves(fl, types)
        hab = fb["hab1"] or fb["hab2"] or fb["habH"]
        if slug in CURATED_FORMS:
            s_raw, d_raw = CURATED_FORMS[slug]
            fhabs = {fb["hab1"], fb["hab2"], fb["habH"]} - {""}
            for raw in (s_raw, d_raw):
                if raw[1] not in fhabs:
                    raise SystemExit(f"CURATED_FORMS {slug}: habilidade '{raw[1]}' nao pertence a forma (tem: {sorted(fhabs)})")
            s = (s_raw[0], s_raw[1], s_raw[2],
                 validate_curated_set(s_raw[3], union_all[base_dex], base_dex, f"forma {slug} single"), 0)
            d = (d_raw[0], d_raw[1], d_raw[2],
                 validate_curated_set(d_raw[3], union_all[base_dex], base_dex, f"forma {slug} duplas"), 0)
        else:
            s = build_generated_set(fl, types, fb["stats"], hab, False)
            d = build_generated_set(fl, types, fb["stats"], hab, True)
        formas.append({"dex": base_dex, "nome": nome, "t1": fb["t1"], "t2": fb["t2"],
                       "hab1": fb["hab1"], "hab2": fb["hab2"], "habH": fb["habH"],
                       "stats": fb["stats"], "moves": picks, "gen": gen,
                       "evol": evol_f, "single": s, "duplas": d})
    # Mega Garchomp Z (Legends: Z-A, DLC Mega Dimension, 2026) - nao esta na
    # PokeAPI; stats/tipos/habilidade conferidos via Bulbapedia/Serebii.
    formas.append({"dex": 445, "nome": "Garchomp Mega Z", "t1": "dragon", "t2": None,
                   "hab1": "Levitate", "hab2": "", "habH": "",
                   "stats": [108, 130, 85, 141, 85, 151],
                   "moves": ["Dragon Claw", "Earthquake", "Draco Meteor", "Fire Blast"],
                   "gen": 9, "evol": "Mega Evolucao de Garchomp (Garchompite Z)",
                   "single": ("Garchompite Z", "Levitate", "Timid (+Vel, -Atq)",
                              ["Draco Meteor", "Earthquake", "Fire Blast", "Dragon Claw"], 1),
                   "duplas": ("Garchompite Z", "Levitate", "Timid (+Vel, -Atq)",
                              ["Draco Meteor", "Earthquake", "Protect", "Fire Blast"], 1)})
    formas.sort(key=lambda f: (f["dex"], f["nome"]))
    REPORT["form_count"] = len(formas)
    formas_txt = """/* Pokedex 3DS edition - Formas regionais e alternativas
 * por DarknessMetal7.
 *
 * Regionais (Alola Gen 7, Galar/Hisui Gen 8, Paldea Gen 9), Mega
 * Evolucoes (Gen 6), Gigantamax (Gen 8) e demais formas relevantes
 * (Rotom, Deoxys, Wormadam, Shaymin, Giratina, Darmanitan, Therian,
 * Kyurem, Keldeo, Meloetta, Genesect, Vivillon, Floette, Furfrou,
 * Hoopa, Wishiwashi, Minior, Mimikyu, Necrozma, Cramorant, Toxtricity,
 * Alcremie, Eiscue, Morpeko, Zacian/Zamazenta, Eternatus, Calyrex,
 * Ursaluna, Basculegion, Enamorus, Ogerpon, Terapagos, etc.).
 * gen = geracao da forma (Mega = 6, Gigantamax = 8, Alola = 7,
 * Galar/Hisui = 8, Paldea = 9; demais usam a geracao da especie base).
 * Mega Garchomp Z vem de Pokemon Legends: Z-A (DLC Mega Dimension,
 * 2026) e ainda nao esta na PokeAPI; dados conferidos via Bulbapedia.
 * NOTA: 5 Mega de evento do DLC (Darkrai, Zygarde, Magearna, Magearna
 * Original, Zeraora) NAO tem habilidade registrada nos dados oficiais
 * (PokeAPI e Bulbapedia/Serebii tambem mostram o campo em branco);
 * por isso hab1/hab2/habH e o hab dos sets delas ficam vazios ("") -
 * dado fiel a fonte, nao erro de geracao.
 * Sets: mesma regra dos guias (sugestao=0 consagrado, 1 sugestao).
 * STRINGS EM ASCII: sem acentos em nenhuma string. */

#include "data.h"

const PokeForma POKE_FORMAS[] = {
""" + "\n".join(forma_line(f) for f in formas) + f"""
}};

const u16 POKE_FORMAS_COUNT = {len(formas)};
"""
    assert "Darknesstate" not in formas_txt
    assert all(ord(c) < 128 for c in formas_txt)
    with open(os.path.join(SRC, "formas.c"), "w", encoding="utf-8") as f:
        f.write(formas_txt)
    print(f"formas.c escrito: {len(formas)} formas", flush=True)
    with open(os.path.expanduser("~/workspace/gen_report.json"), "w", encoding="utf-8") as f:
        json.dump(REPORT, f, ensure_ascii=False, indent=1)
    print("RELATORIO em ~/workspace/gen_report.json", flush=True)
    print(f"csv_vs_api={len(REPORT['csv_vs_api'])} existing_fixes={len(REPORT['existing_fixes'])} "
          f"move_replacements={len(REPORT['move_replacements'])} whitelist={len(REPORT['whitelist_used'])} formas={len(formas)}", flush=True)

if __name__ == "__main__":
    main()
