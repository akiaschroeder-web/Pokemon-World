"""The Shadow story's Galar chapter: Cipher Rocket presses hundreds of Wishing Stars into one stone that Dynamaxes a
Pokémon anywhere (the Claude Doc "Shadow Pokémon story: Galar", approved 2026-12-18; its text is
shadow_script/galar.py). See core.py for how a mission is written. It plays after Galar's League, the Isle of Armor and
the Crown Tundra.

The hack has some towns twice (a copy to walk into, a copy to Fly to). Stow-on-Side's ruins, the Hammerlocke vault's hall
and the stadium's lobby are shared by both, so those meetings are there; Spikemuth's is in the copy Route 9 leads to, and
PW_ShadowSpikemuthWarp (src/pw_shadow.c) takes a Fly there too while Mission 3 is open.
Partners send out three: their aces.
"""
from .core import (Mission, Person as P, Step, Msg, Close, Emote, Move, Face, Add, Rm, Leave, Sound, Cry, Flash, Raw,
                   Delay, SetFlag, Item, If, Battle, Multi, Finish, Warp)

R = 'Galar'
GM, GF = 'OBJ_EVENT_GFX_PW_SHADOW_CIPHER_GRUNT_M', 'OBJ_EVENT_GFX_PW_SHADOW_CIPHER_GRUNT_F'
SCI, VESPER, EMMA = 'OBJ_EVENT_GFX_SCIENTIST', 'OBJ_EVENT_GFX_PW_SHADOW_VESPER', 'OBJ_EVENT_GFX_PW_SHADOW_EMMA'
S = 'OBJ_EVENT_GFX_SWSH_'
HOP, MARNIE, BEDE, LEON, SONIA = S + 'BLUE', S + 'RS_MAY', S + 'RS_BRENDAN', S + 'PROF_OAK', S + 'LORELEI'
KLARA, AVERY, MUSTARD = S + 'OLD_MAN_LYING_DOWN', S + 'OLD_MAN_2', S + 'MAN'
PEONY, PEONIA = S + 'BIKER', S + 'POKE_MANIAC'
STAR, DRUM, PRESS = 'OBJ_EVENT_GFX_PW_WISHING_STAR', 'OBJ_EVENT_GFX_PW_CIPHER_DRUM', 'OBJ_EVENT_GFX_PW_CIPHER_PRESS'
CRATE = 'OBJ_EVENT_GFX_MOVING_BOX'


def mon(species):
    return f'OBJ_EVENT_GFX_SPECIES({species})'


def G(n, k):
    return f'ShadowG{n}_{k:02d}'


def Lines(n, *ks):
    out = []
    for k in ks:
        out += [Msg(G(n, k)), Close()]
    return out


def At(map, x, y):
    """a scene reached another way (back through the door after a lost battle): onto its spot first"""
    return [Raw('getplayerxy VAR_0x8004, VAR_0x8005'), If(('var', 'VAR_0x8004', '!=', x), [Warp(map, x, y)], [
        If(('var', 'VAR_0x8005', '!=', y), [Warp(map, x, y)])])]


MISSIONS = []

# ---------------------------------------------------------------- 1: the Wild Area
WA = 'WildArea_10_Swsh'
MISSIONS.append(Mission(
    R, 1, 'Wild Area', 'Pokémon Dynamaxing\nin open grass, far\nfrom any den.', 'Wild Area Station', 14,
    'WISHING_PIECE', 3, 'TRUE', (WA, 14, 12, 'left'), G(1, 1),
    people=[
        P('hop_meet', HOP, WA, 22, 12, 'left'),
        P('g1', GM, WA, 23, 16, 'right', shown=('field', 'after')),
        P('g2', GF, WA, 25, 16, 'left', shown=('field', 'after')),
        P('star', STAR, WA, 24, 16, 'down', shown=('field', 'end')),
        P('hop', HOP, WA, 21, 15, 'right', shown=('field', 'end')),
    ],
    meeting=Lines(1, 2) + [Add('hop_meet'), Move('hop_meet', 'run_left6')] + Lines(1, 3) + [Leave('hop_meet')],
    steps=[
        Step('field', WA, on=('talk', ('g1', 'g2')), actions=Lines(1, 4) + [Emote('hop', '!')] + Lines(1, 5) + [
            Multi('G1_GRUNT_A', 'ShadowG1_GruntA', 'G1_GRUNT_B', 'ShadowG1_GruntA', 'HOP1')]),
        Step('after', WA, chain=True, actions=[Leave('g1', 'g2'), Rm('star')] + Lines(1, 6) + [Finish('hop')]),
    ]))

