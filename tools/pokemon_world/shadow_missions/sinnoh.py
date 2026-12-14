"""The Shadow story's Sinnoh chapter: Cipher Galactic, the creators' essence, Cyrus at Spear Pillar (the Claude Doc
"Shadow Pokémon Story — Sinnoh Script"; its text is shadow_script/sinnoh.py). See core.py for how a mission is written.

Simplified from the doc (each scene plays at one spot of its map):
  2. The library grunts are on the top floor.
  4. Only Lake Valor is played; Barry and Looker's Lake Acuity is their call afterwards.
  7. GA-12 waits at Fullmoon's clearing; the boat to Newmoon is a fade.
  8. Looker's warp-panel run is off screen; the grunts guard the first three floors' stairs.
  9. Cynthia's fight with the grunts is off screen.
 10. Cyrus against Vesper is a cutscene; the dawn scene plays back on Mt. Coronet 5F, where the team met.
Cipher Galactic's grunts walk around as Team Galactic's grunts (their own overworlds aren't drawn yet).
"""
from .core import (Mission, Person as P, Step, Msg, Close, Emote, Face, Add, Rm, Leave, Sound, Cry, Flash, Fade,
                   SetFlag, If, Battle, Multi, Finish, Warp)

R = 'Sinnoh'
GM, GF = 'OBJ_EVENT_GFX_SINNOH_GALAXY_GRUNT_M', 'OBJ_EVENT_GFX_SINNOH_GALAXY_GRUNT_F'
BARRY, CYNTHIA, LOOKER = 'OBJ_EVENT_GFX_SINNOH_BARRY', 'OBJ_EVENT_GFX_SINNOH_CYNTHIA', 'OBJ_EVENT_GFX_SINNOH_LOOKER'
MARS, JUPITER = 'OBJ_EVENT_GFX_SINNOH_MARS', 'OBJ_EVENT_GFX_SINNOH_JUPITER'
CHARON, CYRUS = 'OBJ_EVENT_GFX_SINNOH_CHARON', 'OBJ_EVENT_GFX_SINNOH_CYRUS'
VESPER = 'OBJ_EVENT_GFX_PW_SHADOW_VESPER'
JOHTO_DONE = 'FLAG_PW_SHADOW_JOHTO_DONE'      # set: this is Giovanni's second meeting, and Mewtwo Mega Evolves


def Say(*labels):
    return [Msg(l) for l in labels]


def S(n, k):
    return f'ShadowS{n}_{k:02d}'


def Lines(n, *ks):
    out = []
    for k in ks:
        out += [Msg(S(n, k)), Close()]
    return out


MISSIONS = []

# ---------------------------------------------------------------- 1: Lake Verity
LV = 'LakeVerity'
MISSIONS.append(Mission(
    R, 1, 'Lake Verity', 'People in armour\nwith a gold “G” at\nLake Verity at night.', 'Lake Verity', 12, 'SHADOW_BALL',
    5, 'TRUE', ('VerityLakefront', ('warp', 0)), S(1, 2),
    people=[
        P('barry_meet', BARRY, shown='meet', at='meet'),
        P('ga01', GM, shown=('shore', 'after'), at='shore', slot=0),
        P('ga02', GF, shown=('shore', 'after'), at='shore', slot=1),
        P('barry', BARRY, shown=('shore', 'end'), at='shore', slot='side'),
    ],
    meeting=Say(S(1, 3)) + [Close(), Leave('barry_meet')],
    steps=[
        Step('shore', LV, anchor=('warp', 0), actions=Lines(1, 4) + [
            Emote('ga02')] + Lines(1, 5) + [Multi('S1_GA01', 'ShadowS1_Ga01', 'S1_GA02', 'ShadowS1_Ga01', 'BARRY1')]),
        Step('after', LV, chain=True, actions=[Leave('ga01', 'ga02')] + Lines(1, 6, 7) + [Finish('barry')]),
    ]))

