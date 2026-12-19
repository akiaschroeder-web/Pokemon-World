"""Pokémon World: the Shadow Pokémon story's missions after Kanto, written as specs (johto.py, ...) and turned into
the game's pieces by build.py.

A mission (Mission) has Emma waiting at a meeting place, the people of its scenes (Person) and a list of steps
(Step). VAR_PW_SHADOW_STEP counts the steps: SHADOW_STEP_GEN (0x10) while Emma's meeting plays, then 0x11 + i for
steps[i]. A step plays when its trigger fires while the mission is in progress and the counter is at it:
  on='enter'          the player comes onto the step's map (PW_ShadowFrameScript)
  on=('talk', id)     the player talks to that person (or any of a tuple of them)
  on=('tiles', [...]) the player steps on one of those tiles
  chain=True          the step before goes straight on into it (if that's cut short by a lost battle, it plays
                      again on coming back onto its map)
A person shows (shown=(a, b)) while the counter is from step a up to (not including) step b; 'meet' shows them at
Emma's meeting place; None keeps them hidden until a scene adds them (addobject). b may be 'end' (until the mission
ends). The text labels are the region's shadow_script part (PW_Text_<label>).
"""
import hashlib

STEP_GEN = 0x10


class Person:
    """x, y: a tile; or x=None and at=<step name>: placed by build.py near that step's anchor (slot: its place in the
    order, 0 nearest in front; 'side' slots stand beside the player). face None: towards the anchor."""
    def __init__(self, id, gfx, map=None, x=None, y=None, face=None, shown=None, text=None, sight=None, at=None,
                 slot=0, near=None, trainer=None):
        self.id, self.gfx, self.map, self.x, self.y, self.face = id, gfx, map, x, y, face
        self.shown, self.text, self.sight, self.at, self.slot = shown, text, sight, at, slot
        self.near = near            # (map, anchor): placed near that anchor without a step
        self.trainer = trainer      # (TRAINER_PW_SHADOW_ suffix, B beat): a Trainer who battles on sight


class Step:
    """anchor: the tile the player stands on when it plays (for placing its people); ('warp', i) is where warp i of
    the step's map drops the player. redo: (an 'enter' step that only takes the player on) plays again on its map during
    the next step too, so a lost battle there doesn't leave them to find their own way back"""
    def __init__(self, name, map, actions, on='enter', chain=False, anchor=None, redo=False):
        self.name, self.map, self.actions, self.on, self.chain, self.anchor = name, map, actions, on, chain, anchor
        self.redo = redo


class Mission:
    def __init__(self, region, n, place, what, meet, bp, item, count, needs, emma, ask, people, meeting, steps,
                 no='ShadowGen_No'):
        self.region, self.n, self.place, self.what, self.meet = region, n, place, what, meet
        self.bp, self.item, self.count, self.needs = bp, item, count, needs
        self.emma = emma            # (map, x, y, face)
        self.ask, self.no = ask, no
        self.people, self.meeting, self.steps = people, meeting, steps

    @property
    def tag(self):
        return f'{self.region[0]}{self.n}'

    @property
    def const(self):
        return f'SHADOW_{self.tag}'


# ---------------------------------------------------------------- actions (each becomes script lines)
class A:
    """an action: lines(ctx) -> list of script lines"""


class Msg(A):
    def __init__(self, label, yesno=False):
        self.label, self.yesno = label, yesno

    def lines(self, c):
        return [f'msgbox PW_Text_{self.label}, MSGBOX_{"YESNO" if self.yesno else "DEFAULT"}']


class Close(A):
    def lines(self, c):
        return ['closemessage']


DIRS = {'up', 'down', 'left', 'right'}


