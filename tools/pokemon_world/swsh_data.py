"""Pokémon World: the hack's Pokémon, items and moves -> pokeemerald-expansion's own, for import_swsh.py.

Matched by name (ours from src/data/pokemon/species_info, src/data/items.h, src/data/moves_info.h);
a Pokémon whose name several of our forms share (Meowth, Galarian Meowth, Gigantamax Meowth) is
the form with the hack's base stats and types. Anything without a counterpart is reported.
"""
import glob, re, struct
from collections import defaultdict

HACK_SPECIES_NAMES_PTR = 0x144     # FireRed code literal: gSpeciesNames (the hack's, CFRU-expanded)
HACK_MOVE_NAMES_PTR = 0x308A4      # a code literal pointing at the hack's (CFRU's) gMoveNames
HACK_BASE_STATS_PTR = 0x1BC        # gBaseStats (28 bytes each)
HACK_ITEMS_PTR = 0x1C8             # gItems (44 bytes each)
HACK_TM_MOVES = 0x1A11DDC          # the moves TM01-120 then HM01-08 teach (u16 each; code at 0x125A8C reads it)
HACK_TYPES = {0: "NORMAL", 1: "FIGHTING", 2: "FLYING", 3: "POISON", 4: "GROUND", 5: "ROCK", 6: "BUG", 7: "GHOST",
              8: "STEEL", 9: "MYSTERY", 10: "FIRE", 11: "WATER", 12: "GRASS", 13: "ELECTRIC", 14: "PSYCHIC",
              15: "ICE", 16: "DRAGON", 17: "DARK", 23: "FAIRY"}


# the hack's names, cut to fit 12/14 letters -> the full names
ITEM_ALIASES = {"Paralyz Heal": "Paralyze Heal", "Straw. Sweet": "Strawberry Sweet", "Pretty Wing": "Pretty Feather",
                "Itemfinder": "Dowsing Machine", "Whip Dream": "Whipped Dream", "Jacoba Berry": "Jaboca Berry",
                "Galar Cuff": "Galarica Cuff", "Galar Wreath": "Galarica Wreath", "X Defend": "X Defense", "R. of Unity": "Reins of Unity",
                "Rusty Sword": "Rusted Sword", "Rusty Shield": "Rusted Shield", "Bird Fossil": "Fossilized Bird",
                "Fish Fossil": "Fossilized Fish", "Drake Fossil": "Fossilized Drake",
                "Dino Fossil": "Fossilized Dino", "G.Bottle Cap": "Gold Bottle Cap", "Oak’s Parcel": "Parcel",
                # the user's picks (2026-12-06): our nearest item for ones expansion lacks
                "Necrozium Z": "Ultranecrozium Z", "Ability Pill": "Ability Capsule", "Zygarde Cell": "Zygarde Cube",
                # Kubfu's scrolls; and Galar's own carrots (swsh_items.py), named in full
                "Parchment D": "Scroll of Darkness", "Parchment W": "Scroll of Waters",
                "C. Shaderoot": "Shaderoot Carrot", "C. of Ice": "Iceroot Carrot",
                "CharzarditeX": "Charizardite X", "CharzarditeY": "Charizardite Y", "Blastoisnite": "Blastoisinite",
                "Kangaskanite": "Kangaskhanite", "Aerodactlite": "Aerodactylite", "Houndoomnite": "Houndoominite",
                "Lumiose Gal.": "Lumiose Galette", "Alorichium Z": "Aloraichium Z", "Pikshunium Z": "Pikashunium Z",
                "WeaknessPol.": "Weakness Policy", "Safe Goggles": "Safety Goggles", "Adrenal Orb": "Adrenaline Orb",
                "Terrain Ext.": "Terrain Extender", "Protect Pads": "Protective Pads", "Electr. Seed": "Electric Seed",
                "Blunder Pol.": "Blunder Policy", "HeavyDBoots": "Heavy-Duty Boots", "Ut. Umbrella": "Utility Umbrella",
                # the hack's Max Candy gives or takes the Gigantamax Factor: Max Soup (swsh_items.py)
                "Max Candy": "Max Soup"}