# ---------------------------------------------------------------- 2: Galar Mine
MI = 'GalarMine_2_Swsh'
MISSIONS.append(Mission(
    R, 2, 'Galar Mine', 'Men “from Macro\nCosmos” sent the\nminers home.', 'Galar Mine', 16,
    'HEAVY_DUTY_BOOTS', 1, 'IsClosed(SHADOW_G1)', (MI, 8, 61, 'down'), G(2, 1),
    people=[
        P('bede_meet', BEDE, MI, 6, 61, 'down', shown='meet'),
        P('g3', GM, MI, 21, 26, 'right', shown=('tunnel', 'after')),
        P('g4', GM, MI, 23, 26, 'left', shown=('tunnel', 'after')),
        P('crate', CRATE, MI, 22, 26, 'down', shown=('tunnel', 'end')),
        P('star', STAR, MI, 22, 25, 'down', shown=('tunnel', 'end')),
        P('bede', BEDE, MI, 20, 28, 'up', shown=('tunnel', 'end')),
    ],
    meeting=Lines(2, 2) + [Leave('bede_meet')],
    steps=[
        Step('tunnel', MI, on=('talk', ('g3', 'g4')), actions=Lines(2, 3) + [
            Multi('G2_GRUNT_C', 'ShadowG2_GruntC', 'G2_GRUNT_D', 'ShadowG2_GruntC', 'BEDE2')]),
        Step('after', MI, chain=True, actions=[Leave('g3', 'g4')] + Lines(2, 4, 5) + [Finish('bede', 'crate', 'star')]),
    ]))

# ---------------------------------------------------------------- 3: Spikemuth
SP = 'Spikemuth_13_Swsh'
MISSIONS.append(Mission(
    R, 3, 'Spikemuth', 'Crates of Wishing\nStars go to the town\nwith no Power Spot.', 'Spikemuth', 18,
    'THROAT_SPRAY', 1, 'IsClosed(SHADOW_G1)', (SP, 8, 21, 'down'), G(3, 1),
    people=[
        P('marnie_meet', MARNIE, SP, 9, 22, 'left', shown='meet'),
        P('obstagoon', mon('OBSTAGOON'), SP, 41, 18, 'down', shown=('lockup', 'after')),
        P('g5', GM, SP, 40, 18, 'right', shown=('lockup', 'after')),
        P('g6', GF, SP, 42, 18, 'left', shown=('lockup', 'after')),
        P('marnie', MARNIE, SP, 39, 21, 'up', shown=('lockup', 'end')),
    ],
    meeting=[If(('unset', 'FLAG_SHADOW_REWARD_START + SHADOW_G2'), Lines(3, 2)), Leave('marnie_meet')],
    steps=[
        Step('lockup', SP, on=('talk', ('g5', 'g6')), actions=[Cry('OBSTAGOON')] + Lines(3, 3) + [
            Multi('G3_GRUNT_E', 'ShadowG3_GruntE', 'G3_GRUNT_F', 'ShadowG3_GruntE', 'MARNIE3')]),
        Step('after', SP, chain=True, actions=[Leave('g5', 'g6', 'obstagoon')] + Lines(3, 4) + [Finish('marnie')]),
    ]))

