"""The Shadow story's Johto chapter, Missions 4-10 (johto.py has 1-3 and the notes)."""
from .core import (Mission, Person as P, Step, Msg, Close, Move, Emote, Face, Add, Rm, Leave, Raw, Sound, Cry, Delay,
                   Flash, Fade, Aura, Item, GiveShadow, SetFlag, If, Battle, Multi, Wild, Finish)

R = 'Johto'
SILVER = 'OBJ_EVENT_GFX_HNS_SILVER'
GM = 'OBJ_EVENT_GFX_PW_SHADOW_CIPHER_GRUNT_M'
GF = 'OBJ_EVENT_GFX_PW_SHADOW_CIPHER_GRUNT_F'
ROCKET = 'OBJ_EVENT_GFX_ROCKET_M'
ROCKET_F = 'OBJ_EVENT_GFX_ROCKET_F'
SCI = 'OBJ_EVENT_GFX_SCIENTIST'
PROTON, PETREL = 'OBJ_EVENT_GFX_HNS_PROTON', 'OBJ_EVENT_GFX_HNS_PETREL'
ARIANA, ARCHER = 'OBJ_EVENT_GFX_HNS_ARIANA', 'OBJ_EVENT_GFX_HNS_ARCHER'
VESPER = 'OBJ_EVENT_GFX_PW_SHADOW_VESPER'


def Say(*labels):
    return [Msg(l) for l in labels]


def J(n, s):
    return f'ShadowJ{n}_{s:02d}'


LATE = []

# ---------------------------------------------------------------- 4: Mahogany Town, the Rocket Hideout
H1, H2, H3 = 'RocketHideout_B1F_Hns', 'RocketHideout_B2F_Hns', 'RocketHideout_B3F_Hns'
LATE.append(Mission(
    R, 4, 'Mahogany Town', "The souvenir shop's\nhidden stairs are in\nuse again.", 'The souvenir shop', 16,
    'MAX_ELIXIR', 2, 'IsClosed(SHADOW_J1) && IsClosed(SHADOW_J3)', ('Mahoganytown_Hns', ('warp', 1)), J(4, 2),
    people=[
        P('silver_meet', SILVER, shown='meet', at='meet'),
        P('proton_meet', PROTON, shown='meet', at='meet'),
        P('proton1', PROTON, shown=('b1f', 'b2f'), at='b1f', slot=0),
        P('silver1', SILVER, shown=('b1f', 'b2f'), at='b1f', slot='side'),
        P('j05', GM, shown=('b1f', 'end'), at='b1f', slot=2, trainer=('J4_J05', 'ShadowJ4_J05')),
        P('j06', GF, shown=('b1f', 'end'), at='b1f', slot=3, trainer=('J4_J06', 'ShadowJ4_J06')),
        P('proton2', PROTON, shown=('b2f', 'b3f'), at='b2f', slot=1),
        P('silver2', SILVER, shown=('b2f', 'b3f'), at='b2f', slot='side'),
        P('j07', GM, shown=('b2f', 'b3f'), at='b2f', slot=0),
        P('j08', GF, shown=('b2f', 'b3f'), at='b2f', slot=2),
        P('proton3', PROTON, shown=('b3f', 'end'), at='b3f', slot=0),
        P('silver3', SILVER, shown=('b3f', 'end'), at='b3f', slot='side'),
    ],
    meeting=Say(J(4, 3)) + [Close(), Leave('silver_meet', 'proton_meet')],
    steps=[
        Step('b1f', H1, anchor=('warp', 0), on=('talk', 'proton1'), actions=[Msg(J(4, 4)), Close()]),
        Step('b2f', H2, anchor=('warp', 0), on=('talk', 'proton2'), actions=[
            Msg(J(4, 5)), Close(), Msg(J(4, 6)), Close(), Emote('proton2', '...'), Msg(J(4, 7)), Close(),
            Multi('J4_J07', 'ShadowJ4_J07', 'J4_J08', 'ShadowJ4_J07', 'SILVER')]),
        Step('b2f_after', H2, chain=True, actions=[Leave('j07', 'j08')]),
        Step('b3f', H3, anchor=('warp', 0), on=('talk', 'proton3'), actions=[
            Msg(J(4, 8)), Close(), Msg(J(4, 9)), Close(), Msg(J(4, 10)), Close(), Msg(J(4, 11)), Close(),
            Leave('proton3'), Msg(J(4, 12)), Close(), Finish('silver3')]),
    ]))