MOVE_ALIASES = {"Hi Jump Kick": "High Jump Kick", "Voigin Pulse": "Origin Pulse", "Doll Eyes": "Baby-Doll Eyes",
                "Drain Kiss": "Draining Kiss", "Dazzle Gleam": "Dazzling Gleam", "Metal Bash": "Behemoth Bash",
                "Space Hole": "Hyperspace Hole", "Mystic Fire": "Mystical Fire", "Psychic Fang": "Psychic Fangs",
                "Sparkle Aria": "Sparkling Aria", "Double Iron": "Double Iron Bash", "DMax Cannon": "Dynamax Cannon",
                "Fishy Rend": "Fishious Rend", "SurgeStrikes": "Surging Strikes", "Power-Up Hit": "Power-Up Punch",
                # the hack's own move (Bug, 80 power, drains, contact): Leech Life's stats
                "Leech Fang": "Leech Life"}
SPECIES_ALIASES = {"Baraskewda": "Barraskewda"}
TYPE_WORDS = {"Fight": "Fighting", "Psych": "Psychic", "Electr": "Electric", "Elec": "Electric"}


def norm(s):
    s = s.replace("’", "'").replace("é", "e").replace("É", "E").replace("♀", "f").replace("♂", "m")
    s = s.replace("{PKMN}", "pkmn")
    return re.sub(r"[^a-z0-9]", "", s.lower())


def rd(p):
    return open(p, encoding="utf-8", errors="replace").read()


class OurData:
    def __init__(self):
        # species
        self.species = {}           # SPECIES_X -> (name, stats tuple, types tuple)
        for f in sorted(glob.glob("src/data/pokemon/species_info/gen_*_families.h")):
            txt = rd(f)
            for m in re.finditer(r"\[(SPECIES_\w+)\]\s*=\s*\{(.*?)\n    \}", txt, re.S):
                body = m.group(2)
                nm = re.search(r"\.speciesName\s*=\s*_\(\"([^\"]*)\"\)", body)
                st = [re.search(r"\.base%s\s*=\s*(\d+)" % k, body) for k in
                      ("HP", "Attack", "Defense", "Speed", "SpAttack", "SpDefense")]
                ty = re.search(r"\.types\s*=\s*MON_TYPES\(([^)]*)\)", body)
                if not nm:
                    continue
                stats = tuple(int(x.group(1)) if x else -1 for x in st)
                types = tuple(t.strip().replace("TYPE_", "") for t in ty.group(1).split(",")) if ty else ()
                if len(types) == 1:
                    types = (types[0], types[0])
                self.species[m.group(1)] = (nm.group(1), stats, types)
        self.species_consts = set(re.findall(r"\b(SPECIES_\w+)\s*=", rd("include/constants/species.h")))   # enum members
        self.species_by_name = defaultdict(list)
        for k, (nm, st, ty) in self.species.items():
            self.species_by_name[norm(nm)].append(k)
        # items
        self.items_by_name = {}
        for m in re.finditer(r"\[(ITEM_\w+)\]\s*=\s*\{\s*\.name\s*=\s*(?:ITEM_NAME|COMPOUND_STRING|_)\(\"([^\"]*)\"\)",
                             rd("src/data/items.h") + rd("src/data/items_galar.h")):    # + Galar's own (swsh_items.py)
            self.items_by_name.setdefault(norm(m.group(2)), m.group(1))
        self.item_consts = set(re.findall(r"\b(ITEM_\w+)\s*=", rd("include/constants/items.h")))
        # our TMs and HMs by the move they teach (include/constants/tms_hms.h, in TM/HM order)
        tms = rd("include/constants/tms_hms.h")
        self.tm_by_move = {}
        for kind, a, b in (("TM", "FOREACH_TM", "FOREACH_HM"), ("HM", "FOREACH_HM", None)):
            body = re.sub(r"/\*.*?\*/", "", tms[tms.index(a):tms.index(b) if b else None], flags=re.S)
            for k, mv in enumerate(re.findall(r"F\((\w+)\)", body)):
                self.tm_by_move.setdefault("MOVE_" + mv, "ITEM_%s_%s" % (kind, mv))   # ITEM_TM_<move>
        # moves
        self.moves_by_name = {}
        for m in re.finditer(r"\[(MOVE_\w+)\]\s*=\s*\{\s*\.name\s*=\s*(?:COMPOUND_STRING|_)\(\"([^\"]*)\"\)",
                             rd("src/data/moves_info.h")):
            self.moves_by_name.setdefault(norm(m.group(2)), m.group(1))