# ---------------------------------------------------------------- 2: Canalave Library
L3 = 'CanalaveCity_Library_F3'
MISSIONS.append(Mission(
    R, 2, 'Canalave City', 'Galactic grunts are\ncopying books at\nthe library.', 'Canalave Library', 14,
    'TWISTED_SPOON', 1, 'IsClosed(SHADOW_S1)', ('CanalaveCity', ('warp', 4)), S(2, 2),
    people=[
        P('looker_meet', LOOKER, shown='meet', at='meet'),
        P('ga03', GM, shown=('books', 'second'), at='books', slot=0),
        P('ga04', GF, shown=('books', 'after'), at='books', slot=1),
        P('looker', LOOKER, shown=('books', 'end'), at='books', slot='side'),
    ],
    meeting=Say(S(2, 3)) + [Close(), Leave('looker_meet')],
    steps=[
        Step('books', L3, anchor=('warp', 0), actions=Lines(2, 4) + [
            Emote('ga03'), Battle('S2_GA03', 'ShadowS2_BattleGruntGa03')]),
        Step('second', L3, chain=True, actions=[Leave('ga03'), Face('ga04', 'player'),
                                                Battle('S2_GA04', 'ShadowS2_BattleGruntGa04')]),
        Step('after', L3, chain=True, actions=[Leave('ga04')] + Lines(2, 5) + [Finish('looker')]),
    ]))

# ---------------------------------------------------------------- 3: the Celestic Town ruins
RU = 'CelesticTown_Ruins'
MISSIONS.append(Mission(
    R, 3, 'Celestic Town', "Cynthia's grandmother\nsaw armoured people\nat the ruins.", 'Celestic Town', 16,
    'ODD_KEYSTONE', 1, 'IsClosed(SHADOW_S1)', ('CelesticTown', ('warp', 0)), S(3, 2),
    people=[
        P('cynthia_meet', CYNTHIA, shown='meet', at='meet'),
        P('ga05', GM, shown=('mural', 'after'), at='mural', slot=0),
        P('ga06', GF, shown=('mural', 'after'), at='mural', slot=1),
        P('cynthia', CYNTHIA, shown=('mural', 'end'), at='mural', slot='side'),
    ],
    meeting=Say(S(3, 3)) + [Close(), Leave('cynthia_meet')],
    steps=[
        Step('mural', RU, anchor=('warp', 0), actions=Lines(3, 4) + [
            Multi('S3_GA05', 'ShadowS3_Ga05', 'S3_GA06', 'ShadowS3_Ga05', 'CYNTHIA3')]),
        Step('after', RU, chain=True, actions=[Leave('ga05', 'ga06')] + Lines(3, 5, 6) + [Finish('cynthia')]),
    ]))

# ---------------------------------------------------------------- 4: Lake Valor
VA = 'LakeValor'
MISSIONS.append(Mission(
    R, 4, 'Lake Valor', 'Machines on the\nshores of Lakes\nAcuity and Valor.', 'Lake Valor', 18, 'RARE_CANDY', 3,
    'IsClosed(SHADOW_S2) && IsClosed(SHADOW_S3)', (VA, ('warp', 0)), S(4, 2),
    people=[
        P('looker_meet', LOOKER, shown='meet', at='meet'),
        P('barry_meet', BARRY, shown='meet', at='meet'),
        P('ga07', GM, shown=('machine', 'end'), near=(VA, ('warp', 2)), trainer=('S4_GA07', 'ShadowS4_Ga07')),
        P('ga08', GF, shown=('machine', 'after'), at='machine', slot=0),
    ],
    meeting=Say(S(4, 3)) + [Close(), Leave('looker_meet', 'barry_meet')],
    steps=[
        Step('machine', VA, anchor=('warp', 2), on=('talk', 'ga08'), actions=Lines(4, 4) + [
            Battle('S4_GA08', 'ShadowS4_BattleGruntGa08')]),
        Step('after', VA, chain=True, actions=[Leave('ga08')] + Lines(4, 5) + [Sound('SE_POKENAV_CALL')]
             + Lines(4, 6, 7) + [Finish('ga07')]),
    ]))

# ---------------------------------------------------------------- 5: Snowpoint Temple
B5 = 'SnowpointTemple_B5F'
MISSIONS.append(Mission(
    R, 5, 'Snowpoint City', "The temple's doors\nwere forced open.\nCandice called it in.", 'Snowpoint Temple', 20,
    'NEVER_MELT_ICE', 1, 'IsClosed(SHADOW_S4)', ('SnowpointCity', ('warp', 2)), S(5, 2),
    people=[
        P('cynthia_meet', CYNTHIA, shown='meet', at='meet'),
        P('ga09', GF, shown=('giant', 'end'), near=('SnowpointTemple_B2F', ('warp', 0)),
          trainer=('S5_GA09', 'ShadowS5_Ga09')),
        P('mars', MARS, shown=('giant', 'after'), at='giant', slot=0),
        P('regigigas', 'OBJ_EVENT_GFX_SINNOH_MON_REGIGIGAS', shown=('giant', 'end'), at='giant', slot=1),
        P('cynthia', CYNTHIA, shown=('giant', 'end'), at='giant', slot='side'),
    ],
    meeting=Say(S(5, 3)) + [Close(), Leave('cynthia_meet')],
    steps=[
        Step('giant', B5, anchor=('warp', 0), actions=Lines(5, 4, 5) + [Battle('S5_MARS', 'ShadowS5_BattleMars')]),
        Step('after', B5, chain=True, actions=Lines(5, 6) + [Leave('mars')] + Lines(5, 7)
             + [Finish('cynthia', 'regigigas', 'ga09')]),
    ]))