# ---------------------------------------------------------------- 5: Goldenrod Underground
UE, US = 'GoldenrodCity_UndergroundEntrance_Hns', 'GoldenrodCity_UndergroundStorage_Hns'
LATE.append(Mission(
    R, 5, 'Goldenrod City', 'Shadow Pokémon sold\nunder the Department\nStore.', 'The Underground', 18,
    'LUCKY_EGG', 1, 'IsClosed(SHADOW_J4)', (UE, ('warp', 2)), J(5, 2),
    people=[
        P('whitney_meet', 'OBJ_EVENT_GFX_HNS_WHITNEY', shown='meet', at='meet'),
        P('old1', ROCKET, shown=('stall', 'sellers'), at='stall', slot=1),
        P('old2', ROCKET_F, shown=('stall', 'sellers'), at='stall', slot=2),
        P('ariana', ARIANA, shown=('stall', 'end'), at='stall', slot=0),
        P('j09', GM, shown=('multi', 'after'), at='stall', slot=3),
        P('j10', GF, shown=('multi', 'after'), at='stall', slot=4),
        P('j11', GM, shown=('multi', 'after'), at='stall', slot=5),
        P('whitney', 'OBJ_EVENT_GFX_HNS_WHITNEY', shown=('multi', 'end'), at='stall', slot='side'),
    ],
    meeting=Say(J(5, 3)) + [Close(), Leave('whitney_meet')],
    steps=[
        Step('stall', US, anchor=('warp', 1), on=('talk', 'old1'), actions=[
            Msg(J(5, 4)), Raw('multichoice 0, 0, MULTI_YESNO, TRUE'),
            If(('result', 0), [Msg(J(5, 5))], [Msg(J(5, 6))]), Close(), Msg(J(5, 7)), Close(),
            Battle('J5_ARIANA', 'ShadowJ5_Battle1ExecutiveAriana')]),
        Step('sellers', US, chain=True, actions=[
            Add('j09', 'j10', 'j11'), Msg(J(5, 8)), Close(), Leave('old1', 'old2'), Add('whitney'), Msg(J(5, 9)),
            Msg(J(5, 10)), Close()]),
        Step('multi', US, chain=True, actions=[Multi('J5_J09', 'ShadowJ5_J09', 'J5_J10', 'ShadowJ5_J09', 'WHITNEY')]),
        Step('dealer', US, chain=True, actions=[Battle('J5_J11', 'ShadowJ5_Battle3TheDealerGruntJ11')]),
        Step('after', US, chain=True, actions=[
            Leave('j09', 'j10', 'j11'), Msg(J(5, 11)), Close(), Msg(J(5, 12)), Close(), Leave('ariana'),
            Msg(J(5, 13)), Close(), Finish('whitney')]),
    ]))

# ---------------------------------------------------------------- 6: Ecruteak City, the Burned Tower
B1, BB = 'BurnedTower_1F_Hns', 'BurnedTower_B1F_Hns'
LATE.append(Mission(
    R, 6, 'Ecruteak City', 'People in armour\nmeasure the Burned\nTower at night.', 'The Burned Tower', 20,
    'SACRED_ASH', 1, 'IsClosed(SHADOW_J4)', ('EcruteakCity_Hns', ('warp', 2)), J(6, 2),
    people=[
        P('silver_meet', SILVER, shown='meet', at='meet'),
        P('eusine_meet', 'OBJ_EVENT_GFX_HNS_EUSINE', shown='meet', at='meet'),
        P('morty', 'OBJ_EVENT_GFX_HNS_MORTY', shown=('morty', 'b1f'), at='morty', slot=0),
        P('petrel', SCI, shown=('b1f', 'end'), at='b1f', slot=0),
        P('sci', SCI, shown=('b1f', 'after'), at='b1f', slot=1),
        P('j12', GM, shown=('b1f', 'after'), at='b1f', slot=2),
        P('j13', GF, shown=('b1f', 'after'), at='b1f', slot=3),
        P('silver', SILVER, shown=('b1f', 'end'), at='b1f', slot='side'),
        P('eusine', 'OBJ_EVENT_GFX_HNS_EUSINE', shown=('b1f', 'end'), at='b1f', slot='side'),
    ],
    meeting=Say(J(6, 3)) + [Close(), Leave('silver_meet', 'eusine_meet')],
    steps=[
        Step('morty', B1, anchor=('warp', 0), on=('talk', 'morty'), actions=[Msg(J(6, 4)), Close()]),
        Step('b1f', BB, anchor=('warp', 1), on=('talk', 'petrel'), actions=[
            Msg(J(6, 5)), Close(), Cry('HOUNDOOM'), Msg(J(6, 6)), Close(), Emote('j12'), Emote('j13'),
            Msg(J(6, 7)), Close(), Multi('J6_J12', 'ShadowJ6_J12', 'J6_J13', 'ShadowJ6_J12', 'SILVER')]),
        Step('sci', BB, chain=True, actions=[Leave('j12', 'j13'), Battle('J6_SCI', 'ShadowJ6_BattleCipherScientist')]),
        Step('after', BB, chain=True, actions=[
            Leave('sci'), Msg(J(6, 8)), Close(), Msg(J(6, 9)), Close(), Leave('petrel'), Msg(J(6, 10)), Close(),
            Finish('silver', 'eusine')]),
    ]))