# ---------------------------------------------------------------- 4: Stow-on-Side
RU = 'SixIsland_1_Swsh'
MISSIONS.append(Mission(
    R, 4, 'Stow-on-Side', 'Someone photographs\nthe old statues\nevery night.', 'Stow-on-Side ruins', 20,
    'PP_UP', 3, 'IsClosed(SHADOW_G2) && IsClosed(SHADOW_G3)', (RU, 14, 28, 'right'), G(4, 1),
    people=[
        P('sonia_meet', SONIA, RU, 18, 28, 'left', shown='meet'),
        P('sci', SCI, RU, 16, 18, 'up', shown=('statues', 'after')),
        P('drum', DRUM, RU, 18, 18, 'down', shown=('statues', 'end')),
        P('sonia', SONIA, RU, 14, 20, 'up', shown=('statues', 'end')),
    ],
    meeting=[Leave('sonia_meet')],
    steps=[
        Step('statues', RU, on=('talk', 'sci'), actions=Lines(4, 2) + [Battle('G4_SCIENTIST', 'ShadowG4_Scientist')]),
        Step('after', RU, chain=True, actions=[Leave('sci'), Move('sonia', 'down right4 up2')] + Lines(4, 3) + [
            Sound('SE_M_THUNDERBOLT', wait=False), Flash(), Emote('sonia', '!')] + Lines(4, 4) + [Finish('sonia', 'drum')]),
    ]))

# ---------------------------------------------------------------- 5: the Master Dojo
IA, DO = 'IsleOfArmor_13_Swsh', 'IsleOfArmor_1_Swsh'
MUST = '#3'      # Mustard himself, at the dojo's centre
MISSIONS.append(Mission(
    R, 5, 'Isle of Armor', 'Eleven new students,\nand Max Mushrooms\ngoing missing.', 'Master Dojo', 22,
    'MAX_MUSHROOMS', 5, 'IsClosed(SHADOW_G4)', (IA, 55, 53, 'right'), G(5, 1),
    people=[
        P('mustard_meet', MUSTARD, IA, 59, 53, 'left', shown='meet'),
        P('klara', KLARA, DO, 17, 12, 'right', shown=('dojo', 'end')),
        P('avery', AVERY, DO, 19, 12, 'left', shown=('dojo', 'end')),
        P('sci', SCI, DO, 18, 11, 'down', shown=('dojo', 'end')),
        P('g1', GM, DO, 15, 10, 'down', shown=('dojo', 'after')),
        P('g2', GF, DO, 16, 10, 'down', shown=('dojo', 'after')),
        P('g3', GM, DO, 20, 10, 'down', shown=('dojo', 'after')),
        P('g4', GF, DO, 21, 10, 'down', shown=('dojo', 'after')),
    ],
    meeting=[Leave('mustard_meet')],
    steps=[
        Step('dojo', DO, actions=[Msg(G(5, 2)), Close(), Emote('klara', '!!'), Face('klara', 'up', 'avery', 'up')]
             + Lines(5, 3) + [Battle('G5_SCIENTIST', 'ShadowG5_Scientist')]),
        Step('after', DO, chain=True, actions=[
             Leave('g1', 'g2', 'g3', 'g4'), Face('klara', 'right', 'avery', 'left'),
             Face(MUST, 'down'), Move('sci', 'up')] + Lines(5, 4) + [
             Raw('fadescreen FADE_TO_BLACK'), Sound('SE_M_MEGA_KICK'), Delay(40), Raw('fadescreen FADE_FROM_BLACK'),
             Face('sci', 'down')] + Lines(5, 5) + [Delay(30), Face('sci', 'up'), Delay(20)] + Lines(5, 6) + [
             Finish('klara', 'avery', 'sci')]),
    ]))

