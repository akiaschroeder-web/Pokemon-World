"""Pokémon World: decompile Sword and Shield Ultimate Plus's scripts (FireRed bytecode) into our
script macros, for import_swsh.py.

FireRed's command numbers 0x00-0xD2 are ours too (Kanto's commands were merged at the same
numbers); the argument layouts are FireRed's own (pokefirered asm/macros/event.inc), written out
below. Every value that names something is passed through the importer (`imp`), which turns
the hack's flags, vars, items, species, moves, songs, maps, specials and trainers into ours.

Labels are named by ROM address: Swsh_EventScript_<addr>, Swsh_Text_<addr>, Swsh_Movement_<addr>,
Swsh_Mart_<addr>, Swsh_Data_<addr>. Code reached from one map only goes into that map's
scripts.inc; code shared by several maps goes into data/scripts/swsh_shared.inc.
"""
import re
from collections import defaultdict

# spec letters:
#  b byte  h hword  w word (raw numbers)       n literal hword (setvar values, compares)
#  S script ptr  T text ptr  M movement ptr  P mart ptr  R raw data ptr  X native code ptr
#  F flag  V var  v hword that may be a var (VarGet)  I item  N species  O move  U song
#  L local id  G map (group, num)  W warp (group, num, warp id, x, y)  C condition  D std
#  Q special  K trainer  H heal location  A string var  g graphics id (byte)  Y movement type
#  Z multichoice id  E field effect
CMDS = {
    0x00: ("nop", ""), 0x01: ("nop1", ""), 0x02: ("end", ""), 0x03: ("return", ""), 0x04: ("call", "S"),
    0x05: ("goto", "S"), 0x06: ("goto_if", "CS"), 0x07: ("call_if", "CS"), 0x08: ("gotostd", "D"),
    0x09: ("callstd", "D"), 0x0A: ("gotostd_if", "CD"), 0x0B: ("callstd_if", "CD"), 0x0C: ("returnram", ""),
    0x0D: ("endram", ""), 0x0E: ("setmysteryeventstatus", "b"), 0x0F: ("loadword", "bw"),
    0x10: ("loadbyte", "bb"), 0x11: ("setptr", "bw"), 0x12: ("loadbytefromptr", "bw"),
    0x13: ("setptrbyte", "bw"), 0x14: ("copylocal", "bb"), 0x15: ("copybyte", "ww"), 0x16: ("setvar", "Vn"),
    0x17: ("addvar", "Vn"), 0x18: ("subvar", "Vn"), 0x19: ("copyvar", "VV"), 0x1A: ("setorcopyvar", "Vv"),
    0x1B: ("compare_local_to_local", "bb"), 0x1C: ("compare_local_to_value", "bb"),
    0x1D: ("compare_local_to_ptr", "bw"), 0x1E: ("compare_ptr_to_local", "wb"),
    0x1F: ("compare_ptr_to_value", "wb"), 0x20: ("compare_ptr_to_ptr", "ww"),
    0x21: ("compare_var_to_value", "Vn"), 0x22: ("compare_var_to_var", "VV"), 0x23: ("callnative", "X"),
    0x24: ("gotonative", "X"), 0x25: ("special", "Q"), 0x26: ("specialvar", "VQ"), 0x27: ("waitstate", ""),
    0x28: ("delay", "v"), 0x29: ("setflag", "F"), 0x2A: ("clearflag", "F"), 0x2B: ("checkflag", "F"),
    0x2C: ("initclock", "vv"), 0x2D: ("dotimebasedevents", ""), 0x2E: ("gettime", ""), 0x2F: ("playse", "U"),
    0x30: ("waitse", ""), 0x31: ("playfanfare", "U"), 0x32: ("waitfanfare", ""), 0x33: ("playbgm", "Ub"),
    0x34: ("savebgm", "U"), 0x35: ("fadedefaultbgm", ""), 0x36: ("fadenewbgm", "U"), 0x37: ("fadeoutbgm", "b"),
    0x38: ("fadeinbgm", "b"), 0x39: ("warp", "W"), 0x3A: ("warpsilent", "W"), 0x3B: ("warpdoor", "W"),
    0x3C: ("warphole", "G"), 0x3D: ("warpteleport", "W"), 0x3E: ("setwarp", "W"), 0x3F: ("setdynamicwarp", "W"),
    0x40: ("setdivewarp", "W"), 0x41: ("setholewarp", "W"), 0x42: ("getplayerxy", "VV"),
    0x43: ("getpartysize", ""), 0x44: ("additem", "Iv"), 0x45: ("removeitem", "Iv"),
    0x46: ("checkitemspace", "Iv"), 0x47: ("checkitem", "Iv"), 0x48: ("checkitemtype", "I"),
    0x49: ("addpcitem", "Iv"), 0x4A: ("checkpcitem", "Iv"), 0x4B: ("adddecoration", "v"),
    0x4C: ("removedecoration", "v"), 0x4D: ("checkdecor", "v"), 0x4E: ("checkdecorspace", "v"),
    0x4F: ("applymovement", "LM"), 0x50: ("applymovement", "LMG"), 0x51: ("waitmovement", "L"),
    0x52: ("waitmovement", "LG"), 0x53: ("removeobject", "L"), 0x54: ("removeobject", "LG"),
    0x55: ("addobject", "L"), 0x56: ("addobject", "LG"), 0x57: ("setobjectxy", "Lvv"),
    0x58: ("showobjectat", "LG"), 0x59: ("hideobjectat", "LG"), 0x5A: ("faceplayer", ""),
    0x5B: ("turnobject", "Lb"), 0x5C: ("trainerbattle", None), 0x5D: ("dotrainerbattle", ""),
    0x5E: ("gotopostbattlescript", ""), 0x5F: ("gotobeatenscript", ""), 0x60: ("checktrainerflag", "K"),
    0x61: ("settrainerflag", "K"), 0x62: ("cleartrainerflag", "K"), 0x63: ("setobjectxyperm", "Lvv"),
    0x64: ("copyobjectxytoperm", "L"), 0x65: ("setobjectmovementtype", "LY"), 0x66: ("waitmessage", ""),
    0x67: ("message", "T"), 0x68: ("closemessage", ""), 0x69: ("lockall", ""), 0x6A: ("lock", ""),
    0x6B: ("releaseall", ""), 0x6C: ("release", ""), 0x6D: ("waitbuttonpress", ""), 0x6E: ("yesnobox", "bb"),
    0x6F: ("multichoice", "bbZb"), 0x70: ("multichoicedefault", "bbZbb"), 0x71: ("multichoicegrid", "bbZbb"),
    0x72: ("drawbox", ""), 0x73: ("erasebox", "bbbb"), 0x74: ("drawboxtext", "bbZb"),
    0x75: ("showmonpic", "Nbb"), 0x76: ("hidemonpic", ""), 0x77: ("showcontestpainting", "b"),
    0x78: ("braillemessage", "R"), 0x79: ("givemon", "NbIwwb"), 0x7A: ("giveegg", "N"),
    0x7B: ("setmonmove", "bbO"), 0x7C: ("checkpartymove", "O"), 0x7D: ("bufferspeciesname", "AN"),
    0x7E: ("bufferleadmonspeciesname", "A"), 0x7F: ("bufferpartymonnick", "Av"), 0x80: ("bufferitemname", "AI"),
    0x81: ("bufferdecorationname", "Av"), 0x82: ("buffermovename", "AO"), 0x83: ("buffernumberstring", "Av"),
    0x84: ("bufferstdstring", "Av"), 0x85: ("bufferstring", "AT"), 0x86: ("pokemart", "P"),
    0x87: ("pokemartdecoration", "R"), 0x88: ("pokemartdecoration2", "R"), 0x89: ("playslotmachine", "v"),
    0x8A: ("setberrytree", "bbb"), 0x8B: ("choosecontestmon", ""), 0x8C: ("startcontest", ""),
    0x8D: ("showcontestresults", ""), 0x8E: ("contestlinktransfer", ""), 0x8F: ("random", "v"),
    0x90: ("addmoney", "wb"), 0x91: ("removemoney", "wb"), 0x92: ("checkmoney", "wb"),
    0x93: ("showmoneybox", "bbb"), 0x94: ("hidemoneybox", "bb"), 0x95: ("updatemoneybox", "bbb"),
    0x96: ("getpokenewsactive", "v"), 0x97: ("fadescreen", "b"), 0x98: ("fadescreenspeed", "bb"),
    0x99: ("setflashlevel", "v"), 0x9A: ("animateflash", "b"), 0x9B: ("messageautoscroll", "T"),
    0x9C: ("dofieldeffect", "E"), 0x9D: ("setfieldeffectargument", "bv"), 0x9E: ("waitfieldeffect", "E"),
    0x9F: ("setrespawn", "H"), 0xA0: ("checkplayergender", ""), 0xA1: ("playmoncry", "Nv"),
    0xA2: ("setmetatile", "vvvv"), 0xA3: ("resetweather", ""), 0xA4: ("setweather", "v"), 0xA5: ("doweather", ""),
    0xA6: ("setstepcallback", "b"), 0xA7: ("setmaplayoutindex", "v"), 0xA8: ("setobjectsubpriority", "LGb"),
    0xA9: ("resetobjectsubpriority", "LG"), 0xAA: ("createvobject", "gbvvbb"), 0xAB: ("turnvobject", "bb"),
    0xAC: ("opendoor", "vv"), 0xAD: ("closedoor", "vv"), 0xAE: ("waitdooranim", ""), 0xAF: ("setdooropen", "vv"),
    0xB0: ("setdoorclosed", "vv"), 0xB1: ("addelevmenuitem", "bhhh"), 0xB2: ("showelevmenu", ""),
    0xB3: ("checkcoins", "V"), 0xB4: ("addcoins", "v"), 0xB5: ("removecoins", "v"),
    0xB6: ("setwildbattle", "NbI"), 0xB7: ("dowildbattle", ""), 0xB8: ("setvaddress", "w"),
    0xB9: ("vgoto", "w"), 0xBA: ("vcall", "w"), 0xBB: ("vgoto_if", "Cw"), 0xBC: ("vcall_if", "Cw"),
    0xBD: ("vmessage", "w"), 0xBE: ("vbuffermessage", "w"), 0xBF: ("vbufferstring", "Aw"),
    0xC0: ("showcoinsbox", "bb"), 0xC1: ("hidecoinsbox", "bb"), 0xC2: ("updatecoinsbox", "bb"),
    0xC3: ("incrementgamestat", "b"), 0xC4: ("setescapewarp", "W"), 0xC5: ("waitmoncry", ""),
    0xC6: ("bufferboxname", "Av"), 0xC7: ("textcolor", "b"), 0xC8: ("loadhelp", "T"), 0xC9: ("unloadhelp", ""),
    0xCA: ("signmsg", ""), 0xCB: ("normalmsg", ""), 
    0xCD: ("setmodernfatefulencounter", "v"), 0xCE: ("checkmodernfatefulencounter", "v"),
    0xCF: ("trywondercardscript", ""), 0xD0: ("setworldmapflag", "F"), 0xD1: ("warpspinenter", "W"),
    0xD2: ("setmonmetlocation", "vb"), 0xD3: ("getbraillestringwidth", "R"), 0xD4: ("bufferitemnameplural", "AIv"),
}
STOP = {0x02, 0x03, 0x05, 0x08, 0x0C, 0x0D, 0x24, 0x5E, 0x5F}
SIZE = {"b": 1, "h": 2, "w": 4, "n": 2, "S": 4, "T": 4, "M": 4, "P": 4, "R": 4, "X": 4, "F": 2, "V": 2, "v": 2,
        "I": 2, "N": 2, "O": 2, "U": 2, "L": 2, "G": 2, "W": 7, "C": 1, "D": 1, "Q": 2, "K": 2, "H": 2, "A": 1,
        "g": 1, "Y": 1, "Z": 1, "E": 2}
