"""The Shadow story's Unova chapter: Team Plasma with Shadow Pokémon, Professor Sada's machine, Kyuzeram at the Giant
Chasm (the Claude Doc "Shadow Pokémon Story — Unova Script"; its text is shadow_script/unova.py). See core.py for how a
mission is written. It plays in later Unova (Black 2's maps).

Simplified from the doc (each scene plays at one spot of its map):
  1. The grunts' boat is a fade.
  5. Later Unova's Driftveil has the PWT where the Cold Storage was: the relay is in the PWT's back corridor instead
     (the owner's choice, 2026-12-16).
  7. Hugh's battle with Grunt K is off screen.
  9. The others wait by the Pokémon Center; the wall scene plays by the east wall.
 10. The vortex, Kyuzeram's arrival, the ice ring and Emma against Ghetsis are cutscenes (flashes, cries and the
     text); the three Triad battles are doubles with a partner, Ghetsis's and Giovanni's multi battles with N.
Partners send out three: the doc's last three of each team (their aces).
"""
from .core import (Mission, Person as P, Step, Msg, Close, Emote, Face, Add, Rm, Leave, Sound, Cry, Flash, Fade,
                   SetFlag, If, Battle, Multi, Finish, Warp)

R = 'Unova'
GM, GF = 'OBJ_EVENT_GFX_UNOVA2_OBJ293', 'OBJ_EVENT_GFX_UNOVA2_OBJ294'
SCI = 'OBJ_EVENT_GFX_UNOVA2_OBJ360'
CHEREN, BIANCA, HUGH = 'OBJ_EVENT_GFX_UNOVA2_OBJ223', 'OBJ_EVENT_GFX_UNOVA2_OBJ249', 'OBJ_EVENT_GFX_UNOVA2_OBJ291'
DRAYDEN, ZINZOLIN, TRIAD = 'OBJ_EVENT_GFX_UNOVA2_OBJ229', 'OBJ_EVENT_GFX_UNOVA2_OBJ302', 'OBJ_EVENT_GFX_UNOVA2_OBJ182'
GHETSIS, N_, COLRESS = 'OBJ_EVENT_GFX_UNOVA2_OBJ301', 'OBJ_EVENT_GFX_UNOVA2_OBJ103', 'OBJ_EVENT_GFX_UNOVA2_OBJ250'
LOOKER = 'OBJ_EVENT_GFX_UNOVA2_OBJ187'
NEMONA, PENNY, ARVEN = 'OBJ_EVENT_GFX_PW_PALDEA_NEMONA', 'OBJ_EVENT_GFX_PW_PALDEA_PENNY', 'OBJ_EVENT_GFX_PW_PALDEA_ARVEN'
SADA = 'OBJ_EVENT_GFX_PW_SIDE_SADA'
VESPER = 'OBJ_EVENT_GFX_PW_SHADOW_VESPER'
KEPT = 'FLAG_PW_N_KEPT_DRAGON'
MET_GIO = 'PW_ShadowMetGiovanni'      # special: VAR_RESULT TRUE if the Johto or Sinnoh chapter is done


def U(n, k):
    return f'ShadowU{n}_{k:02d}'


def Lines(n, *ks):
    out = []
    for k in ks:
        out += [Msg(U(n, k)), Close()]
    return out


def Hero3(n, home, away, other):
    """Black's hero who started in Unova / Black's hero from elsewhere / not Black's hero"""
    return [If(('special', 'PW_ShadowUnovaHome'), [Msg(U(n, home))],
               [If(('flag', 'FLAG_PW_UNOVA_CLEAR'), [Msg(U(n, away))], [Msg(U(n, other))])]), Close()]


def Hero2(n, hero, other):
    return [If(('flag', 'FLAG_PW_UNOVA_CLEAR'), [Msg(U(n, hero))], [Msg(U(n, other))]), Close()]


MISSIONS = []