# ---------------------------------------------------------------- 6: the Max Lair
CT, LA = 'CrownTundra_8_Swsh', 'DynamaxAdventure_9_Swsh'
MISSIONS.append(Mission(
    R, 6, 'Crown Tundra', 'The Max Lair\'s dens\nhave gone dark one\nby one.', 'Max Lair', 24,
    'DYNITE_ORE', 5, 'IsClosed(SHADOW_G4)', (CT, 39, 18, 'right'), G(6, 1),
    people=[
        P('peony_meet', PEONY, CT, 43, 18, 'left', shown='meet'),
        P('sci', SCI, LA, 12, 43, 'down', shown=('lair', 'after')),
        P('g7', GF, LA, 11, 42, 'down', shown=('lair', 'after')),
        P('g8', GM, LA, 14, 42, 'down', shown=('lair', 'after')),
        P('drum', DRUM, LA, 15, 43, 'down', shown=('lair', 'end')),
        P('peony', PEONY, LA, 13, 46, 'up', shown=('lair', 'end')),
        P('peonia', PEONIA, LA, 16, 42, 'down'),
    ],
    meeting=[Leave('peony_meet')],
    steps=[
        Step('lair', LA, anchor=('warp', 5), actions=[Msg(G(6, 2)), Close(), Move('g7', 'down', 'g8', 'down')]
             + Lines(6, 3) + [Multi('G6_GRUNT_G', 'ShadowG6_GruntG', 'G6_GRUNT_H', 'ShadowG6_GruntG', 'EMMA_G6')]),
        Step('after', LA, chain=True, actions=[
             Leave('g8'), Move('peony', 'run_up2 run_right run_up face_right'),
             Sound('SE_M_THUNDERBOLT', wait=False), Flash(), Emote('peony', '!!')] + Lines(6, 4) + [
             Flash(), Leave('sci', 'g7'), Add('peonia'), Move('peonia', 'down2 face_left')] + Lines(6, 5) + [
             Leave('peonia'), Face('peony', 'player')] + Lines(6, 6) + [Finish('peony', 'drum')]),
    ]))

# ---------------------------------------------------------------- 7: Rose Tower
WY, LO, OF = 'Wyndon_Swsh', 'TrainerTower_10_Swsh', 'Postwick_9_Swsh'
MISSIONS.append(Mission(
    R, 7, 'Rose Tower', 'Lights are on in\nRose\'s old office.', 'Wyndon', 28,
    'DYNAMAX_CANDY', 3, 'IsClosed(SHADOW_G5) && IsClosed(SHADOW_G6)', (WY, 48, 20, 'right'), G(7, 1),
    people=[
        P('marnie_meet', MARNIE, WY, 51, 20, 'left', shown='meet'),
        P('leon_meet', LEON, WY, 55, 21, 'left'),
        P('g9', GM, OF, 11, 4, 'up', shown=('office', 'after')),
        P('g10', GF, OF, 12, 4, 'up', shown=('office', 'after')),
        P('marnie', MARNIE, OF, 12, 8, 'up', shown=('office', 'end')),
        P('leon', LEON, OF, 10, 9, 'up', shown=('office', 'end')),
        P('g3', GM, OF, 10, 14, 'up'),
        P('g4', GF, OF, 11, 14, 'up'),
        P('charizard', mon('CHARIZARD'), OF, 10, 11, 'down'),
    ],
    meeting=[Add('leon_meet'), Move('leon_meet', 'left2 up')] + Lines(7, 2) + [Leave('marnie_meet', 'leon_meet')],
    steps=[
        # up in the lift; back in the lobby after a lost battle, it takes them up again
        Step('lobby', LO, redo=True, actions=[Sound('SE_ELEVATOR'), Warp(OF, 11, 8)]),
        Step('office', OF, actions=At(OF, 11, 8) + Lines(7, 3) + [
             Face('g9', 'down', 'g10', 'down'), Add('g3', 'g4'),
             Move('g3', 'up', 'g4', 'up'), Emote('leon'), Face('leon', 'down'), Add('charizard'), Cry('CHARIZARD')]
             + Lines(7, 4) + [Multi('G7_GRUNT_I', 'ShadowG7_GruntI', 'G7_GRUNT_J', 'ShadowG7_GruntI', 'MARNIE7')]),
        Step('after', OF, chain=True, actions=[Leave('g9', 'g10', 'g3', 'g4', 'charizard'), Face('leon', 'player')]
             + Lines(7, 5) + [Delay(40)] + Lines(7, 6) + [Finish('marnie', 'leon')]),
    ]))