# trainerbattle: FireRed type -> (our macro, pointer kinds in order, extra args)
TB = {
    0: ("trainerbattle_single", "TT", ""), 1: ("trainerbattle_single", "TTS", ", FALSE"),
    2: ("trainerbattle_single", "TTS", ""), 3: ("trainerbattle_no_intro", "T", ""),
    4: ("trainerbattle_double", "TTT", ""), 5: ("trainerbattle_rematch", "TT", ""),
    6: ("trainerbattle_double", "TTTS", ""), 7: ("trainerbattle_rematch_double", "TTT", ""),
    8: ("trainerbattle_double", "TTTS", ", FALSE"), 9: ("trainerbattle_earlyrival", "TT", ""),
}
CONDS = {0: "VALUE_LESS? 0", 1: "VALUE_EQUAL", 2: "VALUE_GREATER", 3: "VALUE_LESS_OR_EQUAL? 3",
         4: "VALUE_GREATER_OR_EQUAL", 5: "VALUE_NOT_EQUAL"}
STD = {8: 11, 9: 12}   # FireRed's PutItemAway / ReceivedItem -> ours
MAP_SCRIPT_TYPES = {1: "MAP_SCRIPT_ON_LOAD", 2: "MAP_SCRIPT_ON_FRAME_TABLE", 3: "MAP_SCRIPT_ON_TRANSITION",
                    4: "MAP_SCRIPT_ON_WARP_INTO_MAP_TABLE", 5: "MAP_SCRIPT_ON_RESUME",
                    6: "MAP_SCRIPT_ON_DIVE_WARP", 7: "MAP_SCRIPT_ON_RETURN_TO_FIELD"}