def movement_tokens(spec):
    out = []
    for tok in spec.split():
        n = 1
        base = tok
        if tok[-1].isdigit() and not tok.startswith('delay'):
            i = len(tok)
            while tok[i - 1].isdigit():
                i -= 1
            base, n = tok[:i], int(tok[i:])
        cmd = {
            '!': 'emote_exclamation_mark', '?': 'emote_question_mark', '!!': 'emote_double_exclamation_mark',
            '...': 'emote_question_mark', 'x': 'emote_x', 'heart': 'emote_heart', 'jump': 'jump_in_place_down',
            'hide': 'set_invisible', 'show': 'set_visible',
        }.get(base)
        if cmd is None:
            if base in DIRS:
                cmd = f'walk_{base}'
            elif base.startswith('run_') and base[4:] in DIRS:
                cmd = f'walk_fast_{base[4:]}'
            elif base.startswith('slow_') and base[5:] in DIRS:
                cmd = f'walk_slow_{base[5:]}'
            elif base.startswith('face_') and base[5:] in DIRS:
                cmd = f'face_{base[5:]}'
            elif base.startswith('jump_') and base[5:] in DIRS:
                cmd = f'jump_2_{base[5:]}'
            elif base.startswith('delay'):
                cmd = f'delay_{base[5:]}'
            else:
                raise ValueError(f'unknown movement {tok!r}')
        out += [cmd] * n
    return out


class Move(A):
    """Move(who, 'up2 left face_down', who2, '...'): the movements run together"""
    def __init__(self, *pairs, wait=True):
        self.pairs = list(zip(pairs[0::2], pairs[1::2]))
        self.wait = wait

    def lines(self, c):
        out = []
        for who, spec in self.pairs:
            out.append(f'applymovement {c.local(who)}, {c.movement(movement_tokens(spec))}')
        if self.wait:
            out.append('waitmovement 0')
        return out


def Emote(who, e='!'):
    return Move(who, e)


class Face(A):
    """Face(who, dir) / Face(who, 'player'): turns at once"""
    def __init__(self, *pairs):
        self.pairs = list(zip(pairs[0::2], pairs[1::2]))

    def lines(self, c):
        out = []
        for who, d in self.pairs:
            m = 'Common_Movement_FacePlayer' if d == 'player' else c.movement([f'face_{d}'])
            out.append(f'applymovement {c.local(who)}, {m}')
        out.append('waitmovement 0')
        return out


class Add(A):
    def __init__(self, *who):
        self.who = who

    def lines(self, c):
        return [f'addobject {c.local(w)}' for w in self.who]


class Rm(A):
    def __init__(self, *who):
        self.who = who

    def lines(self, c):
        return [f'removeobject {c.local(w)}' for w in self.who]


class Leave(A):
    """the screen fades out, these people are gone, and back in"""
    def __init__(self, *who):
        self.who = who

    def lines(self, c):
        return (['fadescreen FADE_TO_BLACK'] + [f'removeobject {c.local(w)}' for w in self.who]
                + ['fadescreen FADE_FROM_BLACK'])


class Raw(A):
    def __init__(self, *lines):
        self.raw = list(lines)

    def lines(self, c):
        return list(self.raw)


class Sound(A):
    def __init__(self, se, wait=True):
        self.se, self.wait = se, wait

    def lines(self, c):
        return [f'playse {self.se}'] + (['waitse'] if self.wait else [])


class Cry(A):
    def __init__(self, species):
        self.species = species

    def lines(self, c):
        return [f'playmoncry SPECIES_{self.species}, CRY_MODE_ENCOUNTER', 'waitmoncry']


class Delay(A):
    def __init__(self, n):
        self.n = n

    def lines(self, c):
        return [f'delay {self.n}']


class Flash(A):
    def lines(self, c):
        return ['call PW_Shadow_EventScript_Flash']


class Fade(A):
    def lines(self, c):
        return ['fadescreen FADE_TO_BLACK', 'fadescreen FADE_FROM_BLACK']


class Aura(A):
    """the Snag Machine reacts to a Shadow Pokémon (who)"""
    def __init__(self, who):
        self.who = who

    def lines(self, c):
        return [f'setvar VAR_0x800B, {c.local(self.who)}', 'call PW_Shadow_EventScript_Aura']


class Item(A):
    def __init__(self, item, count=1):
        self.item, self.count = item, count

    def lines(self, c):
        return [f'giveitem ITEM_{self.item}, {self.count}']


class GiveShadow(A):
    """a Shadow Pokémon for the player"""
    def __init__(self, species, level):
        self.species, self.level = species, level

    def lines(self, c):
        return [f'setvar VAR_0x8004, SPECIES_{self.species}', f'setvar VAR_0x8005, {self.level}',
                'special PW_ShadowGiveShadowMon', 'playfanfare MUS_OBTAIN_ITEM', 'waitfanfare']


class SetFlag(A):
    def __init__(self, flag):
        self.flag = flag

    def lines(self, c):
        return [f'setflag {self.flag}']