# ---------------------------------------------------------------- 6: Stark Mountain
R3 = 'StarkMountain_Room3'
MISSIONS.append(Mission(
    R, 6, 'Stark Mountain', 'Charon has been\nseen on Stark\nMountain.', 'Stark Mountain', 22, 'MAGMARIZER', 1,
    'IsClosed(SHADOW_S4)', ('StarkMountain', ('warp', 0)), S(6, 2),
    people=[
        P('looker_meet', LOOKER, shown='meet', at='meet'),
        P('ga10', GM, shown=('chamber', 'end'), near=('StarkMountain_Room1', ('warp', 1)),
          trainer=('S6_GA10', 'ShadowS6_Ga10')),
        P('ga11', GF, shown=('chamber', 'end'), near=('StarkMountain_Room2_West', ('warp', 0)),
          trainer=('S6_GA11', 'ShadowS6_Ga11')),
        P('charon', CHARON, shown=('chamber', 'after'), at='chamber', slot=0),
        P('looker', LOOKER, shown=('chamber', 'end'), at='chamber', slot='side'),
    ],
    meeting=Say(S(6, 3)) + [Close(), Leave('looker_meet')],
    steps=[
        Step('chamber', R3, anchor=('warp', 0), actions=Lines(6, 4, 5) + [Battle('S6_CHARON', 'ShadowS6_BattleCharon')]),
        Step('after', R3, chain=True, actions=Lines(6, 6) + [Flash(), Sound('SE_M_TELEPORT'), Rm('charon')]
             + Lines(6, 7, 8) + [Finish('looker', 'ga10', 'ga11')]),
    ]))

# ---------------------------------------------------------------- 7: Fullmoon and Newmoon Islands
FF, NF = 'FullmoonIsland_Forest', 'NewmoonIsland_Forest'
MISSIONS.append(Mission(
    R, 7, 'Fullmoon Island', "Canalave's sailors\nall have the same\nbad dream.", 'Fullmoon Island', 26, 'LUNAR_WING', 1,
    'IsClosed(SHADOW_S5) && IsClosed(SHADOW_S6)', ('FullmoonIsland', ('warp', 0)), S(7, 2),
    people=[
        P('barry_meet', BARRY, shown='meet', at='meet'),
        P('ga12', GM, shown=('fullmoon', 'boat'), at='fullmoon', slot=0),
        P('barry1', BARRY, shown=('fullmoon', 'newmoon'), at='fullmoon', slot='side'),
        P('jupiter', JUPITER, shown=('newmoon', 'after'), at='newmoon', slot=0),
        P('ga13', GM, shown=('newmoon', 'after'), at='newmoon', slot=1),
        P('barry2', BARRY, shown=('newmoon', 'end'), at='newmoon', slot='side'),
    ],
    meeting=Say(S(7, 3)) + [Close(), Leave('barry_meet')],
    steps=[
        Step('fullmoon', FF, anchor=('warp', 0), on=('talk', 'ga12'), actions=[Battle('S7_GA12', 'ShadowS7_Ga12')]),
        Step('boat', FF, chain=True, actions=[Leave('ga12')] + Lines(7, 4) + [Fade(), Warp(NF, 8, 12)]),
        Step('newmoon', NF, anchor=('warp', 0), actions=Lines(7, 5) + [Emote('jupiter')] + Lines(7, 6) + [
            Multi('S7_JUPITER', 'ShadowS7_Jupiter', 'S7_GA13', 'ShadowS7_Jupiter', 'BARRY7')]),
        Step('after', NF, chain=True, actions=Lines(7, 7) + [Leave('jupiter', 'ga13')] + Lines(7, 8, 9)
             + [Finish('barry2')]),
    ]))