FIELD_MOVES = {"MOVE_CUT": "FIELD_MOVE_CUT", "MOVE_FLASH": "FIELD_MOVE_FLASH", "MOVE_ROCK_SMASH": "FIELD_MOVE_ROCK_SMASH",
               "MOVE_STRENGTH": "FIELD_MOVE_STRENGTH", "MOVE_SURF": "FIELD_MOVE_SURF", "MOVE_FLY": "FIELD_MOVE_FLY",
               "MOVE_DIVE": "FIELD_MOVE_DIVE", "MOVE_WATERFALL": "FIELD_MOVE_WATERFALL",
               "MOVE_TELEPORT": "FIELD_MOVE_TELEPORT", "MOVE_DIG": "FIELD_MOVE_DIG",
               "MOVE_SECRET_POWER": "FIELD_MOVE_SECRET_POWER", "MOVE_MILK_DRINK": "FIELD_MOVE_MILK_DRINK",
               "MOVE_SOFT_BOILED": "FIELD_MOVE_SOFT_BOILED", "MOVE_SWEET_SCENT": "FIELD_MOVE_SWEET_SCENT",
               "MOVE_ROCK_CLIMB": "FIELD_MOVE_ROCK_CLIMB", "MOVE_DEFOG": "FIELD_MOVE_DEFOG"}