class HackData:
    """The hack's own tables, read from the ROM."""

    def __init__(self, rom, cm):
        self.rom, self.cm = rom, cm
        r = rom
        sp = r.ptr(HACK_SPECIES_NAMES_PTR)
        bs = r.ptr(HACK_BASE_STATS_PTR)
        self.species_names = []
        bad = 0
        i = 0
        while bad < 8 and i < 3000:
            t = cm.decode(r, sp + 11 * i, 11)[0]
            ok = bool(re.fullmatch(r"[A-Za-z0-9 .'\-:éÉ♀♂{}]+", t)) or t.startswith("?")
            bad = 0 if ok else bad + 1
            self.species_names.append(t)
            i += 1
        self.species_names = self.species_names[:len(self.species_names) - bad]
        self.species_stats = []
        for i in range(len(self.species_names)):
            o = bs + 28 * i
            st = tuple(r.b[o:o + 6])
            t1, t2 = r.b[o + 6], r.b[o + 7]
            self.species_stats.append((st, (HACK_TYPES.get(t1, "?%d" % t1), HACK_TYPES.get(t2, "?%d" % t2))))
        mv = r.ptr(HACK_MOVE_NAMES_PTR)
        self.move_names = []
        bad = 0
        i = 0
        while bad < 8 and i < 2000:
            t = cm.decode(r, mv + 13 * i, 13)[0]
            ok = bool(re.fullmatch(r"[A-Za-z0-9 .'\-]+", t)) or i == 0
            bad = 0 if ok else bad + 1
            self.move_names.append(t)
            i += 1
        self.move_names = self.move_names[:len(self.move_names) - bad]
        it = r.ptr(HACK_ITEMS_PTR)
        self.item_names = []
        bad = 0
        i = 0
        while bad < 8 and i < 2000:
            t = cm.decode(r, it + 44 * i, 14)[0]
            ok = bool(re.fullmatch(r"[A-Za-z0-9 .'\-é{}]+", t)) or i == 0
            bad = 0 if ok else bad + 1
            self.item_names.append(t)
            i += 1
        self.item_names = self.item_names[:len(self.item_names) - bad]
        self.tm_moves = struct.unpack_from("<128H", r.b, HACK_TM_MOVES)