# ---------------------------------------------------------------- 8: the Galactic HQ, Veilstone City
LAB = 'GalacticHQ_Laboratory'
MISSIONS.append(Mission(
    R, 8, 'Veilstone City', "The old Galactic\nbuilding's lights\nare back on.", 'Veilstone City', 30, 'DUBIOUS_DISC', 1,
    'IsClosed(SHADOW_S7)', ('VeilstoneCity', ('warp', 12)), S(8, 2),
    people=[
        P('looker_meet', LOOKER, shown='meet', at='meet'),
        P('ga14', GM, shown=('lab', 'end'), near=('GalacticHQ_1F', ('warp', 0)), trainer=('S8_GA14', 'ShadowS8_Ga14')),
        P('ga15', GF, shown=('lab', 'end'), near=('GalacticHQ_2F', ('warp', 0)), trainer=('S8_GA15', 'ShadowS8_Ga15')),
        P('ga16', GM, shown=('lab', 'end'), near=('GalacticHQ_3F', ('warp', 0)), trainer=('S8_GA16', 'ShadowS8_Ga16')),
        P('charon', CHARON, shown=('lab', 'after'), at='lab', slot=0),
        P('looker', LOOKER, at='lab', slot='side'),
    ],
    meeting=Say(S(8, 3)) + [Close(), Leave('looker_meet')],
    steps=[
        Step('lab', LAB, anchor=('warp', 0), actions=Lines(8, 4) + [Add('looker')] + Lines(8, 5, 6) + [
            Battle('S8_CHARON', 'ShadowS8_BattleCharon')]),
        Step('after', LAB, chain=True, actions=[Flash(), Sound('SE_M_TELEPORT'), Rm('charon')] + Lines(8, 7, 8)
             + [Finish('looker', 'ga14', 'ga15', 'ga16')]),
    ]))

# ---------------------------------------------------------------- 9: Sendoff Spring
SP = 'SendoffSpring'
MISSIONS.append(Mission(
    R, 9, 'Sendoff Spring', 'Cipher Galactic is\nat Sendoff Spring,\nby Turnback Cave.', 'Sendoff Spring', 34,
    'GRISEOUS_CORE', 1, 'IsClosed(SHADOW_S8)', (SP, ('warp', 0)), S(9, 2),
    people=[
        P('cynthia_meet', CYNTHIA, shown='meet', at='meet'),
        P('barry_meet', BARRY, shown='meet', at='meet'),
        P('mars', MARS, shown=('spring', 'after'), at='spring', slot=0),
        P('jupiter', JUPITER, shown=('spring', 'after'), at='spring', slot=1),
        P('ga17', GM, shown=('spring', 'after'), at='spring', slot=2),
        P('barry', BARRY, shown=('spring', 'end'), at='spring', slot='side'),
        P('cynthia', CYNTHIA, shown=('spring', 'end'), at='spring', slot='side'),
    ],
    meeting=Say(S(9, 3)) + [Close(), Leave('cynthia_meet', 'barry_meet')],
    steps=[
        Step('spring', SP, anchor=('warp', 2), on=('talk', 'mars'), actions=Lines(9, 4) + [
            Multi('S9_MARS', 'ShadowS9_Mars', 'S9_JUPITER', 'ShadowS9_Jupiter', 'BARRY9')]),
        Step('after', SP, chain=True, actions=[Emote('ga17')] + Lines(9, 5, 6, 7) + [Leave('mars', 'jupiter', 'ga17')]
             + Lines(9, 8) + [Finish('barry', 'cynthia')]),
    ]))