# FireRed movement macros we don't have: nearest of ours
MOVEMENT_FALLBACK = {
    "face_down_fast": "face_down", "face_up_fast": "face_up", "face_left_fast": "face_left",
    "face_right_fast": "face_right", "walk_slower_down": "walk_slow_down", "walk_slower_up": "walk_slow_up",
    "walk_slower_left": "walk_slow_left", "walk_slower_right": "walk_slow_right",
    "walk_slowest_down": "walk_slow_down", "walk_slowest_up": "walk_slow_up", "walk_slowest_left": "walk_slow_left",
    "walk_slowest_right": "walk_slow_right", "ride_water_current_lefft": "ride_water_current_left",
    "player_run_down_slow": "walk_down", "player_run_up_slow": "walk_up", "player_run_left_slow": "walk_left",
    "player_run_right_slow": "walk_right", "emote_smile": "emote_exclamation_mark", "spin_down": "face_down",
    "spin_up": "face_up", "spin_left": "face_left", "spin_right": "face_right", "raise_hand_and_stop": "delay_16",
    "raise_hand_and_jump": "jump_in_place_down", "raise_hand_and_swim": "delay_16",
    "shake_head_or_walk_in_place": "walk_in_place_down", "glide_down": "walk_fast_down", "glide_up": "walk_fast_up",
    "glide_left": "walk_fast_left", "glide_right": "walk_fast_right",
    "jump_special_with_effect_down": "jump_special_down", "jump_special_with_effect_up": "jump_special_up",
    "jump_special_with_effect_left": "jump_special_left", "jump_special_with_effect_right": "jump_special_right",
}


