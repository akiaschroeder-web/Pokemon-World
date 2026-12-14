"""The Shadow story's Johto chapter: Silver, the two Rockets, XD001 (the Claude Doc "Shadow Pokémon Story — Johto
Script"; its text is shadow_script/johto.py). See core.py for how a mission is written."""
from .core import (Mission, Person as P, Step, Msg, Close, Move, Emote, Face, Add, Rm, Leave, Raw, Sound, Cry, Delay,
                   Flash, Fade, Aura, Item, GiveShadow, SetFlag, If, Battle, Multi, Wild, Finish)

R = 'Johto'
SILVER = 'OBJ_EVENT_GFX_HNS_SILVER'
GM = 'OBJ_EVENT_GFX_PW_SHADOW_CIPHER_GRUNT_M'
GF = 'OBJ_EVENT_GFX_PW_SHADOW_CIPHER_GRUNT_F'
ROCKET = 'OBJ_EVENT_GFX_ROCKET_M'
ROCKET_F = 'OBJ_EVENT_GFX_ROCKET_F'
SCI = 'OBJ_EVENT_GFX_SCIENTIST'


def Say(*labels):
    return [Msg(l) for l in labels]


def J(n, s):
    return f'ShadowJ{n}_{s:02d}'


MISSIONS = []

# ---------------------------------------------------------------- 1: Azalea Town, Slowpoke Well
W1 = 'SlowpokeWell_B1F_Hns'
MISSIONS.append(Mission(
    R, 1, 'Azalea Town', 'Slowpoke are going\nmissing from the\nwell again.', 'Slowpoke Well', 10, 'SHADOW_BALL', 5,
    'TRUE', ('AzaleaTown_Hns', ('warp', 0)), J(1, 2),
    people=[
        P('silver_meet', SILVER, shown='meet', at='meet'),
        P('silver', SILVER, shown=('grunts', 'end'), at='grunts', slot='side'),
        P('slowpoke', 'OBJ_EVENT_GFX_SPECIES(SLOWPOKE)', shown=('grunts', 'multi'), at='grunts', slot=0),
        P('old1', ROCKET, shown=('grunts', 'multi'), at='grunts', slot=1),
        P('old2', ROCKET_F, shown=('grunts', 'multi'), at='grunts', slot=2),
        P('j01', GM, shown=('multi', 'proton'), at='grunts', slot=3),
        P('j02', GF, shown=('multi', 'proton'), at='grunts', slot=4),
        P('j03', GM, shown=('proton', 'proton'), at='grunts', slot=5),
        P('proton', 'OBJ_EVENT_GFX_HNS_PROTON', shown=('after', 'after'), at='grunts', slot=6),
    ],
    meeting=Say(J(1, 3), J(1, 4)) + [Close(), Leave('silver_meet')],
    steps=[
        Step('grunts', W1, anchor=('warp', 0), actions=[
            Msg(J(1, 5)), Close(), Emote('old1'), Emote('old2'), Msg(J(1, 6)), Close(),
            Add('j01', 'j02'), Msg(J(1, 7)), Close(), Leave('old1', 'old2', 'slowpoke'), Msg(J(1, 8)), Close(),
            Battle('J1_J01', 'ShadowJ1_Battle1GruntJ01')]),
        Step('multi', W1, chain=True, actions=[Add('j03'), Multi('J1_J02', 'ShadowJ1_J02', 'J1_J03', 'ShadowJ1_J02', 'SILVER')]),
        Step('proton', W1, chain=True, actions=[
            Leave('j01', 'j02', 'j03'), Add('proton'), Msg(J(1, 9)), Close(),
            Battle('J1_PROTON', 'ShadowJ1_Battle3ExecutiveProton')]),
        Step('after', W1, chain=True, actions=[
            Leave('proton'), Msg(J(1, 10)), Close(), Face('silver', 'player'), Msg(J(1, 11)), Close(), Leave('silver'),
            Msg(J(1, 12)), Close(), Finish()]),
    ]))