# ---------------------------------------------------------------- 1: Virbank Complex
VC, VC2 = 'Unova2_VirbankComplex', 'Unova2_VirbankComplex_Z457'
MISSIONS.append(Mission(
    R, 1, 'Virbank Complex', 'Shadow Pokémon\namong the crates on\nVirbank\'s docks.', 'Virbank Complex', 14,
    'DUSK_BALL', 5, 'TRUE', (VC, ('warp', 2)), U(1, 1),
    people=[
        P('cheren_meet', CHEREN, shown='meet', at='meet'),
        P('g1', GM, shown=('crates', 'after'), at='crates', slot=0),
        P('g2', GF, shown=('crates', 'after'), at='crates', slot=1),
        P('cheren', CHEREN, shown=('crates', 'end'), at='crates', slot='side'),
    ],
    meeting=Lines(1, 2) + Hero3(1, 3, 4, 5) + Lines(1, 6) + [Leave('cheren_meet')],
    steps=[
        Step('crates', VC2, anchor=('warp', 2), actions=Lines(1, 7) + [Emote('g1'), Emote('g2')] + Lines(1, 8) + [
            Multi('U1_GRUNT1', 'ShadowU1_Grunt1', 'U1_GRUNT2', 'ShadowU1_Grunt1', 'CHEREN')]),
        Step('after', VC2, chain=True, actions=[Leave('g1', 'g2')] + Lines(1, 9) + [Finish('cheren')]),
    ]))

# ---------------------------------------------------------------- 2: Castelia Sewers
CS = 'Unova2_CasteliaSewers_Z496'
MISSIONS.append(Mission(
    R, 2, 'Castelia City', 'A machine hums in\nthe sewers. A Shadow\nPokémon by the drains.', 'Castelia City', 16,
    'ROCKY_HELMET', 1, 'IsClosed(SHADOW_U1)', ('Unova2_CasteliaCity_Z40', ('warp', 0)), U(2, 1),
    people=[
        P('bianca_meet', BIANCA, shown='meet', at='meet'),
        P('g3', GM, shown=('sewer', 'after'), at='sewer', slot=0),
        P('g4', GF, shown=('sewer', 'after'), at='sewer', slot=1),
        P('bianca', BIANCA, shown=('sewer', 'end'), at='sewer', slot='side'),
    ],
    meeting=Hero3(2, 2, 3, 4) + Lines(2, 5) + [Leave('bianca_meet')],
    steps=[
        Step('sewer', CS, anchor=('warp', 1), actions=Lines(2, 6) + [Emote('g3'), Emote('g4'),
            Multi('U2_GRUNT3', 'ShadowU2_Grunt3', 'U2_GRUNT4', 'ShadowU2_Grunt3', 'BIANCA')]),
        Step('after', CS, chain=True, actions=[Leave('g3', 'g4')] + Lines(2, 7) + [Finish('bianca')]),
    ]))

# ---------------------------------------------------------------- 3: Relic Castle
RC = 'Unova2_RelicCastle_Z182'
MISSIONS.append(Mission(
    R, 3, 'Desert Resort', 'Hooded figures with\nShadow Pokémon in\nthe Desert Resort.', 'Desert Resort', 18,
    'SUN_STONE', 1, 'IsClosed(SHADOW_U1)', ('Unova2_DesertResort_Z158', ('warp', 3)), U(3, 1),
    people=[
        P('hugh_meet', HUGH, shown='meet', at='meet'),
        P('g5', GM, shown=('castle', 'after'), at='castle', slot=0),
        P('g6', GF, shown=('castle', 'after'), at='castle', slot=1),
        P('hugh', HUGH, shown=('castle', 'end'), at='castle', slot='side'),
    ],
    meeting=Lines(3, 2) + [Leave('hugh_meet')],
    steps=[
        Step('castle', RC, anchor=('warp', 0), actions=[Cry('SIGILYPH')] + Lines(3, 3) + [Emote('g5'), Emote('g6'),
            Multi('U3_GRUNT5', 'ShadowU3_Grunt5', 'U3_GRUNT6', 'ShadowU3_Grunt5', 'HUGH')]),
        Step('after', RC, chain=True, actions=[Leave('g5', 'g6')] + Lines(3, 4) + [Finish('hugh')]),
    ]))