# ---------------------------------------------------------------- 8: the Slumbering Weald
WE, AL = 'Postwick_30_Swsh', 'Postwick_31_Swsh'
MISSIONS.append(Mission(
    R, 8, 'Slumbering Weald', 'Dynamax energy by\nthe heroes\' altar.', 'Slumbering Weald', 32,
    'WEAKNESS_POLICY', 1, 'IsClosed(SHADOW_G7)', (WE, 56, 17, 'right'), G(8, 1),
    people=[
        P('hop_meet', HOP, WE, 55, 16, 'right', shown='meet'),
        P('sonia_meet', SONIA, WE, 54, 18, 'right', shown='meet'),
        P('sonia_gate', SONIA, WE, 54, 18, 'right', shown=('altar', 'after')),
        P('corviknight', mon('CORVIKNIGHT'), AL, 16, 10, 'down', shown=('altar', 'after')),
        P('g11', GM, AL, 15, 12, 'up', shown=('altar', 'after')),
        P('g12', GF, AL, 17, 12, 'up', shown=('altar', 'after')),
        P('hop', HOP, AL, 18, 14, 'left', shown=('altar', 'end')),
        P('sonia', SONIA, AL, 16, 20, 'up'),
    ],
    meeting=Lines(8, 2) + [Leave('hop_meet', 'sonia_meet')],
    steps=[
        Step('altar', AL, on=('tiles', [(x, 15) for x in range(14, 19)]), anchor=(16, 15), actions=[
             Cry('CORVIKNIGHT'), Msg(G(8, 3)), Close(), Face('g11', 'down', 'g12', 'down'), Emote('hop', '!'),
             Delay(30)] + Lines(8, 4) + [
             Multi('G8_GRUNT_K', 'ShadowG8_GruntK', 'G8_GRUNT_L', 'ShadowG8_GruntK', 'HOP8')]),
        Step('after', AL, chain=True, actions=[
             Leave('g11', 'g12', 'corviknight'), Add('sonia'), Move('sonia', 'run_up2')]
             + Lines(8, 5) + [Finish('hop', 'sonia')]),
    ]))

# ---------------------------------------------------------------- 9: the Hammerlocke Vault
HA, VA = 'Hammerlocke_11_Swsh', 'Hammerlocke_12_Swsh'
MISSIONS.append(Mission(
    R, 9, 'Hammerlocke Vault', 'The last Wishing\nStars are moving\nthrough the vault.', 'Hammerlocke Vault', 36,
    'ABILITY_PATCH', 1, 'IsClosed(SHADOW_G8)', (HA, 7, 6, 'left'), G(9, 1),
    people=[
        P('bede_meet', BEDE, HA, 5, 5, 'down', shown='meet'),
        P('sci1', SCI, VA, 12, 14, 'right', shown=('vault', 'after')),
        P('sci2', SCI, VA, 14, 14, 'left', shown=('vault', 'after')),
        P('crate1', CRATE, VA, 10, 12, 'down', shown=('vault', 'end')),
        P('crate2', CRATE, VA, 12, 12, 'down', shown=('vault', 'end')),
        P('crate3', CRATE, VA, 14, 12, 'down', shown=('vault', 'end')),
        P('crate4', CRATE, VA, 16, 12, 'down', shown=('vault', 'end')),
        P('star', STAR, VA, 13, 12, 'down', shown=('vault', 'end')),
        P('bede', BEDE, VA, 12, 17, 'up', shown=('vault', 'end')),
    ],
    meeting=[Leave('bede_meet')],
    steps=[
        Step('vault', VA, anchor=('warp', 0), actions=[
             Msg(G(9, 2)), Close(), Emote('sci1'), Emote('sci2'), Face('sci1', 'down', 'sci2', 'down'),
             Multi('G9_SCIENTIST_D', 'ShadowG9_ScientistD', 'G9_SCIENTIST_E', 'ShadowG9_ScientistD', 'BEDE9')]),
        Step('after', VA, chain=True, actions=[Leave('sci1', 'sci2')] + Lines(9, 3) + [
             If(('special', 'PW_ShadowSeenArmor'), [Msg(G(9, 4))], [Msg(G(9, 5))]), Close(),
             Sound('SE_M_EARTHQUAKE', wait=False), Flash(), Flash()] + Lines(9, 6) + [
             Finish('bede', 'crate1', 'crate2', 'crate3', 'crate4', 'star')]),
    ]))