# ---------------------------------------------------------------- 7: Cianwood City and Olivine City
CW, OL = 'CianwoodCity_Hns', 'OlivineCity_Hns'
LATE.append(Mission(
    R, 7, 'Cianwood City', "The Pharmacy's\nSecretPotion was\nall stolen.", 'The Pharmacy', 24, 'MAX_POTION', 5,
    'IsClosed(SHADOW_J5) && IsClosed(SHADOW_J6)', (CW, ('warp', 6)), J(7, 2),
    people=[
        P('chuck', 'OBJ_EVENT_GFX_HNS_CHUCK', shown='meet', at='meet'),
        P('pharmacist', 'OBJ_EVENT_GFX_MAN_1', shown='meet', at='meet'),
        P('j14', GM, shown=('beach', 'harbor'), at='beach', slot=0),
        P('jasmine', 'OBJ_EVENT_GFX_HNS_JASMINE', shown=('harbor', 'end'), at='harbor', slot='side'),
        P('ariana', ARIANA, shown=('harbor', 'end'), at='harbor', slot=0),
        P('j15', GM, shown=('harbor', 'after'), at='harbor', slot=1),
        P('j16', GF, shown=('harbor', 'after'), at='harbor', slot=2),
    ],
    meeting=Say(J(7, 3)) + [Close(), Leave('chuck', 'pharmacist')],
    steps=[
        Step('beach', CW, anchor=('warp', 5), on=('talk', 'j14'), actions=[
            Battle('J7_J14', 'ShadowJ7_BattleTheBeachLookoutGruntJ14')]),
        Step('harbor', OL, anchor=('warp', 7), on=('talk', 'jasmine'), actions=[
            Leave('j14'), Msg(J(7, 4)), Close(), Msg(J(7, 5)), Close(),
            Multi('J7_J15', 'ShadowJ7_J15', 'J7_J16', 'ShadowJ7_J15', 'ARIANA')]),
        Step('after', OL, chain=True, actions=[
            Leave('j15', 'j16'), Msg(J(7, 7)), Close(), Msg(J(7, 8)), Close(), Leave('ariana'), Msg(J(7, 9)),
            Close(), Item('SECRET_POTION'), Msg(J(7, 10)), Close(), Finish('jasmine')]),
    ]))

# ---------------------------------------------------------------- 8: Lake of Rage
LR = 'LakeOfRage_Hns'
LATE.append(Mission(
    R, 8, 'Lake of Rage', 'A red Gyarados with\na dark aura is\nrampaging.', 'The lake shore', 28, 'DRAGON_SCALE', 1,
    'IsClosed(SHADOW_J7)', (LR, ('warp', 0)), J(8, 2),
    people=[
        P('silver_meet', SILVER, shown='meet', at='meet'),
        P('lance_meet', 'OBJ_EVENT_GFX_LANCE', shown='meet', at='meet'),
        P('archer', ARCHER, shown=('archer', 'end'), at='archer', slot=0),
        P('silver', SILVER, shown=('archer', 'end'), at='archer', slot='side'),
        P('gyarados', 'OBJ_EVENT_GFX_HNS_SHINY_GYARADOS', at='archer', slot=1),
        P('lance', 'OBJ_EVENT_GFX_LANCE', at='archer', slot=2),
    ],
    meeting=Say(J(8, 3)) + [Close(), Leave('silver_meet', 'lance_meet')],
    steps=[
        Step('archer', LR, anchor=('warp', 1), on=('talk', 'archer'), actions=[
            Msg(J(8, 4)), Close(), Emote('archer'), Msg(J(8, 5)), Close(), Msg(J(8, 6)), Close(), Msg(J(8, 7)),
            Close(), Battle('J8_ARCHER', 'ShadowJ8_BattleExecutiveArcher')]),
        Step('gyarados', LR, chain=True, actions=[
            Add('gyarados', 'lance'), Cry('GYARADOS'), Aura('gyarados'), Msg(J(8, 8)), Close(),
            Wild('GYARADOS', 78, shiny=True),
            If(('result', 'TRUE'), [Msg(J(8, 9))], [Msg(J(8, 10))]), Rm('gyarados'),
            Msg(J(8, 11)), Close(), Leave('archer'), Msg(J(8, 12)), Close(), Finish('silver', 'lance')]),
    ]))