# ---------------------------------------------------------------- 4: Chargestone Cave
CC = 'Unova2_ChargestoneCave_Z197'
MISSIONS.append(Mission(
    R, 4, 'Chargestone Cave', 'The floating stones\nin one chamber have\nstopped glowing.', 'Chargestone Cave', 20,
    'PP_UP', 3, 'IsClosed(SHADOW_U2) && IsClosed(SHADOW_U3)', ('Unova2_ChargestoneCave', ('warp', 0)), U(4, 1),
    people=[
        P('nemona_meet', NEMONA, shown='meet', at='meet'),
        P('g7', GF, shown=('chamber', 'after'), at='chamber', slot=0),
        P('nemona', NEMONA, shown=('chamber', 'end'), at='chamber', slot='side'),
    ],
    meeting=Lines(4, 2) + [Leave('nemona_meet')],
    steps=[
        Step('chamber', CC, anchor=('warp', 0), actions=Lines(4, 3) + [Emote('g7'),
            Battle('U4_GRUNT7', 'ShadowU4_Grunt7')]),
        Step('after', CC, chain=True, actions=[Leave('g7'), Flash()] + [
            If(('special', 'PW_ShadowNoFaint'), [Msg(U(4, 4)), Close()])] + Lines(4, 5) + [Finish('nemona')]),
    ]))

# ---------------------------------------------------------------- 5: the PWT's back corridor (Driftveil)
# Later Unova has the PWT where the Cold Storage stood: the relay is in the staff corridor behind the PWT's lobby
# (Z193, empty outside tournaments). Emma and Penny wait at the PWT's door; the team walks in through the lobby.
PWT, PWT_BACK = 'Unova2_PWT', 'Unova2_PWT_Z193'
MISSIONS.append(Mission(
    R, 5, 'Driftveil City', 'A Plasma relay\nbehind the PWT.\nPenny found it.', 'Driftveil City', 22,
    'EXPERT_BELT', 1, 'IsClosed(SHADOW_U4)', (PWT, ('warp', 0)), U(5, 1),
    people=[
        P('penny_meet', PENNY, shown='meet', at='meet'),
        P('zinzolin', ZINZOLIN, PWT_BACK, 12, 15, 'right', shown=('back', 'after')),
        P('g8a', GM, PWT_BACK, 12, 14, 'right', shown=('back', 'after')),
        P('g8b', GF, PWT_BACK, 12, 16, 'right', shown=('back', 'after')),
        P('penny', PENNY, PWT_BACK, 18, 17, 'left', shown=('back', 'end')),
    ],
    meeting=Lines(5, 2) + [Leave('penny_meet')],
    steps=[
        # the lobby's staff door is behind the front desk (Black 2's two receptionists stand in it): Emma's badge
        Step('lobby', 'Unova2_PWT_Z192', on='enter', anchor=('warp', 0), actions=Lines(5, 6) + [
            Warp(PWT_BACK, 41, 15)]),
        Step('back', PWT_BACK, on=('tiles', [(17, 14), (17, 15), (17, 16)]), anchor=(17, 15),
             actions=Lines(5, 3) + [Battle('U5_ZINZOLIN', 'ShadowU5_Zinzolin')]),
        Step('after', PWT_BACK, chain=True, actions=[Leave('zinzolin', 'g8a', 'g8b')] + Lines(5, 4, 5) + [
            Finish('penny')]),
    ]))