class Matcher:
    def __init__(self, ours, hack, note):
        self.o, self.h, self.note = ours, hack, note
        self._sp, self._it, self._mv = {}, {}, {}

    def species(self, i):
        if i in self._sp:
            return self._sp[i]
        if i == 0:
            return "SPECIES_NONE"
        if i >= len(self.h.species_names):
            self.note("Pokémon past the hack's table (SPECIES_NONE)", i)
            return "SPECIES_NONE"
        nm = self.h.species_names[i]
        nm = SPECIES_ALIASES.get(nm, nm)
        if nm in ("Egg", "Bad Egg"):        # FireRed's SPECIES_EGG slot (412): what species specials return for eggs
            self._sp[i] = "SPECIES_EGG"
            return "SPECIES_EGG"
        st, ty = self.h.species_stats[i]
        key = norm(nm)
        cands = list(self.o.species_by_name.get(key, []))
        if not cands and key.startswith("unown"):
            letter = {"?": "QUESTION", "!": "EXCLAMATION"}.get(nm.split()[-1], nm.split()[-1].upper())
            cands = [c for c in (f"SPECIES_UNOWN_{letter}", "SPECIES_UNOWN") if c in self.o.species_consts][:1]
            for c in cands:     # the letters are written with a template, so they aren't in self.o.species
                self.o.species.setdefault(c, (nm, st, ty))
        if not cands:
            # forms written with a template (Vivillon, Flabébé, Arceus...): the constant by name
            base = "SPECIES_" + re.sub(r"[^A-Z0-9]", "_", nm.upper().replace("É", "E")).strip("_")
            cands = [base] if base in self.o.species_consts else sorted(c for c in self.o.species_consts if c.startswith(base + "_"))[:1]
            if cands and cands[0] not in self.o.species:
                self.o.species[cands[0]] = (nm, st, ty)
        if not cands and len(key) >= 5:
            # the hack's names are cut to 10 letters (Corvknight, Stonjorner): same start, same stats
            cands = [c for k, cs in self.o.species_by_name.items() if k[:4] == key[:4] for c in cs
                     if self.o.species[c][1] == st]
        if not nm.strip("? ") :
            self._sp[i] = "SPECIES_NONE"
            return "SPECIES_NONE"
        # a second entry with the same name and stats as an earlier one is a Gigantamax form
        earlier = [j for j in range(1, i) if self.h.species_names[j] == nm and self.h.species_stats[j] == (st, ty)]
        best = None
        for c in cands:
            ost, oty = self.o.species[c][1], self.o.species[c][2]
            score = (ost == st) * 4 + (set(oty) == set(ty)) * 2
            if earlier:
                score += ("_GMAX" in c)
            else:
                score -= ("_GMAX" in c) + ("_MEGA" in c) + ("_TOTEM" in c)
            if best is None or score > best[0] or (score == best[0] and len(c) < len(best[1])):
                best = (score, c)
        if best is None:
            self.note("Pokémon with no counterpart of ours (SPECIES_NONE)", f"{i}: {nm}")
            r = "SPECIES_NONE"
        else:
            r = best[1]
            if best[0] < 4 and len(cands) > 1:
                self.note("Pokémon forms matched by name only (stats differ)", f"{i}: {nm} -> {r}")
        self._sp[i] = r
        return r

    def item(self, i):
        if i in self._it:
            return self._it[i]
        if i == 0:
            return "ITEM_NONE"
        nm = self.h.item_names[i] if i < len(self.h.item_names) else None
        r = None
        if nm:
            nm = ITEM_ALIASES.get(nm, nm)
            nm = re.sub(r"^(Health|Muscle|Resist|Genius|Clever|Swift) Wing$", r"\1 Feather", nm)     # the stat Wings are Feathers (not Silver/Rainbow Wing)
            mm = re.fullmatch(r"(\w+) Mem\.", nm)
            if mm:
                nm = TYPE_WORDS.get(mm.group(1), mm.group(1)) + " Memory"
            tm = re.fullmatch(r"(TM|HM)(\d+)", nm)
            if tm:
                # by the move it teaches, not its number: our TM of that move
                k = int(tm.group(2)) - 1 + (120 if tm.group(1) == "HM" else 0)
                mv = self.move(self.h.tm_moves[k])
                r = self.o.tm_by_move.get(mv)
                if r is None:
                    nm = f"{nm} ({mv})"
            else:
                r = self.o.items_by_name.get(norm(nm))
            if r is None and not tm:
                for alt in (nm.replace("Ball", " Ball"), nm + "s", nm.rstrip("s")):
                    r = self.o.items_by_name.get(norm(alt))
                    if r:
                        break
        if r is None:
            self.note("items with no counterpart of ours (ITEM_NONE)", f"{i}: {nm}")
            r = "ITEM_NONE"
        self._it[i] = r
        return r

    def move(self, i):
        if i in self._mv:
            return self._mv[i]
        if i == 0:
            return "MOVE_NONE"
        nm = self.h.move_names[i] if i < len(self.h.move_names) else None
        nm = MOVE_ALIASES.get(nm, nm)
        r = self.o.moves_by_name.get(norm(nm)) if nm else None
        if r is None:
            self.note("moves with no counterpart of ours (MOVE_NONE)", f"{i}: {nm}")
            r = "MOVE_NONE"
        self._mv[i] = r
        return r