# ---------------------------------------------------------------- 10: the power plant
LB, PP = 'Hammerlocke_8_Swsh', 'Hammerlocke_13_Swsh'
MISSIONS.append(Mission(
    R, 10, 'Power Plant', 'Vesper restarted the\nplant under the\nstadium.', 'Hammerlocke Stadium', 80,
    'MASTER_BALL', 1, 'TRUE', (LB, 15, 13, 'down'), G(10, 1),
    people=[
        P('leon_meet', LEON, LB, 14, 12, 'down', shown='meet'),
        P('sonia_meet', SONIA, LB, 13, 12, 'down', shown='meet'),
        P('hop_meet', HOP, LB, 14, 13, 'down', shown='meet'),
        P('marnie_meet', MARNIE, LB, 13, 13, 'down', shown='meet'),
        P('bede_meet', BEDE, LB, 12, 13, 'down', shown='meet'),
        # the corridor: the player comes in at (30,36)
        P('g13', GM, PP, 26, 36, 'right', shown=('corridor', 'control')),
        P('g14', GF, PP, 26, 37, 'right', shown=('corridor', 'control')),
        P('marnie1', MARNIE, PP, 29, 37, 'left', shown=('corridor', 'control')),
        P('bede1', BEDE, PP, 29, 38, 'left', shown=('corridor', 'control')),
        P('hop1', HOP, PP, 28, 38, 'left', shown=('corridor', 'control')),
        P('leon1', LEON, PP, 30, 38, 'left', shown=('corridor', 'control')),
        P('sonia1', SONIA, PP, 30, 37, 'left', shown=('corridor', 'control')),
        # the control room: at (25,36)
        P('sci1', SCI, PP, 24, 33, 'up', shown=('control', 'core')),
        P('sci2', SCI, PP, 26, 33, 'up', shown=('control', 'core')),
        P('bede2', BEDE, PP, 24, 36, 'up', shown=('control', 'core')),
        P('hop2', HOP, PP, 26, 36, 'up', shown=('control', 'core')),
        P('leon2', LEON, PP, 24, 38, 'up', shown=('control', 'core')),
        P('sonia2', SONIA, PP, 26, 38, 'up', shown=('control', 'core')),
        P('marnie2', MARNIE, PP, 28, 37, 'right', shown=('control', 'core')),
        P('g3', GM, PP, 20, 37, 'right'),
        P('g4', GF, PP, 20, 38, 'right'),
        # the core chamber: at (25,31)
        P('press', PRESS, PP, 25, 26, 'down', shown=('core', 'end')),
        P('vesper', VESPER, PP, 25, 27, 'up', shown=('core', 'end')),
        P('zeraora', mon('ZERAORA'), PP, 27, 28, 'left', shown=('core', 'end')),
        P('drum1', DRUM, PP, 28, 28, 'down', shown=('core', 'end')),
        P('star', STAR, PP, 24, 28, 'down'),
        P('naganadel', mon('NAGANADEL'), PP, 22, 30, 'up'),
        P('hop', HOP, PP, 24, 31, 'up', shown=('core', 'end')),
        P('leon', LEON, PP, 26, 34, 'up'),
        P('emma2', EMMA, PP, 25, 34, 'up'),
        P('marnie', MARNIE, PP, 24, 35, 'up'),
        P('bede', BEDE, PP, 25, 35, 'up'),
        P('sonia', SONIA, PP, 26, 35, 'up'),
        P('star1', STAR, PP, 23, 27, 'down'),
        P('star2', STAR, PP, 24, 27, 'down'),
        P('star3', STAR, PP, 26, 27, 'down'),
        P('star4', STAR, PP, 27, 27, 'down'),
        P('star5', STAR, PP, 26, 28, 'down'),
    ],
    meeting=Lines(10, 2) + [Leave('leon_meet', 'sonia_meet', 'hop_meet', 'marnie_meet', 'bede_meet')],
    steps=[
        Step('lobby', LB, redo=True, actions=[Sound('SE_ELEVATOR'), Warp(PP, 30, 36)]),
        Step('corridor', PP, actions=Lines(10, 3) + [
             Multi('G10_GRUNT_M', 'ShadowG10_GruntM', 'G10_GRUNT_N', 'ShadowG10_GruntM', 'MARNIE10')]),
        Step('down', PP, chain=True, actions=[Leave('g13', 'g14'), Warp(PP, 25, 36)]),
        Step('control', PP, actions=At(PP, 25, 36) + [
             Msg(G(10, 4)), Close(), Face('sci1', 'down', 'sci2', 'down'),
             Multi('G10_SCIENTIST_F', 'ShadowG10_ScientistF', 'G10_SCIENTIST_G', 'ShadowG10_ScientistF', 'BEDE10')]),
        Step('door', PP, chain=True, actions=[
             Leave('sci1', 'sci2'), Delay(40), Sound('SE_DOOR'), Add('g3', 'g4'),
             Move('g3', 'run_right2', 'g4', 'run_right2'), Emote('leon2'),
             Face('leon2', 'left', 'bede2', 'left', 'sonia2', 'left'),
             Move('hop2', 'run_up2'), Warp(PP, 25, 31)]),
        Step('core', PP, actions=At(PP, 25, 31) + [
             Raw('hidefollowernpc'), Msg(G(10, 5)), Close(), Face('vesper', 'down'),
             If(('special', 'PW_ShadowMetVesperAny'), [Msg(G(10, 6))], [Msg(G(10, 7))]), Close()] + Lines(10, 8) + [
             Cry('ZERAORA'), Move('zeraora', 'slow_left slow_up face_down')] + Lines(10, 9) + [
             Move('hop', 'run_down3'), Sound('SE_M_STRENGTH'), Battle('G10_VESPER', 'ShadowG10_Vesper')]),
        Step('after', PP, chain=True, actions=[
             Raw('hidefollowernpc'),
             If(('special2', 'ZERAORA'), [Rm('zeraora'), SetFlag('FLAG_PW_SHADOW_GALAR_ZERAORA')]),
             Sound('SE_M_EXPLOSION', wait=False), Add('leon', 'emma2', 'marnie', 'bede', 'sonia'),
             Move('hop', 'run_up3', 'leon', 'run_up2', 'emma2', 'run_up2', 'marnie', 'run_up2', 'bede', 'run_up2',
                  'sonia', 'run_up2')]
             + Lines(10, 10) + [
             Add('star'), Move('star', 'slow_left'), Add('naganadel'), Cry('NAGANADEL'),
             Move('naganadel', 'run_up run_right'), Rm('star'), Move('naganadel', 'run_up run_right'),
             Face('naganadel', 'down'),
             If(('flag', 'FLAG_PW_SHADOW_GALAR_ZERAORA'), [Msg(G(10, 11)), Close()], [
                 Msg(G(10, 12)), Close(), Emote('zeraora'), Sound('SE_M_THUNDERBOLT', wait=False), Flash(),
                 Move('zeraora', 'run_down8'), Rm('zeraora')]),
             Sound('SE_M_TELEPORT'), Flash(), Emote('emma2', '!!')] + Lines(10, 13) + [
             Cry('NAGANADEL'), Sound('SE_M_TELEPORT', wait=False), Flash(), Rm('vesper', 'naganadel'), Delay(60),
             Move('hop', 'run_up2'), Sound('SE_M_MEGA_KICK'), Msg(G(10, 14)), Close(), Move('leon', 'up3 left')]
             + Lines(10, 15) + [
             Move('sonia', 'up5 left up'), Emote('sonia', '?'), Msg(G(10, 16)), Close(),
             Add('star1', 'star2', 'star3', 'star4', 'star5'), Face('sonia', 'down')] + Lines(10, 17) + [Delay(40)]
             + Lines(10, 18) + [
             Raw('fadescreen FADE_TO_BLACK'), Rm('star1', 'star2', 'star3', 'star4', 'star5'),
             Raw('fadescreen FADE_FROM_BLACK')] + Lines(10, 19) + [Item('WISHING_STAR'), Close()] + Lines(10, 20) + [
             Leave('leon', 'hop', 'marnie', 'bede', 'sonia')] + Lines(10, 21) + [
             SetFlag('FLAG_PW_SHADOW_GALAR_DONE'), SetFlag('FLAG_TEMP_1E'), Finish('emma2', 'press', 'drum1')]),
    ]))