# ---------------------------------------------------------------- 2: Ilex Forest
IL = 'IlexForest_Hns'
FARFETCHD = 'OBJ_EVENT_GFX_SPECIES(FARFETCHD)'
MISSIONS.append(Mission(
    R, 2, 'Ilex Forest', "A Farfetch'd with a\ndark aura attacks\npeople in the forest.", 'The forest gate', 12,
    'LEEK', 1, f'IsClosed(SHADOW_J1)', (IL, ('warp', 0)), J(2, 2),
    people=[
        P('apprentice', 'OBJ_EVENT_GFX_YOUNGSTER', shown='meet', at='meet'),
        P('far1', FARFETCHD, IL, 20, 53, 'down', shown=('chase1', 'chase2')),
        P('far2', FARFETCHD, IL, 25, 43, 'down', shown=('chase2', 'chase3')),
        P('far3', FARFETCHD, IL, 21, 32, 'down', shown=('chase3', 'handler')),
        P('j04', GM, IL, 19, 30, 'down', shown=('handler', 'after')),
        P('old', ROCKET, IL, 18, 31, 'right', shown=('handler', 'end')),
    ],
    meeting=Say(J(2, 3)) + [Close(), Leave('apprentice')],
    steps=[
        Step('chase1', IL, on=('talk', 'far1'), actions=[
            Cry('FARFETCHD'), Aura('far1'), Leave('far1'), Msg(J(2, 4)), Close()]),
        Step('chase2', IL, on=('talk', 'far2'), actions=[
            Cry('FARFETCHD'), Aura('far2'), Leave('far2'), Msg(J(2, 5)), Close()]),
        Step('chase3', IL, on=('talk', 'far3'), actions=[
            Cry('FARFETCHD'), Aura('far3'), Msg(J(2, 6)), Close(), Wild('FARFETCHD', 70),
            If(('result', 'TRUE'), [Msg(J(2, 7)), Close()]), Rm('far3')]),
        Step('handler', IL, on=('talk', 'j04'), actions=[
            Msg(J(2, 8)), Close(), Battle('J2_J04', 'ShadowJ2_Battle2GruntJ04')]),
        Step('after', IL, chain=True, actions=[
            Leave('j04'), Msg(J(2, 10)), Close(), Leave('old'), Msg(J(2, 11)), Close(), Finish()]),
    ]))

# ---------------------------------------------------------------- 3: National Park, the Bug-Catching Contest
GATE = 'Gate_NationalPark_Hns'
PARK = 'NationalPark_Normal_Hns'
MISSIONS.append(Mission(
    R, 3, 'National Park', 'The same boy wins\nevery Bug-Catching\nContest.', 'The park gate', 14, 'SILVER_POWDER', 1,
    'IsClosed(SHADOW_J1)', (GATE, ('warp', 1)), J(3, 2),
    people=[
        P('silver_meet', SILVER, shown='meet', at='meet'),
        P('dale', 'OBJ_EVENT_GFX_BUG_CATCHER', shown=('dale', 'judging'), at='dale', slot=0),
        P('judge', 'OBJ_EVENT_GFX_GENTLEMAN_FRLG', shown=('judging', 'after'), at='judging', slot=0),
        P('silver', SILVER, shown=('judging', 'end'), at='judging', slot='side'),
        P('dale2', 'OBJ_EVENT_GFX_BUG_CATCHER', shown=('judging', 'end'), at='judging', slot=1),
        P('petrel', 'OBJ_EVENT_GFX_HNS_PETREL', at='judging', slot=2),
    ],
    meeting=Say(J(3, 3)) + [Close(), Leave('silver_meet')],
    steps=[
        Step('dale', PARK, anchor=('warp', 0), on=('talk', 'dale'), actions=[
            Msg(J(3, 4)), Close(), Emote('dale'), Msg(J(3, 5)), Close(),
            Battle('J3_DALE', 'ShadowJ3_Battle1BugCatcherDale')]),
        Step('judging', GATE, anchor=('warp', 1), on=('talk', 'judge'), actions=[
            Msg(J(3, 6)), Close(), Flash(), Rm('judge'), Add('petrel'), Msg(J(3, 7)), Close(),
            Battle('J3_PETREL', 'ShadowJ3_Battle2ExecutivePetrel')]),
        Step('after', GATE, chain=True, actions=[
            Leave('petrel'), Msg(J(3, 8)), Close(),
            If(('special2', 'SCYTHER'), [], [GiveShadow('SCYTHER', 70)]),
            If(('special2', 'HERACROSS'), [], [GiveShadow('HERACROSS', 70)]),
            Msg(J(3, 9)), Close(), Finish('silver', 'dale2')]),
    ]))


from .johto_late import LATE  # noqa: E402
MISSIONS += LATE