# ---------------------------------------------------------------- 9: the Whirl Islands
WC = 'WhirlIslands_LugiaChamber_Hns'
LATE.append(Mission(
    R, 9, 'Whirl Islands', 'Divers in armour\nare going into the\nWhirl Islands.', 'Route 41', 32,
    'GOLD_BOTTLE_CAP', 1, 'IsClosed(SHADOW_J8)', ('Route41_Hns', ('warp', 1)), J(9, 2),
    people=[
        P('silver_meet', SILVER, shown='meet', at='meet'),
        P('j17', GM, shown=('chamber', 'end'), near=('WhirlIslands_B1F_Hns', ('warp', 3)), trainer=('J9_J17', 'ShadowJ9_J17')),
        P('j18', GF, shown=('chamber', 'end'), near=('WhirlIslands_B2F_Hns', ('warp', 1)), trainer=('J9_J18', 'ShadowJ9_J18')),
        P('archer', ARCHER, shown=('chamber', 'end'), at='chamber', slot=0),
        P('sci', SCI, shown=('chamber', 'after'), at='chamber', slot=1),
        P('j19', GM, shown=('chamber', 'after'), at='chamber', slot=2),
        P('j20', GF, shown=('chamber', 'after'), at='chamber', slot=3),
        P('silver', SILVER, shown=('chamber', 'end'), at='chamber', slot='side'),
    ],
    meeting=Say(J(9, 3)) + [Close(), Leave('silver_meet')],
    steps=[
        Step('chamber', WC, anchor=('warp', 0), on=('talk', 'archer'), actions=[
            Msg(J(9, 4)), Close(), Emote('archer', '...'), Msg(J(9, 5)), Close(), Emote('j19'), Emote('j20'),
            Msg(J(9, 6)), Close(), Leave('sci'), Multi('J9_J19', 'ShadowJ9_J19', 'J9_J20', 'ShadowJ9_J19', 'SILVER')]),
        Step('after', WC, chain=True, actions=[
            Leave('j19', 'j20'), Msg(J(9, 7)), Close(), Msg(J(9, 8)), Close(), Leave('archer'), Msg(J(9, 9)), Close(),
            Finish('silver')]),
    ]))