# ---------------------------------------------------------------- 10: Spear Pillar
C5, C6, PIL = 'MtCoronet_5F', 'MtCoronet_6F', 'SpearPillar'
MISSIONS.append(Mission(
    R, 10, 'Mt. Coronet', 'Vesper is at Spear\nPillar with every\ntank Cipher filled.', 'Mt. Coronet', 70,
    'MASTER_BALL', 1, 'TRUE', (C5, ('warp', 1)), S(10, 2),
    people=[
        P('looker_meet', LOOKER, shown='meet', at='meet'),
        P('barry_meet', BARRY, shown='meet', at='meet'),
        P('cynthia_meet', CYNTHIA, shown='meet', at='meet'),
        P('ga18', GM, shown=('cave', 'pillar'), at='cave', slot=0),
        P('ga19', GF, shown=('cave', 'pillar'), at='cave', slot=1),
        P('cynthia1', CYNTHIA, shown=('cave', 'pillar'), at='cave', slot='side'),
        # the summit
        P('vesper', VESPER, shown=('pillar', 'after'), at='pillar', slot=0),
        P('mars', MARS, shown=('pillar', 'dawn'), at='pillar', slot=1),
        P('jupiter', JUPITER, shown=('pillar', 'dawn'), at='pillar', slot=2),
        P('cynthia2', CYNTHIA, shown=('pillar', 'dawn'), at='pillar', slot='side'),
        P('cyrus', CYRUS, at='pillar', slot=3),
        P('crobat', 'OBJ_EVENT_GFX_SPECIES(CROBAT)', at='pillar', slot=4),
        P('giovanni', 'OBJ_EVENT_GFX_GIOVANNI', at='pillar', slot=5),
        P('mewtwo', 'OBJ_EVENT_GFX_MEWTWO', at='pillar', slot=6),
        # dawn, back where the team met
        P('barry3', BARRY, shown=('dawn', 'end'), at='dawn', slot=0),
        P('looker3', LOOKER, shown=('dawn', 'end'), at='dawn', slot=1),
        P('cynthia3', CYNTHIA, shown=('dawn', 'end'), at='dawn', slot=2),
        P('mars3', MARS, shown=('dawn', 'end'), at='dawn', slot=3),
        P('jupiter3', JUPITER, shown=('dawn', 'end'), at='dawn', slot=4),
    ],
    meeting=Say(S(10, 3)) + [Close(), Leave('looker_meet', 'barry_meet', 'cynthia_meet')],
    steps=[
        Step('cave', C6, anchor=('warp', 0), actions=[
            Emote('ga18'), Multi('S10_GA18', 'ShadowS10_Ga18', 'S10_GA19', 'ShadowS10_Ga18', 'CYNTHIA10')]),
        Step('cleared', C6, chain=True, actions=[Leave('ga18', 'ga19')]),
        Step('pillar', PIL, anchor=('warp', 0), actions=Lines(10, 4) + [Flash(), Sound('SE_THUNDER')] + Lines(10, 5)
             + [Flash()] + Lines(10, 6) + [Cry('CROBAT'), Add('crobat'), Flash(), Add('cyrus'), Emote('mars'),
                                           Emote('jupiter')] + Lines(10, 7, 8)
             # Cyrus against Vesper: the doc's cutscene battle
             + [Cry('GENGAR'), Flash(), Cry('CROBAT'), Flash(), Cry('NAGANADEL'), Flash()] + Lines(10, 9, 10)
             + [Flash(), Sound('SE_M_TELEPORT'), Add('giovanni'),
                If(('flag', JOHTO_DONE), [Msg(S(10, 18)), Close(), Add('mewtwo'), Cry('MEWTWO'), Msg(S(10, 19)), Close()], [
                    If(('flag', 'FLAG_KT_SYS_GAME_CLEAR'), [Msg(S(10, 11))], [
                        If(('var', 'VAR_TOHJO_FALLS_GIOVANNI_STATE', '==', 2), [Msg(S(10, 12))], [
                            Msg(S(10, 13)), Close(),
                            If(('flag', 'FLAG_HNS_SYS_GAME_CLEAR'), [Msg(S(10, 14))], [Msg(S(10, 15))]), Close(),
                            Msg(S(10, 16))])]), Close(),
                    Add('mewtwo'), Cry('MEWTWO'), Msg(S(10, 17)), Close()])]
             + Lines(10, 20) + [
                If(('flag', JOHTO_DONE),
                   [Multi('S10_GIOVANNI_MEGA', 'ShadowS10_BattleGiovanni', None, None, 'CYNTHIA10G')],
                   [Multi('S10_GIOVANNI', 'ShadowS10_BattleGiovanni', None, None, 'CYNTHIA10G')])]),
        Step('after', PIL, chain=True, actions=[Flash()] + Lines(10, 24) + [
            If(('flag', JOHTO_DONE), [Msg(S(10, 26))], [Msg(S(10, 25))]), Close(),
            Flash(), Sound('SE_M_TELEPORT'), Rm('giovanni', 'mewtwo'), Cry('CROBAT')] + Lines(10, 27) + [
            Flash(), Rm('vesper')] + Lines(10, 28, 29, 30) + [
            If(('special', 'PW_ShadowHasPurifiedMon'), [Msg(S(10, 31)), Close()]),
            Flash(), Rm('cyrus', 'crobat')] + Lines(10, 32) + [Fade(), Warp(C5, 3, 21)]),
        Step('dawn', C5, anchor=('warp', 1), actions=Lines(10, 33, 34, 35) + [
            SetFlag('FLAG_PW_SHADOW_SINNOH_DONE'),
            Finish('barry3', 'looker3', 'cynthia3', 'mars3', 'jupiter3')]),
    ]))