class If(A):
    """If(cond, [then], [else]): cond is ('flag', F) / ('unset', F) / ('var', V, op, n) / ('special', S) (VAR_RESULT
    TRUE) / ('result', n) (VAR_RESULT == n, after the actions before)"""
    def __init__(self, cond, then, other=()):
        self.cond, self.then, self.other = cond, list(then), list(other)

    def lines(self, c):
        k = c.new_label('If')
        els, end = f'{k}_Else', f'{k}_End'
        cond = self.cond
        out = []
        if cond[0] == 'flag':
            out.append(f'goto_if_unset {cond[1]}, {els}')
        elif cond[0] == 'unset':
            out.append(f'goto_if_set {cond[1]}, {els}')
        elif cond[0] == 'special':
            out += [f'specialvar VAR_RESULT, {cond[1]}', f'goto_if_ne VAR_RESULT, TRUE, {els}']
        elif cond[0] == 'special2':     # the player has a Shadow Pokémon of this species (snagged already)
            out += [f'setvar VAR_0x8004, SPECIES_{cond[1]}', 'specialvar VAR_RESULT, PW_ShadowHasShadowSpecies',
                    f'goto_if_ne VAR_RESULT, TRUE, {els}']
        elif cond[0] == 'result':
            out.append(f'goto_if_ne VAR_RESULT, {cond[1]}, {els}')
        elif cond[0] == 'var':
            neg = {'==': 'ne', '!=': 'eq', '>=': 'lt', '<': 'ge', '>': 'le', '<=': 'gt'}[cond[2]]
            out.append(f'goto_if_{neg} {cond[1]}, {cond[3]}, {els}')
        else:
            raise ValueError(cond)
        for a in self.then:
            out += a.lines(c)
        out += [f'goto {end}', f'{els}:']
        for a in self.other:
            out += a.lines(c)
        out.append(f'{end}:')
        return out


class Battle(A):
    """a single battle the scene starts: Battle(trainer suffix, beat name) (TRAINER_PW_SHADOW_<suffix>, the B beat's
    _Intro / _Defeat). intro=False when the intro was said already"""
    def __init__(self, trainer, beat, intro=True):
        self.trainer, self.beat, self.intro = trainer, beat, intro

    def lines(self, c):
        k = c.new_label('Won')
        return [f'pw_shadow_battle TRAINER_PW_SHADOW_{self.trainer}, PW_Text_{self.beat}_Intro, '
                f'PW_Text_{self.beat}_Defeat, {k}', f'{k}:', 'lockall', 'special PW_ShadowBufferStrings']


def _half_party(c, then):
    k = c.new_label('Half')
    return [f'{k}:', 'special SavePlayerParty', 'fadescreen FADE_TO_BLACK', 'special ChooseHalfPartyForBattle',
            f'goto_if_ne VAR_RESULT, 0, {k}_Go', 'special LoadPlayerParty', 'msgbox PW_Text_ShadowK3_Ready, MSGBOX_DEFAULT',
            'closemessage', f'goto {k}', f'{k}_Go:'] + then