# ---------------------------------------------------------------- 6: Opelucid City
OP = 'Unova2_OpelucidCity'
MISSIONS.append(Mission(
    R, 6, 'Opelucid City', 'Hooded people take\nreadings where the\nice was thickest.', 'Opelucid City', 24,
    'DRAGON_FANG', 1, 'IsClosed(SHADOW_U4)', (OP, ('warp', 0)), U(6, 1),
    people=[
        P('cheren_meet', CHEREN, shown='meet', at='meet'),
        P('sci', SCI, shown=('square', 'after'), at='square', slot=0),
        P('g9a', GM, shown=('square', 'after'), at='square', slot=1),
        P('g9b', GF, shown=('square', 'after'), at='square', slot=2),
        P('drayden', DRAYDEN, shown=('square', 'end'), at='square', slot='side'),
        P('cheren', CHEREN, shown=('square', 'end'), at='square', slot='side'),
    ],
    meeting=Lines(6, 2) + [Leave('cheren_meet')],
    steps=[
        Step('square', OP, anchor=('warp', 0), on=('talk', 'sci'), actions=Lines(6, 3) + [
            Multi('U6_GRUNT8', 'ShadowU6_Grunt8', 'U6_GRUNT9', 'ShadowU6_Grunt8', 'CHEREN6')]),
        Step('scientist', OP, chain=True, actions=[Leave('g9a', 'g9b'), Face('sci', 'player'),
                                                  Battle('U6_SCIENTIST', 'ShadowU6_Scientist')]),
        Step('after', OP, chain=True, actions=[Leave('sci')] + Lines(6, 4) + [Finish('drayden', 'cheren')]),
    ]))

# ---------------------------------------------------------------- 7: Dragonspiral Tower
DT, DT3, TOP = 'Unova2_DragonspiralTower', 'Unova2_DragonspiralTower_Z209', 'Unova2_DragonspiralTower_Z213'
MISSIONS.append(Mission(
    R, 7, 'Dragonspiral Tower', 'Lights at the top\nof Dragonspiral\nTower every night.', 'Dragonspiral Tower', 28,
    'PRISM_SCALE', 1, 'IsClosed(SHADOW_U5) && IsClosed(SHADOW_U6)', (DT, ('warp', 0)), U(7, 1),
    people=[
        P('hugh_meet', HUGH, shown='meet', at='meet'),
        P('bianca_meet', BIANCA, shown='meet', at='meet', slot=1),
        P('g10', GM, shown=('climb', 'top'), at='climb', slot=0),
        P('g11', GF, shown=('climb', 'top'), at='climb', slot=1),
        P('bianca', BIANCA, shown=('climb', 'top'), at='climb', slot='side'),
        P('scia', SCI, shown=('top', 'after'), at='top', slot=0),
        P('scib', SCI, shown=('top', 'after'), at='top', slot=1),
        P('hugh', HUGH, shown=('top', 'end'), at='top', slot='side'),
        P('bianca2', BIANCA, shown=('after', 'end'), at='top', slot='side'),
    ],
    meeting=Lines(7, 2) + [If(('flag', 'FLAG_PW_UNOVA_CLEAR'), [Msg(U(7, 3)), Close()]),
                           Leave('hugh_meet', 'bianca_meet')],
    steps=[
        Step('climb', DT3, anchor=('warp', 0), actions=Lines(7, 4) + [Emote('g10'),
            Multi('U7_GRUNT10', 'ShadowU7_Grunt10', None, None, 'BIANCA7')]),
        Step('cleared', DT3, chain=True, actions=[Leave('g10', 'g11')]),
        Step('top', TOP, anchor=('warp', 0), actions=[
            If(('flag', KEPT), [Msg(U(7, 5))], [Msg(U(7, 6))]), Close()] + Lines(7, 7) + [
            Multi('U7_SCIENTIST_A', 'ShadowU7_ScientistA', 'U7_SCIENTIST_B', 'ShadowU7_ScientistA', 'HUGH7')]),
        Step('after', TOP, chain=True, actions=[Leave('scia', 'scib')] + Lines(7, 8) + [Finish('hugh', 'bianca2')]),
    ]))