# ---------------------------------------------------------------- 10: the Goldenrod Radio Tower (the Boss Encounter)
GC = 'GoldenrodCity_Hns'
RT = ['GoldenrodCity_RadioTower_%dF_Hns' % i for i in range(1, 6)]
EXECS = [('proton', PROTON), ('petrel', PETREL), ('ariana', ARIANA), ('archer', ARCHER)]
SINNOH_DONE = 'FLAG_PW_SHADOW_SINNOH_DONE'
LATE.append(Mission(
    R, 10, 'Goldenrod City', 'Cipher Rocket has\ntaken the Radio\nTower.', 'The Radio Tower', 60, 'MASTER_BALL', 1,
    'TRUE', (GC, ('warp', 7)), J(10, 2),
    people=[
        P('silver_meet', SILVER, shown='meet', at='meet'),
        P('silver', SILVER, shown=('outside', 'vesper'), at='outside', slot='side'),
        P('j21', GM, shown=('outside', 'execs'), at='outside', slot=0),
        P('j22', GF, shown=('outside', 'execs'), at='outside', slot=1),
        P('j23', GM, shown=('execs', 'execs'), at='outside', slot=2),
        P('g1', GF, shown=('execs', 'execs'), at='outside', slot=3),
    ] + [P(f'{n}_out', g, at='outside', slot=4 + i) for i, (n, g) in enumerate(EXECS)] + [
        # each Executive holds a floor's stairs on the way up
        P(f'{n}_floor', g, shown=('vesper', 'end'), near=(RT[i], ('warp', 0)), text=J(10, 7 + i))
        for i, (n, g) in enumerate(EXECS)] + [
        P('vesper', VESPER, shown=('vesper', 'giovanni'), at='vesper', slot=0),
        P('silver5', SILVER, shown=('vesper', 'end'), at='vesper', slot='side'),
        P('lugia', 'OBJ_EVENT_GFX_SPECIES(LUGIA)', at='vesper', slot=1),
        P('giovanni', 'OBJ_EVENT_GFX_GIOVANNI', at='vesper', slot=2),
        P('mewtwo', 'OBJ_EVENT_GFX_MEWTWO', at='vesper', slot=3),
    ] + [P(f'{n}_5f', g, at='vesper', slot=4 + i) for i, (n, g) in enumerate(EXECS)],
    meeting=Say(J(10, 3)) + [Close(), Leave('silver_meet')],
    steps=[
        Step('outside', GC, anchor=('warp', 7), on=('talk', 'j21'), actions=[
            Msg(J(10, 4)), Close(), Multi('J10_J21', 'ShadowJ10_J21', 'J10_J22', 'ShadowJ10_J21', 'SILVER')]),
        Step('execs', GC, chain=True, actions=[
            Add('j23', 'g1'), Msg(J(10, 5)), Close(), Add('proton_out', 'petrel_out', 'ariana_out', 'archer_out'),
            Msg(J(10, 6)), Close(),
            Leave('j21', 'j22', 'j23', 'g1', 'proton_out', 'petrel_out', 'ariana_out', 'archer_out', 'silver')]),
        Step('vesper', RT[4], anchor=('warp', 0), actions=[
            Msg(J(10, 11)), Close(), Face('vesper', 'player'), Msg(J(10, 12)), Close(),
            If(('flag', 'FLAG_SHADOW_DONE_START + SHADOW_K10'), [Msg(J(10, 13)), Close()]),
            Msg(J(10, 14)), Close(), Flash(), Sound('SE_M_TELEPORT'), Add('lugia'), Cry('LUGIA'), Msg(J(10, 15)),
            Close(),
            If(('special', 'PW_ShadowMetLugia'), [Msg(J(10, 16))], [Msg(J(10, 17))]), Close(),
            Msg(J(10, 18)), Close(), Msg(J(10, 19)), Close(), Aura('lugia'), Cry('LUGIA'), Msg(J(10, 20)), Close(),
            Rm('lugia'),
            Multi('J10_VESPER', 'ShadowJ10_BattleAdminVesper', None, None, 'EMMA_J10')]),
        Step('giovanni', RT[4], chain=True, actions=[
            If(('special2', 'LUGIA'), [SetFlag('FLAG_PW_SHADOW_JOHTO_LUGIA_SNAGGED'), Msg(J(10, 22))],
               [Msg(J(10, 23))]), Close(),
            Msg(J(10, 24)), Close(), Msg(J(10, 25)), Close(), Flash(), Rm('vesper'), Msg(J(10, 26)), Close(),
            Msg(J(10, 27)), Close(),
            Flash(), Sound('SE_M_TELEPORT'), Add('giovanni'), Emote('silver5'), Msg(J(10, 28)), Close(),
            If(('flag', SINNOH_DONE), [Msg(J(10, 29))], [
                If(('flag', 'FLAG_KT_SYS_GAME_CLEAR'), [Msg(J(10, 30))], [
                    If(('var', 'VAR_TOHJO_FALLS_GIOVANNI_STATE', '==', 2), [Msg(J(10, 31))], [Msg(J(10, 32))])])]),
            Close(), Msg(J(10, 33)), Close(), Add('mewtwo'), Cry('MEWTWO'), Msg(J(10, 34)), Close(),
            If(('flag', SINNOH_DONE),
               [Multi('J10_GIOVANNI_MEGA', 'ShadowJ10_BattleGiovanni', None, None, 'SILVER10')],
               [Multi('J10_GIOVANNI', 'ShadowJ10_BattleGiovanni', None, None, 'SILVER10')])]),
        Step('finale', RT[4], chain=True, actions=[
            Msg(J(10, 39)), Close(), Msg(J(10, 40)), Close(), Flash(), Rm('giovanni', 'mewtwo'), Msg(J(10, 41)),
            Close(), Add('proton_5f', 'petrel_5f', 'ariana_5f', 'archer_5f'), Msg(J(10, 42)), Close(), Msg(J(10, 43)),
            Close(), Leave('proton_5f', 'petrel_5f', 'ariana_5f', 'archer_5f'), Msg(J(10, 44)), Close(),
            Msg(J(10, 45)), Close(), Leave('silver5'), Msg(J(10, 46)), Close(),
            SetFlag('FLAG_PW_SHADOW_JOHTO_DONE'), Finish()]),
    ]))