class Multi(A):
    """the player and a partner against two trainers (b=None: one trainer, sending out two at a time).
    partner is a PARTNER_PW_SHADOW_ suffix, 'SILVER' (his starter by the player's), 'RIVAL<tier>' (Hoenn's) or 'BARRY<tier>' (Sinnoh's)"""
    def __init__(self, a, beat_a, b, beat_b, partner, intro=True):
        self.a, self.beat_a, self.b, self.beat_b, self.partner, self.intro = a, beat_a, b, beat_b, partner, intro

    def battle(self, partner):
        if self.b:
            return (f'multi_2_vs_2 TRAINER_PW_SHADOW_{self.a}, PW_Text_{self.beat_a}_Defeat, '
                    f'TRAINER_PW_SHADOW_{self.b}, PW_Text_{self.beat_b}_Defeat, PARTNER_PW_SHADOW_{partner}')
        return f'multi_2_vs_1 TRAINER_PW_SHADOW_{self.a}, PW_Text_{self.beat_a}_Defeat, PARTNER_PW_SHADOW_{partner}'

    def lines(self, c):
        k = c.new_label('Multi')
        out = []
        if self.intro:
            out.append(f'msgbox PW_Text_{self.beat_a}_Intro, MSGBOX_DEFAULT')
            if self.b and self.beat_b != self.beat_a:
                out.append(f'msgbox PW_Text_{self.beat_b}_Intro, MSGBOX_DEFAULT')
            out.append('closemessage')
        if self.partner in ('SILVER', 'SILVER10'):     # his starter's line by the player's
            p = self.partner
            go = ['specialvar VAR_RESULT, PW_ShadowSilverStarter',
                  f'goto_if_eq VAR_RESULT, 1, {k}_S1', f'goto_if_eq VAR_RESULT, 2, {k}_S2',
                  self.battle(f'{p}_0'), f'goto {k}_Done',
                  f'{k}_S1:', self.battle(f'{p}_1'), f'goto {k}_Done',
                  f'{k}_S2:', self.battle(f'{p}_2'), f'{k}_Done:']
        elif self.partner.startswith('BARRY'):          # Barry, with the starter strong against the player's (Sinnoh)
            p = self.partner
            go = ['specialvar VAR_RESULT, PW_ShadowSinnohBarry',
                  f'goto_if_eq VAR_RESULT, 1, {k}_B1', f'goto_if_eq VAR_RESULT, 2, {k}_B2',
                  self.battle(f'{p}_0'), f'goto {k}_Done',
                  f'{k}_B1:', self.battle(f'{p}_1'), f'goto {k}_Done',
                  f'{k}_B2:', self.battle(f'{p}_2'), f'{k}_Done:']
        elif self.partner.startswith('HOP'):            # Hop, with his starter from Galar's story
            p = self.partner
            go = ['specialvar VAR_RESULT, PW_ShadowGalarHop',
                  f'goto_if_eq VAR_RESULT, 1, {k}_H1', f'goto_if_eq VAR_RESULT, 2, {k}_H2',
                  self.battle(f'{p}_0'), f'goto {k}_Done',
                  f'{k}_H1:', self.battle(f'{p}_1'), f'goto {k}_Done',
                  f'{k}_H2:', self.battle(f'{p}_2'), f'{k}_Done:']
        elif self.partner.startswith('RIVAL'):          # May or Brendan, with the starter strong against the player's
            p = self.partner
            go = ['specialvar VAR_RESULT, PW_ShadowHoennRival']
            go += [f'goto_if_eq VAR_RESULT, {i}, {k}_R{i}' for i in range(1, 6)]
            go += [self.battle(f'{p}_0'), f'goto {k}_Done']
            for i in range(1, 6):
                go += [f'{k}_R{i}:', self.battle(f'{p}_{i}'), f'goto {k}_Done']
            go.append(f'{k}_Done:')
        else:
            go = [self.battle(self.partner)]
        out += _half_party(c, go)
        out += ['goto_if_ne VAR_RESULT, 1, PW_Shadow_EventScript_LostMulti', 'lockall', 'special PW_ShadowBufferStrings']
        return out


class Wild(A):
    """a wild Shadow Pokémon (only the Snag Machine catches it). VAR_RESULT afterwards: TRUE if it was snagged"""
    def __init__(self, species, level, shiny=False):
        self.species, self.level, self.shiny = species, level, shiny

    def lines(self, c):
        return [f'setwildbattle SPECIES_{self.species}, {self.level}', f'setvar VAR_0x8004, {int(self.shiny)}',
                'special PW_ShadowMakeWildShadow', 'dowildbattle', 'lockall', 'special PW_ShadowBufferStrings',
                'specialvar VAR_RESULT, PW_ShadowWildSnagged']


class Finish(A):
    """the mission's end: everyone (these people and Emma) goes, and the mission is done"""
    def __init__(self, *who):
        self.who = who

    def lines(self, c):
        return (['fadescreen FADE_TO_BLACK', 'destroyfollowernpc'] + [f'removeobject {c.local(w)}' for w in self.who]
                + [f'setvar VAR_0x8004, {c.m.const}', 'call PW_Shadow_EventScript_Finish', 'fadescreen FADE_FROM_BLACK'])


class Warp(A):
    def __init__(self, map, x, y):
        self.map, self.x, self.y = map, x, y

    def lines(self, c):
        return [f'warp MAP_{c.map_const(self.map)}, {self.x}, {self.y}', 'waitstate']


def movement_label(cmds):
    h = hashlib.md5(' '.join(cmds).encode()).hexdigest()[:8]
    return f'PW_ShadowGen_Mv_{h}'