# ---------------------------------------------------------------- 8: the P2 Laboratory
P2, LAB = 'Unova2_P2Laboratory', 'Unova2_P2Laboratory_Z239'
MISSIONS.append(Mission(
    R, 8, 'P2 Laboratory', 'A Rocket signal from\nthe old P2 Laboratory\non Route 17.', 'P2 Laboratory', 32,
    'DOUSE_DRIVE', 1, 'IsClosed(SHADOW_U7)', (P2, ('warp', 0)), U(8, 1),
    people=[
        P('nemona_meet', NEMONA, shown='meet', at='meet'),
        P('penny_meet', PENNY, shown='meet', at='meet', slot=1),
        P('genesect', 'OBJ_EVENT_GFX_SPECIES(GENESECT)', shown=('lab', 'after'), at='lab', slot=0),
        P('sci', SCI, shown=('lab', 'after'), at='lab', slot=1),
        P('g12', GM, shown=('lab', 'after'), at='lab', slot=2),
        P('nemona', NEMONA, shown=('lab', 'end'), at='lab', slot='side'),
        P('penny', PENNY, shown=('lab', 'end'), at='lab', slot='side'),
    ],
    meeting=Lines(8, 2) + [Leave('nemona_meet', 'penny_meet')],
    steps=[
        Step('lab', LAB, anchor=('warp', 1), actions=[Cry('GENESECT')] + Lines(8, 3) + [
            Multi('U8_SCIENTIST_C', 'ShadowU8_ScientistC', 'U8_GRUNT_L', 'ShadowU8_ScientistC', 'NEMONA8')]),
        Step('after', LAB, chain=True, actions=[Cry('GENESECT'), Flash(), Rm('genesect'), Leave('sci', 'g12')]
             + Lines(8, 4, 5) + [Finish('nemona', 'penny')]),
    ]))

# ---------------------------------------------------------------- 9: Lacunosa Town
LT = 'Unova2_LacunosaTown'
MISSIONS.append(Mission(
    R, 9, 'Lacunosa Town', 'Plasma grunts gather\nin Lacunosa after\ndark.', 'Lacunosa Town', 36,
    'ABILITY_PATCH', 1, 'IsClosed(SHADOW_U8)', (LT, 14, 12, 'down'), U(9, 1),
    people=[
        P('arven_meet', ARVEN, shown='meet', at='meet'),
        P('cheren_meet', CHEREN, shown='meet', at='meet', slot=1),
        P('bianca_meet', BIANCA, shown='meet', at='meet', slot=2),
        P('hugh_meet', HUGH, shown='meet', at='meet', slot=3),
        P('nemona_meet', NEMONA, shown='meet', at='meet', slot=4),
        P('penny_meet', PENNY, shown='meet', at='meet', slot=5),
        P('g13', GM, LT, 29, 16, 'up', shown=('wall', 'after')),
        P('g14', GF, LT, 30, 16, 'up', shown=('wall', 'after')),
        P('arven', ARVEN, LT, 28, 13, 'down', shown=('wall', 'end')),
        P('triad1', TRIAD, LT, 28, 18, 'up'),
        P('triad2', TRIAD, LT, 29, 18, 'up'),
        P('triad3', TRIAD, LT, 30, 18, 'up'),
    ],
    meeting=Lines(9, 2) + [Leave('arven_meet', 'cheren_meet', 'bianca_meet', 'hugh_meet', 'nemona_meet', 'penny_meet')],
    steps=[
        Step('wall', LT, anchor=(29, 14), on=('tiles', [(x, 14) for x in range(28, 32)]), actions=Lines(9, 3) + [
            Emote('g13'), Emote('g14'), Multi('U9_GRUNT12', 'ShadowU9_Grunt12', 'U9_GRUNT13', 'ShadowU9_Grunt12', 'ARVEN9')]),
        Step('after', LT, chain=True, actions=[Leave('g13', 'g14'), Add('triad1', 'triad2', 'triad3')] + Lines(9, 4)
             + [Flash(), Rm('triad1', 'triad2', 'triad3')] + Lines(9, 5) + [Finish('arven')]),
    ]))