class Decompiler:
    def __init__(self, imp):
        self.imp = imp
        self.rom = imp.rom
        self.ins = {}                 # offset -> (op, args list of (kind, raw), length)
        self.data = {}                # offset -> kind ('T','M','P','R','B')
        self.labels = {}              # offset -> label
        self.refs = defaultdict(set)  # offset -> map keys that reach it
        self.bad = {}                 # offset -> reason
        self.warp_targets = defaultdict(set)   # map key -> {(g, n)} from script warps
        self.stats = defaultdict(lambda: defaultdict(int))

    def label(self, off, kind):
        if off not in self.labels:
            pre = {"S": "Swsh_EventScript_", "T": "Swsh_Text_", "M": "Swsh_Movement_", "P": "Swsh_Mart_",
                   "R": "Swsh_Data_", "B": "Swsh_Data_"}[kind]
            self.labels[off] = f"{pre}{off + 0x08000000:07X}"
        return self.labels[off]

    # ---- walking ---------------------------------------------------------------------------
    def walk(self, start, mapkey):
        todo = [start]
        r = self.rom
        if start is not None:
            self.label(start, "S")
        while todo:
            pc = todo.pop()
            while pc is not None and 0 <= pc < r.n:
                if mapkey in self.refs[pc]:
                    break
                self.refs[pc].add(mapkey)
                if pc not in self.ins:
                    dec = self.decode(pc, mapkey)
                    if dec is None:
                        break
                    self.ins[pc] = dec
                op, args, ln = self.ins[pc]
                for kind, val in args:
                    if val is None:
                        continue
                    if kind == "S":
                        self.label(val, "S"); todo.append(val)
                    elif kind in ("T", "M", "P", "R"):
                        self.data.setdefault(val, kind); self.label(val, kind)
                if op in STOP:
                    break
                pc += ln

    def decode(self, pc, mapkey):
        r = self.rom
        op = r.b[pc]
        if op == 0x5C:
            return self.decode_trainerbattle(pc)
        if op not in CMDS:
            self.bad[pc] = f"unknown command {op:#04x}"
            self.stats["unknown commands"][f"{op:#04x}"] += 1
            return None
        name, spec = CMDS[op]
        p = pc + 1
        args = []
        for k in spec:
            n = SIZE[k]
            if p + n > r.n:
                self.bad[pc] = "runs off the ROM"
                return None
            raw = r.b[p] if n == 1 else r.u16(p) if n == 2 else r.u32(p) if n == 4 else r.b[p:p + 7]
            if k in "STMPR":
                v = raw - 0x08000000 if r.isptr(raw) else None
                if v is None and raw != 0:
                    # not a ROM pointer: we're reading data, not a script
                    self.bad[pc] = f"command {op:#04x} with a non-pointer {raw:#x}"
                    self.stats["stopped: non-pointer arguments"][f"{op:#04x}"] += 1
                    return None
                args.append((k, v))
            elif k in "WG" and not self.imp.map_exists(raw[0] if k == "W" else raw & 0xFF,
                                                       raw[1] if k == "W" else raw >> 8):
                self.bad[pc] = f"command {op:#04x} to a map the hack doesn't have"
                self.stats["stopped: warps to maps that don't exist"][f"{op:#04x}"] += 1
                return None
            elif (k == "Q" and raw >= 0x200) or (k == "U" and raw >= 0x400):
                self.bad[pc] = f"command {op:#04x} with an impossible value {raw:#x}"
                self.stats["stopped: impossible values"][f"{op:#04x}"] += 1
                return None
            elif k == "w" and op == 0x0F and r.b[pc + 1] == 0 and r.isptr(raw):
                args.append(("T", raw - 0x08000000))       # loadword 0, <text> (msgbox)
            if k in "STMPR" or (k == "w" and args and args[-1][0] == "T"):
                pass
            elif k == "W":
                g, nm, wid = raw[0], raw[1], raw[2]
                x, y = raw[3] | raw[4] << 8, raw[5] | raw[6] << 8
                args.append(("W", (g, nm, wid, x, y)))
                if (g, nm) != (0x7F, 0x7F):
                    self.warp_targets[mapkey].add((g, nm))
            elif k == "G":
                args.append(("G", (raw & 0xFF, raw >> 8)))
                if op == 0x3C:
                    self.warp_targets[mapkey].add((raw & 0xFF, raw >> 8))
            else:
                args.append((k, raw))
            if k == "X":
                self.stats["native calls (callnative/gotonative)"][f"{raw:#010x}"] += 1
            if k == "Q":
                self.stats["specials"][raw] += 1
            if k == "Z":
                self.stats["multichoices"][raw] += 1
            p += n
        return op, args, p - pc

    def decode_trainerbattle(self, pc):
        r = self.rom
        t = r.b[pc + 1]
        trainer, lid = r.u16(pc + 2), r.u16(pc + 4)
        if t not in TB:
            self.bad[pc] = f"trainerbattle type {t}"
            self.stats["trainerbattle types"][t] += 1
            return None
        macro, kinds, extra = TB[t]
        args = [("tbtype", t), ("K", trainer), ("lid", lid)]
        p = pc + 6
        for k in kinds:
            raw = r.u32(p)
            args.append((k, raw - 0x08000000 if r.isptr(raw) else None))
            p += 4
        self.stats["trainerbattle types"][t] += 1
        return 0x5C, args, p - pc

    # ---- data ------------------------------------------------------------------------------
    def movement_lines(self, off):
        r = self.rom
        fr = self.imp.fr
        lines = []
        i = off
        while i < r.n and i - off < 400:
            b = r.b[i]
            i += 1
            if b == fr.movement_step_end:
                lines.append("\tstep_end"); break
            nm = fr.movement.get(b)
            if nm is None:
                self.stats["unknown movement actions"][f"{b:#04x}"] += 1
                lines.append(f"\t.byte {b:#04x}"); continue
            nm = self.imp.our_movement(nm)
            lines.append("\t" + nm)
        return lines, i

    def text_lines(self, off):
        text, end = self.imp.cm.decode(self.rom, off)
        if "{0x" in text:
            # a byte our charmap has no name for: keep the bytes as they are
            raw = self.rom.b[off:end]
            self.stats["texts kept as bytes"][f"{off:#x}"] += 1
            return ["\t.byte " + ", ".join(f"{x:#04x}" for x in raw[i:i + 16]) for i in range(0, len(raw), 16)], end
        return [f'\t.string "{l}"' for l in self.imp.cm.as_lines(text)], end

    def mart_lines(self, off):
        r = self.rom
        lines = []
        i = off
        while i + 2 <= r.n and i - off < 400:
            v = r.u16(i); i += 2
            if v == 0:
                break
            if self.imp.item(v) == 'ITEM_NONE':   # a SwSh item we lack: it'd end the list there
                continue
            if self.imp.item(v) == 'ITEM_ORIGIN_BALL':   # never sold: found in Turnback Cave, then made by Kurt
                continue
            lines.append(f"\t.2byte {self.imp.item(v)}")
        lines.append("\tpokemartlistend")
        return lines, i

    # ---- writing ---------------------------------------------------------------------------
    def fmt(self, kind, v, op=None):
        imp = self.imp
        if kind in "STMPR":
            return self.labels[v] if v is not None else "NULL"
        if kind == "w":
            return f"{v:#x}"
        if kind in "bhn":
            return str(v)
        if kind == "F":
            return imp.flag(v)
        if kind == "V":
            return imp.var(v)
        if kind == "v":
            return imp.var(v) if imp.is_var(v) else str(v)
        if kind == "I":
            return imp.var(v) if imp.is_var(v) else imp.item(v)
        if kind == "N":
            return imp.var(v) if imp.is_var(v) else imp.species(v)
        if kind == "O":
            return imp.var(v) if imp.is_var(v) else imp.move(v)
        if kind == "U":
            return imp.song(v)
        if kind == "L":
            return imp.var(v) if imp.is_var(v) else str(v)
        if kind == "G":
            return imp.map_const(v[0], v[1], "script")
        if kind == "W":
            g, n, wid, x, y = v
            return f"{imp.map_const(g, n, 'script warp')}, {wid}, {x if x < 0x8000 else x - 0x10000}, {y if y < 0x8000 else y - 0x10000}"
        if kind == "C":
            return {0: "0", 1: "1", 2: "2", 3: "3", 4: "4", 5: "5"}.get(v, str(v))
        if kind == "D":
            return str(STD.get(v, v))
        if kind == "Q":
            return imp.special(v)
        if kind == "K":
            return imp.trainer(v)
        if kind == "H":
            return imp.heal_location(v)
        if kind == "A":
            return {0: "STR_VAR_1", 1: "STR_VAR_2", 2: "STR_VAR_3"}.get(v, str(v))
        if kind == "g":
            return imp.gfx(v)
        if kind == "Y":
            return imp.movement_type(v)
        if kind == "Z":
            return imp.multichoice(v)
        if kind == "E":
            return str(v)
        return str(v)

    # ---- vars holding a Pokémon -------------------------------------------------------------
    # The hack's scripts put species numbers in vars ("setvar VAR_TEMP_2, <Grookey>" ... "givemon VAR_TEMP_2")
    # and compare species returned by specials. Those numbers are the hack's: they become our SPECIES_*.
    SPECIES_SPECIALS = {"GetPartyMonSpecies", "ScriptGetPartyMonSpecies", "Swsh_GetPartyMonSpecies",
                        "Swsh_GetStarterSpecies", "GetStarterSpecies"}
    VAR_WRITERS = {0x16, 0x17, 0x18, 0x19, 0x1A, 0x26}
    # specials reading a species or a var number from a special var ("setvar VAR_0x8000, <var>")
    ARG_SPECIALS = {"Swsh_CheckAndSetDailyEvent": {0x8000: "D"}, "Swsh_UpdateTimeInVars": {0x8000: "D"},
                    "Swsh_GetTimeDifference": {0x8000: "D"}, "Swsh_Special_0x016": {0x8005: "N"}}

    def _succ(self, pc):
        op, args, ln = self.ins[pc]
        out = [v for k, v in args if k == "S" and v is not None]
        if op not in STOP:
            out.append(pc + ln)
        return [s for s in out if s in self.ins]

    def _reaches(self, start, var, want, limit=400):
        """Walk forward from `start` while `var` keeps its value; want(pc, op, args) -> stop, True."""
        seen, todo = set(), list(self._succ(start))
        while todo and len(seen) < limit:
            pc = todo.pop()
            if pc in seen:
                continue
            seen.add(pc)
            op, args, ln = self.ins[pc]
            if want(pc, op, args):
                return True
            if op in self.VAR_WRITERS and args and args[0] == ("V", var):
                continue
            todo.extend(self._succ(pc))
        return False

    def find_species_vars(self):
        self.species_lits = set()       # pcs whose "n" argument is a species
        self.daily_lits = set()         # pcs whose "n" argument is a daily event (the hack: a var pair)
        imp = self.imp

        def arg_kind(o, a, var):
            if o in (0x25, 0x26):
                return self.ARG_SPECIALS.get(imp.special(a[-1][1]), {}).get(var)
            return None
        for pc, (op, args, ln) in list(self.ins.items()):
            if op == 0x16 and args[1][1]:                       # setvar var, n: is var later a Pokémon?
                var = args[0][1]
                if self._reaches(pc, var, lambda p, o, a: o != 0x5C and (any(
                        k == "N" and v == var for k, v in a) or arg_kind(o, a, var) == "N")):
                    self.species_lits.add(pc)
                elif self._reaches(pc, var, lambda p, o, a: arg_kind(o, a, var) == "D"):
                    self.daily_lits.add(pc)
            src = None
            if op == 0x26 and imp.special(args[1][1]) in self.SPECIES_SPECIALS:
                src = args[0][1]
            elif pc in self.species_lits:
                src = args[0][1]
            if src is not None:                                  # compares against that var: species too
                hits = []
                self._reaches(pc, src, lambda p, o, a: bool(o == 0x21 and a[0] == ("V", src) and hits.append(p)))
                self.species_lits.update(hits)

    # FireRed's std scripts that take an item in VAR_0x8000: ObtainItem, FindItem, ReceivedItem
    ITEM_STDS = {0, 1, 9}

    def find_item_vars(self):
        """pcs that put an item number in VAR_0x8000 for an item std script (setorcopyvar VAR_0x8000, n
        then callstd STD_OBTAIN_ITEM): the hack's own number, so it is matched to ours by name."""
        self.item_lits = set()

        def gives(p, o, a):
            if o in (0x08, 0x09):
                return a[0][1] in self.ITEM_STDS
            if o in (0x0A, 0x0B):
                return a[1][1] in self.ITEM_STDS
            return False
        for pc, (op, args, ln) in list(self.ins.items()):
            if op in (0x16, 0x1A) and args[0] == ("V", 0x8000) and args[1][1] < 0x4000                     and self._reaches(pc, 0x8000, gives, limit=40):
                self.item_lits.add(pc)

    def ins_line(self, pc):
        op, args, ln = self.ins[pc]
        if pc in getattr(self, "item_lits", ()):
            it = self.imp.item(args[1][1])
            self.stats["item numbers in vars (made ours)"][it] += 1
            return f"	{CMDS[op][0]} {self.fmt('V', args[0][1])}, {it}"
        if pc in getattr(self, "species_lits", ()) and op in (0x16, 0x21):
            sp = self.imp.species(args[1][1])
            self.stats["species numbers in vars (made ours)"][sp] += 1
            return f"\t{CMDS[op][0]} {self.fmt('V', args[0][1])}, {sp}"
        if pc in getattr(self, "daily_lits", ()):
            return f"\tsetvar {self.fmt('V', args[0][1])}, {self.imp.daily(args[1][1])}"
        if op == 0x5C:
            t = args[0][1]
            macro, kinds, extra = TB[t]
            trainer = self.imp.trainer(args[1][1])
            ptrs = [self.fmt(k, v) for k, v in args[3:]]
            if t == 9:
                return f"\t{macro} {trainer}, {args[2][1]}, {', '.join(ptrs)}"
            if t in (1, 8):
                return f"\t{macro} {trainer}, {', '.join(ptrs)}{extra}"
            return f"\t{macro} {trainer}, {', '.join(ptrs)}"
        name = CMDS[op][0]
        vals = [self.fmt(k, v, op) for k, v in args]
        if op in (0x23, 0x24):
            return f"\t@ {name} {vals[0]} (the hack's own code: not ported)\n\tnop"
        if op == 0x7C:
            mv = vals[0]
            fm = FIELD_MOVES.get(mv)
            if fm is None:
                self.stats["checkpartymove moves without a field move"][mv] += 1
                fm = "FIELD_MOVE_CUT"
            return f"\tcheckfieldmove {fm}, FALSE"
        if op in (0x90, 0x91, 0x92):
            vals = vals[:1]
        elif op == 0x93:
            vals = vals[:2]
        elif op in (0x94, 0x95, 0xC1, 0xC2):
            vals = []
        elif op == 0x79:
            vals = vals[:3]
        elif op == 0xD3:
            name = "getbraillestringwidth"
        elif op == 0xD4:
            name = "bufferitemnameplural"
        elif op in (0x87, 0x88):
            note = "decoration marts"
            self.stats[note][vals[0]] += 1
        return f"\t{name} {', '.join(vals)}".rstrip()

    def runs(self):
        """Contiguous decoded instructions -> runs [(start, [pcs])]."""
        out = []
        for pc in sorted(self.ins):
            if out and out[-1][1] and out[-1][2] == pc:
                out[-1][1].append(pc)
                out[-1][2] = pc + self.ins[pc][2]
            else:
                out.append([pc, [pc], pc + self.ins[pc][2]])
        return out

    def emit(self, owner_of):
        """-> {owner: [lines]} where owner is a map key or 'shared'. owner_of(set of map keys) -> owner."""
        out = defaultdict(list)
        self.find_species_vars()
        self.find_item_vars()
        for start, pcs, end in self.runs():
            keys = set()
            for pc in pcs:
                keys |= self.refs[pc]
            own = owner_of(keys)
            lines = out[own]
            lines.append("")
            for pc in pcs:
                if pc in self.labels:
                    lines.append(f"{self.labels[pc]}::")
                elif pc == start:
                    lines.append(f"Swsh_EventScript_{pc + 0x08000000:07X}::")
                lines.append(self.ins_line(pc))
                if pc in self.bad:
                    lines.append(f"\t@ {self.bad[pc]}")
            last = pcs[-1]
            if self.ins[last][0] not in STOP:
                nxt = end
                if nxt in self.bad:
                    lines.append(f"\t@ stops here: {self.bad[nxt]}")
                lines.append("\tend")
        # data
        for off in sorted(self.data):
            kind = self.data[off]
            if off in self.ins:
                continue
            keys = self.data_refs.get(off, set())
            own = owner_of(keys)
            lines = out[own]
            lines.append("")
            if kind == "M":
                body, _ = self.movement_lines(off)
                lines.append(f"{self.labels[off]}:")
            elif kind == "P":
                body, _ = self.mart_lines(off)
                lines.append("\t.align 2")
                lines.append(f"{self.labels[off]}:")
            elif kind == "T":
                body, _ = self.text_lines(off)
                lines.append(f"{self.labels[off]}::")
            else:
                raw = self.rom.b[off:off + 64]
                end = raw.find(b"\xff")
                raw = raw[:end + 1 if end >= 0 else 16]
                body = ["\t.byte " + ", ".join(f"{x:#04x}" for x in raw)]
                lines.append(f"{self.labels[off]}:")
            lines.extend(body)
        return out

    def data_owners(self):
        """Which maps use each piece of data (through the instructions that point at it)."""
        self.data_refs = defaultdict(set)
        for pc, (op, args, ln) in self.ins.items():
            for k, v in args:
                if k in "TMPR" and v is not None:
                    self.data_refs[v] |= self.refs[pc]