# ---------------------------------------------------------------- 10: the Giant Chasm
GC, CAVE, FOREST = 'Unova2_GiantChasm', 'Unova2_GiantChasm_Z231', 'Unova2_GiantChasm_Z232'
MISSIONS.append(Mission(
    R, 10, 'Giant Chasm', 'Ghetsis waits at the\nbottom of the Chasm\nwith Sada\'s machine.', 'Giant Chasm', 80,
    'MASTER_BALL', 1, 'TRUE', (GC, ('warp', 0)), U(10, 1),
    people=[
        P('cheren_meet', CHEREN, shown='meet', at='meet'),
        P('hugh_meet', HUGH, shown='meet', at='meet', slot=1),
        P('nemona_meet', NEMONA, shown='meet', at='meet', slot=2),
        P('arven_meet', ARVEN, shown='meet', at='meet', slot=3),
        P('penny_meet', PENNY, shown='meet', at='meet', slot=4),
        P('g15', GM, shown=('cave', 'cleared'), at='cave', slot=0),
        P('g16', GF, shown=('cave', 'cleared'), at='cave', slot=1),
        P('nemona1', NEMONA, shown=('cave', 'cleared'), at='cave', slot='side'),
        # the crater forest, by the vortex (where the Paldea story's camp was)
        P('sada', SADA, FOREST, 51, 44, 'down', shown=('forest', 'after')),
        P('t1', TRIAD, FOREST, 50, 45, 'down', shown=('forest', 'battles')),
        P('t2', TRIAD, FOREST, 52, 45, 'down', shown=('forest', 'battles')),
        P('t3', TRIAD, FOREST, 51, 46, 'up', shown=('forest', 'battles')),
        P('ghetsis', GHETSIS, FOREST, 55, 46, 'left', shown=('forest', 'after')),
        P('kyuzeram', 'OBJ_EVENT_GFX_SPECIES(KYUZERAM)', FOREST, 53, 44, 'down'),
        P('n', N_, FOREST, 49, 49, 'right'),
        P('zekrom', 'OBJ_EVENT_GFX_SPECIES(ZEKROM)', FOREST, 48, 49, 'right'),
        P('zoroark', 'OBJ_EVENT_GFX_SPECIES(ZOROARK)', FOREST, 48, 49, 'right'),
        P('giovanni', 'OBJ_EVENT_GFX_GIOVANNI', FOREST, 56, 45, 'left'),
        P('vesper', VESPER, FOREST, 57, 46, 'left'),
        P('mewtwo', 'OBJ_EVENT_GFX_SPECIES(MEWTWO_SHADOW)', FOREST, 56, 44, 'left'),
        P('looker', LOOKER, FOREST, 49, 51, 'up'),
        P('colress', COLRESS, FOREST, 50, 51, 'up'),
        P('cheren', CHEREN, FOREST, 47, 47, 'right', shown=('forest', 'end')),
        P('hugh', HUGH, FOREST, 47, 48, 'right', shown=('forest', 'end')),
        P('nemona', NEMONA, FOREST, 48, 47, 'right', shown=('forest', 'end')),
        P('penny', PENNY, FOREST, 48, 48, 'right', shown=('forest', 'end')),
        P('arven', ARVEN, FOREST, 49, 47, 'right', shown=('forest', 'after')),
    ],
    meeting=Lines(10, 2) + [Leave('cheren_meet', 'hugh_meet', 'nemona_meet', 'arven_meet', 'penny_meet')],
    steps=[
        Step('cave', CAVE, anchor=('warp', 0), actions=Lines(10, 3) + [Emote('g15'), Emote('g16'),
            Multi('U10_GRUNT_O', 'ShadowU10_GruntO', 'U10_GRUNT_P', 'ShadowU10_GruntO', 'NEMONA10')]),
        Step('cleared', CAVE, chain=True, actions=[Leave('g15', 'g16')]),
        Step('forest', FOREST, anchor=(50, 48), on=('tiles', [(x, 48) for x in range(46, 54)]), actions=
             Lines(10, 4, 5) + [Sound('SE_M_ENCORE2', wait=False)] + Hero2(10, 6, 7) + Lines(10, 8, 9, 10) + [
                 Flash(), Sound('SE_THUNDER'), Flash(), Add('kyuzeram'), Cry('KYUZERAM')] + Lines(10, 11, 12) + [
                 Sound('SE_M_ICY_WIND'), Flash(),
                 If(('flag', KEPT), [Cry('ZEKROM'), Flash(), Add('zekrom', 'n'), Msg(U(10, 13)), Close()],
                    [Cry('ZOROARK'), Flash(), Add('zoroark', 'n'), Msg(U(10, 14)), Close()])]
             + Hero2(10, 15, 16) + Lines(10, 17, 18) + [
                 Multi('U10_TRIAD1', 'ShadowU10_Triad1', None, None, 'HUGH10')]),
        Step('triad2', FOREST, chain=True, actions=[Leave('t1'), Multi('U10_TRIAD2', 'ShadowU10_Triad2', None, None,
                                                                         'NEMONA10')]),
        Step('triad3', FOREST, chain=True, actions=[Leave('t2'), Multi('U10_TRIAD3', 'ShadowU10_Triad3', None, None,
                                                                         'CHEREN10')]),
        Step('battles', FOREST, chain=True, actions=[Leave('t3'), Flash()] + Lines(10, 19) + Hero2(10, 20, 21)
             + Lines(10, 22, 23) + [
                 If(('flag', KEPT), [Multi('U10_GHETSIS', 'ShadowU10_BattleGhetsis', None, None, 'N_ZEKROM')],
                    [Multi('U10_GHETSIS', 'ShadowU10_BattleGhetsis', None, None, 'N')])]),
        Step('giovanni', FOREST, chain=True, actions=[Rm('kyuzeram'), Flash()] + Lines(10, 25) + [
            Sound('SE_M_TELEPORT'), Flash(), Add('giovanni')] + Lines(10, 26) + [
            If(('special', MET_GIO), [Msg(U(10, 30))], [
                If(('flag', 'FLAG_KT_SYS_GAME_CLEAR'), [Msg(U(10, 27))], [
                    If(('var', 'VAR_TOHJO_FALLS_GIOVANNI_STATE', '==', 2), [Msg(U(10, 28))], [Msg(U(10, 29))])])]),
            Close(), Add('vesper'), Cry('NAGANADEL'),
            If(('special', 'PW_ShadowMetVesper'), [], [Msg(U(10, 31)), Close()])] + Lines(10, 32) + [
            Cry('MEWTWO'), Add('mewtwo')] + Lines(10, 33) + [
            If(('flag', KEPT), [Multi('U10_GIOVANNI', 'ShadowU10_BattleGiovanni', None, None, 'N_ZEKROM')],
               [Multi('U10_GIOVANNI', 'ShadowU10_BattleGiovanni', None, None, 'N')])]),
        Step('after', FOREST, chain=True, actions=Lines(10, 36) + [Cry('NAGANADEL'), Flash(), Rm('vesper', 'sada')]
             + Lines(10, 37) + [Rm('arven')] + Lines(10, 38, 39, 40) + [
             Sound('SE_M_TELEPORT'), Flash(), Rm('giovanni', 'mewtwo'), Add('looker', 'colress')] + Lines(10, 41) + [
             Rm('ghetsis')] + Lines(10, 42, 43, 44) + [
             SetFlag('FLAG_PW_SHADOW_UNOVA_DONE'),
             Finish('cheren', 'hugh', 'nemona', 'penny', 'n', 'zekrom', 'zoroark', 'looker', 'colress')]),
    ]))
