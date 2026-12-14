"""The Shadow story's Hoenn chapter: Cipher Magma and Cipher Aqua, forced Mega Evolution (the Claude Doc "Shadow
Pokémon Story — Hoenn Script"; its text is shadow_script/hoenn.py). See core.py for how a mission is written.

Simplified from the doc (each scene plays at one spot of its map):
  1. The Draconid elder and the grunts are both on Meteor Falls 1F (the doc has the grunts on B1F, behind Waterfall).
  2. The carvings are in Steven's room of Granite Cave (the doc: a B2F chamber past it).
  3. New Mauville's guards and the generator scene are by its door.
  5. Both rooftop guards are on the Department Store roof; the thief and the boat grunt by the old Aqua cave.
  6. The Cave of Origin's two guards stand at the entrance and on 1F; Wallace and Archie's lines about smashing the
     machines play as the deepest chamber's scene starts.
 10. The beach fight is the doc's cutscene; the path grunts stand by the cave on Southern Island, Vesper inside.
The Cipher Magma and Aqua grunts walk around as Cipher Rocket's grunts (their own overworlds aren't drawn yet); the real
admins are Emerald's Magma and Aqua members; the rival is OBJ_EVENT_GFX_VAR_E (src/pw_shadow.c sets it).
"""
from .core import (Mission, Person as P, Step, Msg, Close, Move, Emote, Face, Add, Rm, Leave, Raw, Sound, Cry, Delay,
                   Flash, Fade, Aura, Item, GiveShadow, SetFlag, If, Battle, Multi, Wild, Finish, Warp)

R = 'Hoenn'
GM = 'OBJ_EVENT_GFX_PW_SHADOW_CIPHER_GRUNT_M'
GF = 'OBJ_EVENT_GFX_PW_SHADOW_CIPHER_GRUNT_F'
RIVAL = 'OBJ_EVENT_GFX_VAR_E'
STEVEN, WALLACE = 'OBJ_EVENT_GFX_STEVEN', 'OBJ_EVENT_GFX_WALLACE'
MAXIE, ARCHIE = 'OBJ_EVENT_GFX_MAXIE', 'OBJ_EVENT_GFX_ARCHIE'
TABITHA, COURTNEY = 'OBJ_EVENT_GFX_MAGMA_MEMBER_M', 'OBJ_EVENT_GFX_MAGMA_MEMBER_F'
MATT, SHELLY = 'OBJ_EVENT_GFX_AQUA_MEMBER_M', 'OBJ_EVENT_GFX_AQUA_MEMBER_F'
ZINNIA = 'OBJ_EVENT_GFX_PW_ZINNIA'
VESPER = 'OBJ_EVENT_GFX_PW_SHADOW_VESPER'
SCI = 'OBJ_EVENT_GFX_SCIENTIST_1'


def Say(*labels):
    return [Msg(l) for l in labels]


def H(n, s):
    return f'ShadowH{n}_{s:02d}'


def Take(n, species, level):
    """the doc's choice: take the Shadow Pokémon along (else Emma or Zinnia takes it to Mable)"""
    return [Msg(f'ShadowH{n}_Take', yesno=True), If(('result', 1), [GiveShadow(species, level)])]


MISSIONS = []

# ---------------------------------------------------------------- 1: Meteor Falls
R114, MF = 'Route114', 'MeteorFalls_1F_1R'
MISSIONS.append(Mission(
    R, 1, 'Meteor Falls', "People in Magma red\nare cutting out the\nmeteorite.", 'Route 114', 12, 'SHADOW_BALL', 5,
    'TRUE', (R114, ('warp', 0)), H(1, 2),
    people=[
        P('tabitha_meet', TABITHA, shown='meet', at='meet'),
        P('courtney_meet', COURTNEY, shown='meet', at='meet'),
        P('rival_meet', RIVAL, shown='meet', at='meet'),
        P('elder', 'OBJ_EVENT_GFX_OLD_WOMAN', shown=('falls', 'end'), at='falls', slot=0),
        P('rival1', RIVAL, shown=('falls', 'outside'), at='falls', slot='side'),
        P('mg01', GM, shown=('falls', 'outside'), at='falls', slot=2),
        P('aq01', GF, shown=('falls', 'outside'), at='falls', slot=3),
        P('absol', 'OBJ_EVENT_GFX_SPECIES(ABSOL)', shown=('falls', 'outside'), at='falls', slot=4),
        P('tabitha', TABITHA, shown=('outside', 'end'), at='outside', slot=0),
        P('courtney', COURTNEY, shown=('outside', 'end'), at='outside', slot=1),
        P('rival2', RIVAL, shown=('outside', 'end'), at='outside', slot='side'),
        P('mg_tied', GM, shown=('outside', 'end'), at='outside', slot=2),
        P('aq_tied', GF, shown=('outside', 'end'), at='outside', slot=3),
    ],
    meeting=Say(H(1, 3)) + [Close(), Leave('tabitha_meet', 'courtney_meet', 'rival_meet')],
    steps=[
        Step('falls', MF, anchor=('warp', 0), actions=[
            Msg(H(1, 4)), Close(), Msg(H(1, 5)), Close(), Cry('ABSOL'), Aura('absol'), Msg(H(1, 6)), Close(),
            Emote('mg01'), Emote('aq01'), Msg(H(1, 7)), Close(),
            Multi('H1_MG01', 'ShadowH1_Mg01', 'H1_AQ01', 'ShadowH1_Aq01', 'RIVAL1')]),
        Step('fled', MF, chain=True, actions=[Leave('mg01', 'aq01', 'absol', 'rival1'), Warp(R114, 10, 64)]),
        Step('outside', R114, anchor=('warp', 0), actions=[
            Msg(H(1, 8)), Close(), Finish('tabitha', 'courtney', 'rival2', 'mg_tied', 'aq_tied')]),
    ]))

# ---------------------------------------------------------------- 2: Granite Cave
R106, SR = 'Route106', 'GraniteCave_StevensRoom'
MISSIONS.append(Mission(
    R, 2, 'Granite Cave', 'Cipher scientists\nare copying the\ncave carvings.', 'Granite Cave', 14, 'HARD_STONE', 1,
    'IsClosed(SHADOW_H1)', ('GraniteCave_1F', ('warp', 0)), H(2, 2),
    people=[
        P('steven_meet', STEVEN, shown='meet', at='meet'),
        P('steven', STEVEN, shown=('carvings', 'end'), at='carvings', slot='side'),
        P('sci1', SCI, shown=('carvings', 'after'), at='carvings', slot=0),
        P('sci2', SCI, shown=('carvings', 'after'), at='carvings', slot=1),
        P('aq02', GM, shown=('carvings', 'after'), at='carvings', slot=2),
    ],
    meeting=Say(H(2, 3)) + [Close(), Leave('steven_meet')],
    steps=[
        Step('carvings', SR, anchor=('warp', 0), actions=[
            Msg(H(2, 4)), Close(), Emote('aq02'), Msg(H(2, 5)), Close(),
            Multi('H2_AQ02', 'ShadowH2_Scientist', 'H2_SCI', 'ShadowH2_Scientist', 'STEVEN')]),
        Step('after', SR, chain=True, actions=[
            Leave('sci1', 'sci2', 'aq02'), Msg(H(2, 6)), Close(), Face('steven', 'player'), Msg(H(2, 7)), Close(),
            Finish('steven')]),
    ]))

# ---------------------------------------------------------------- 3: New Mauville
NM = 'NewMauville_Inside'
MISSIONS.append(Mission(
    R, 3, 'New Mauville', "Mauville's lights\nflicker. The drain\nleads to New Mauville.", 'Route 110', 16, 'MAGNET', 1,
    'IsClosed(SHADOW_H2)', ('NewMauville_Entrance', ('warp', 0)), H(3, 2),
    people=[
        P('wattson_meet', 'OBJ_EVENT_GFX_WATTSON', shown='meet', at='meet'),
        P('matt_meet', MATT, shown='meet', at='meet'),
        P('mg02', GF, shown=('generator', 'end'), near=(NM, ('warp', 0)), trainer=('H3_MG02', 'ShadowH3_Mg02')),
        P('aq03', GM, shown=('generator', 'end'), near=(NM, ('warp', 0)), trainer=('H3_AQ03', 'ShadowH3_Aq03')),
        P('manectric', 'OBJ_EVENT_GFX_SPECIES(MANECTRIC)', shown=('generator', 'end'), at='generator', slot=0),
        P('keygrunt', GM, shown=('generator', 'after'), at='generator', slot=1),
        P('sci', SCI, shown=('generator', 'after'), at='generator', slot=2),
        P('wattson', 'OBJ_EVENT_GFX_WATTSON', at='generator', slot='side'),
        P('matt', MATT, at='generator', slot='side'),
    ],
    meeting=Say(H(3, 3)) + [Close(), Leave('wattson_meet', 'matt_meet')],
    steps=[
        Step('generator', NM, anchor=('warp', 0), on=('talk', 'sci'), actions=[
            Msg(H(3, 4)), Close(), Flash(), Cry('MANECTRIC'), Msg(H(3, 5)), Close(), Flash(), Fade(),
            Msg(H(3, 6)), Close(), Emote('sci'), Msg(H(3, 7)), Close(),
            Battle('H3_SCI', 'ShadowH3_BattleTheCipherScientist')]),
        Step('after', NM, chain=True, actions=[
            Leave('sci', 'keygrunt'), Add('wattson', 'matt'), Msg(H(3, 8)), Close(), Aura('manectric')]
            + Take(3, 'MANECTRIC', 74) + [
            Rm('manectric'), Msg(H(3, 9)), Close(), Finish('wattson', 'matt', 'mg02', 'aq03')]),
    ]))

# ---------------------------------------------------------------- 4: Mt. Pyre
PX, PS = 'MtPyre_Exterior', 'MtPyre_Summit'
MISSIONS.append(Mission(
    R, 4, 'Mt. Pyre', 'Grunts in both\nteams\' colours are\nclimbing to the Orbs.', 'Mt. Pyre', 18, 'SPELL_TAG', 1,
    'IsClosed(SHADOW_H2)', (PX, ('warp', 0)), H(4, 2),
    people=[
        P('maxie_meet', MAXIE, shown='meet', at='meet'),
        P('archie_meet', ARCHIE, shown='meet', at='meet'),
        P('mg03', GM, shown=('path', 'path_after'), at='path', slot=0),
        P('aq04', GF, shown=('path', 'path_after'), at='path', slot=1),
        P('maxie1', MAXIE, shown=('path', 'summit'), at='path', slot='side'),
        P('archie1', ARCHIE, shown=('path', 'summit'), at='path', slot='side'),
        P('sci', SCI, shown=('summit', 'after'), at='summit', slot=0),
        P('aq05', GM, shown=('summit', 'after'), at='summit', slot=1),
        P('maxie2', MAXIE, shown=('summit', 'end'), at='summit', slot='side'),
        P('archie2', ARCHIE, shown=('summit', 'end'), at='summit', slot='side'),
    ],
    meeting=Say(H(4, 3)) + [Close(), Leave('maxie_meet', 'archie_meet')],
    steps=[
        Step('path', PX, anchor=('warp', 1), on=('talk', 'mg03'), actions=[
            Msg(H(4, 4)), Close(), Multi('H4_MG03', 'ShadowH4_Mg03', 'H4_AQ04', 'ShadowH4_Mg03', 'MAXIE')]),
        Step('path_after', PX, chain=True, actions=[Leave('mg03', 'aq04')]),
        Step('summit', PS, anchor=('warp', 1), actions=[
            Msg(H(4, 5)), Close(), Multi('H4_SCI', 'ShadowH4_Scientist', 'H4_AQ05', 'ShadowH4_Scientist', 'ARCHIE')]),
        Step('after', PS, chain=True, actions=[
            Leave('sci', 'aq05'), Msg(H(4, 6)), Close(), Msg(H(4, 7)), Close(), Finish('maxie2', 'archie2')]),
    ]))

# ---------------------------------------------------------------- 5: Lilycove City, the museum
LC, MU, ROOF = 'LilycoveCity', 'LilycoveCity_LilycoveMuseum_2F', 'LilycoveCity_DepartmentStoreRooftop'
MISSIONS.append(Mission(
    R, 5, 'Lilycove City', "Cipher is casing the\nmuseum's new Key\nStone exhibit.", 'The museum', 20, 'SHINY_STONE', 1,
    'IsClosed(SHADOW_H3) && IsClosed(SHADOW_H4)', (LC, ('warp', 3)), H(5, 2),
    people=[
        P('rival_meet', RIVAL, shown='meet', at='meet'),
        P('shelly_meet', SHELLY, shown='meet', at='meet'),
        P('curator', 'OBJ_EVENT_GFX_GENTLEMAN', shown=('exhibit', 'beach'), at='exhibit', slot=0),
        P('rival1', RIVAL, shown=('exhibit', 'beach'), at='exhibit', slot='side'),
        P('mg04', GF, shown=('exhibit', 'end'), near=(ROOF, ('warp', 0)), trainer=('H5_MG04', 'ShadowH5_Mg04')),
        P('aq06', GM, shown=('exhibit', 'end'), near=(ROOF, ('warp', 0)), trainer=('H5_AQ06', 'ShadowH5_Aq06')),
        P('mg05', GM, shown=('beach', 'after'), at='beach', slot=0),
        P('aq07', GF, shown=('beach', 'after'), at='beach', slot=1),
        P('shelly', SHELLY, shown=('beach', 'end'), at='beach', slot='side'),
        P('rival2', RIVAL, shown=('beach', 'end'), at='beach', slot='side'),
        P('curator2', 'OBJ_EVENT_GFX_GENTLEMAN', at='beach', slot=2),
    ],
    meeting=Say(H(5, 3)) + [Close(), Leave('rival_meet', 'shelly_meet')],
    steps=[
        Step('exhibit', MU, anchor=('warp', 0), actions=[
            Msg(H(5, 4)), Close(), Fade(), Sound('SE_GLASS_FLUTE'), Msg(H(5, 5)), Close()]),
        Step('beach', LC, anchor=('warp', 6), on=('talk', 'mg05'), actions=[
            Msg(H(5, 6)), Close(), Multi('H5_MG05', 'ShadowH5_Mg05', 'H5_AQ07', 'ShadowH5_Mg05', 'RIVAL5')]),
        Step('after', LC, chain=True, actions=[
            Leave('mg05', 'aq07'), Add('curator2'), Msg(H(5, 7)), Close(), Msg(H(5, 8)), Close(),
            Finish('shelly', 'rival2', 'curator2', 'mg04', 'aq06')]),
    ]))

# ---------------------------------------------------------------- 6: Sootopolis City, the Cave of Origin
SC, CE, C1, CB = 'SootopolisCity', 'CaveOfOrigin_Entrance', 'CaveOfOrigin_1F', 'CaveOfOrigin_B1F'
MISSIONS.append(Mission(
    R, 6, 'Sootopolis City', 'Divers seen at night\nby the Cave of\nOrigin.', 'The Cave of Origin', 22, 'MYSTIC_WATER', 1,
    'IsClosed(SHADOW_H4)', (SC, ('warp', 3)), H(6, 2),
    people=[
        P('wallace_meet', WALLACE, shown='meet', at='meet'),
        P('archie_meet', ARCHIE, shown='meet', at='meet'),
        P('aq08', GF, shown=('chamber', 'end'), near=(CE, ('warp', 1)), trainer=('H6_AQ08', 'ShadowH6_Aq08')),
        P('mg06', GM, shown=('chamber', 'end'), near=(C1, ('warp', 1)), trainer=('H6_MG06', 'ShadowH6_Mg06')),
        P('sci', SCI, shown=('chamber', 'after'), at='chamber', slot=0),
        P('mg07', GF, shown=('chamber', 'sci'), at='chamber', slot=1),
        P('aq09', GM, shown=('chamber', 'sci'), at='chamber', slot=2),
        P('wallace', WALLACE, shown=('chamber', 'end'), at='chamber', slot='side'),
        P('archie', ARCHIE, shown=('chamber', 'end'), at='chamber', slot='side'),
    ],
    meeting=Say(H(6, 3)) + [Close(), Leave('wallace_meet', 'archie_meet')],
    steps=[
        Step('chamber', CB, anchor=('warp', 0), actions=[
            Msg(H(6, 4)), Close(), Msg(H(6, 5)), Close(), Emote('archie', '...'), Msg(H(6, 6)), Close(),
            Multi('H6_MG07', 'ShadowH6_Mg07', 'H6_AQ09', 'ShadowH6_Mg07', 'WALLACE')]),
        Step('sci', CB, chain=True, actions=[Leave('mg07', 'aq09'), Battle('H6_SCI', 'ShadowH6_BattleTheCipherScientist')]),
        Step('after', CB, chain=True, actions=[
            Leave('sci'), Msg(H(6, 7)), Close(), Finish('wallace', 'archie', 'aq08', 'mg06')]),
    ]))

# ---------------------------------------------------------------- 7: Mossdeep City, the Space Center
MC, S1, S2 = 'MossdeepCity', 'MossdeepCity_SpaceCenter_1F', 'MossdeepCity_SpaceCenter_2F'
MISSIONS.append(Mission(
    R, 7, 'Mossdeep City', "Cipher is probing\nthe Space Center's\nsecurity.", 'The Space Center', 26, 'COMET_SHARD', 1,
    'IsClosed(SHADOW_H5)', (MC, ('warp', 8)), H(7, 2),
    people=[
        P('steven_meet', STEVEN, shown='meet', at='meet'),
        P('rival_meet', RIVAL, shown='meet', at='meet'),
        P('tabitha_meet', TABITHA, shown='meet', at='meet'),
        P('steven1', STEVEN, shown=('lobby', 'lab'), at='lobby', slot=0),
        P('tabitha1', TABITHA, shown=('lobby', 'lab'), at='lobby', slot=1),
        P('lobby1', GM, shown=('lobby', 'lab'), at='lobby', slot=2),
        P('lobby2', GF, shown=('lobby', 'lab'), at='lobby', slot=3),
        P('rival1', RIVAL, shown=('lab', 'end'), at='lab', slot='side'),
        P('mg08', GM, shown=('lab', 'after'), at='lab', slot=0),
        P('aq10', GF, shown=('lab', 'after'), at='lab', slot=1),
        P('steven2', STEVEN, at='lab', slot=2),
        P('tabitha2', TABITHA, at='lab', slot=3),
        P('director', SCI, at='lab', slot=4),
    ],
    meeting=Say(H(7, 3)) + [Close(), Sound('SE_NOT_EFFECTIVE'), Msg(H(7, 4)), Close(),
                            Leave('steven_meet', 'rival_meet', 'tabitha_meet')],
    steps=[
        Step('lobby', S1, anchor=('warp', 0), actions=[Msg(H(7, 5)), Close()]),
        Step('lab', S2, anchor=('warp', 0), actions=[
            Msg(H(7, 6)), Close(), Emote('mg08'), Emote('aq10'),
            Multi('H7_MG08', 'ShadowH7_Mg08', 'H7_AQ10', 'ShadowH7_Mg08', 'RIVAL7')]),
        Step('after', S2, chain=True, actions=[
            Leave('mg08', 'aq10'), Add('steven2', 'tabitha2', 'director'), Msg(H(7, 7)), Close(), Msg(H(7, 8)), Close(),
            Finish('rival1', 'steven2', 'tabitha2', 'director')]),
    ]))

# ---------------------------------------------------------------- 8: Route 119, the Weather Institute
R119, W1, W2 = 'Route119', 'Route119_WeatherInstitute_1F', 'Route119_WeatherInstitute_2F'
MISSIONS.append(Mission(
    R, 8, 'Route 119', "The Weather Institute's\nPrimal storm records\nwere broken into.", 'The Weather Institute', 30,
    'DAMP_ROCK', 1, 'IsClosed(SHADOW_H6)', (R119, ('warp', 0)), H(8, 2),
    people=[
        P('shelly_meet', SHELLY, shown='meet', at='meet'),
        P('aq11', GM, shown=('records', 'end'), near=(W1, ('warp', 0)), trainer=('H8_AQ11', 'ShadowH8_Aq11')),
        P('mg09', GF, shown=('records', 'end'), near=(W1, ('warp', 0)), trainer=('H8_MG09', 'ShadowH8_Mg09')),
        P('sci', SCI, shown=('records', 'after'), at='records', slot=0),
        P('aq12', GF, shown=('records', 'after'), at='records', slot=1),
        P('shelly', SHELLY, shown=('records', 'end'), at='records', slot='side'),
        P('isci', 'OBJ_EVENT_GFX_SCIENTIST_2', at='records', slot=2),
    ],
    meeting=Say(H(8, 3)) + [Close(), Leave('shelly_meet')],
    steps=[
        Step('records', W2, anchor=('warp', 0), actions=[
            Msg(H(8, 4)), Close(), Emote('sci'), Emote('aq12'),
            Multi('H8_SCI', 'ShadowH8_Scientist', 'H8_AQ12', 'ShadowH8_Scientist', 'SHELLY')]),
        Step('after', W2, chain=True, actions=[
            Leave('sci', 'aq12'), Add('isci'), Msg(H(8, 5)), Close(), Finish('shelly', 'isci', 'aq11', 'mg09')]),
    ]))

# ---------------------------------------------------------------- 9: Sky Pillar
R131, ST = 'Route131', 'SkyPillar_Top'
MISSIONS.append(Mission(
    R, 9, 'Sky Pillar', 'Lights at the top of\nSky Pillar at night.\nZinnia called it in.', 'Sky Pillar', 34,
    'DRAGON_FANG', 1, 'IsClosed(SHADOW_H7) && IsClosed(SHADOW_H8)', ('SkyPillar_Entrance', ('warp', 0)), H(9, 2),
    people=[
        P('zinnia_meet', ZINNIA, shown='meet', at='meet'),
        P('courtney_meet', COURTNEY, shown='meet', at='meet'),
        P('mg10', GM, shown=('summit', 'end'), near=('SkyPillar_2F', ('warp', 0)), trainer=('H9_MG10', 'ShadowH9_Mg10')),
        P('aq13', GF, shown=('summit', 'end'), near=('SkyPillar_4F', ('warp', 0)), trainer=('H9_AQ13', 'ShadowH9_Aq13')),
        P('salamence', 'OBJ_EVENT_GFX_SPECIES(SALAMENCE)', shown=('summit', 'end'), at='summit', slot=0),
        P('sci', SCI, shown=('summit', 'after'), at='summit', slot=1),
        P('mg11', GF, shown=('summit', 'after'), at='summit', slot=2),
        P('chant1', GM, shown=('summit', 'after'), at='summit', slot=3),
        P('chant2', GF, shown=('summit', 'after'), at='summit', slot=4),
        P('zinnia', ZINNIA, shown=('summit', 'end'), at='summit', slot='side'),
        P('courtney', COURTNEY, shown=('summit', 'end'), at='summit', slot='side'),
    ],
    meeting=Say(H(9, 3)) + [Close(), Leave('zinnia_meet', 'courtney_meet')],
    steps=[
        Step('summit', ST, anchor=('warp', 0), actions=[
            Msg(H(9, 4)), Close(), Flash(), Cry('SALAMENCE'), Msg(H(9, 5)), Close(), Flash(), Cry('SALAMENCE'),
            Msg(H(9, 6)), Close(), Fade(), Msg(H(9, 7)), Close(), Emote('sci'), Msg(H(9, 8)), Close(),
            Multi('H9_SCI', 'ShadowH9_Scientist', 'H9_MG11', 'ShadowH9_Scientist', 'ZINNIA')]),
        Step('after', ST, chain=True, actions=[
            Leave('sci', 'mg11', 'chant1', 'chant2'), Aura('salamence')] + Take(9, 'SALAMENCE', 83) + [
            Rm('salamence'), Msg(H(9, 9)), Close(), Msg(H(9, 10)), Close(), Finish('zinnia', 'courtney', 'mg10', 'aq13')]),
    ]))

# ---------------------------------------------------------------- 10: Southern Island
HB, SE, SI = 'LilycoveCity_Harbor', 'SouthernIsland_Exterior', 'SouthernIsland_Interior'
VESPER_LATI = ('special', 'PW_ShadowVesperLati')     # TRUE: Latias
MISSIONS.append(Mission(
    R, 10, 'Southern Island', 'Vesper has gone\nafter the Eon\nPokémon.', 'Lilycove harbour', 70, 'MASTER_BALL', 1,
    'TRUE', (HB, ('warp', 0)), H(10, 2),
    people=[
        P('rival_meet', RIVAL, shown='meet', at='meet'),
        P('steven_meet', STEVEN, shown='meet', at='meet'),
        P('wallace_meet', WALLACE, shown='meet', at='meet'),
        P('maxie_meet', MAXIE, shown='meet', at='meet'),
        P('archie_meet', ARCHIE, shown='meet', at='meet'),
        # the beach: the real teams hold the line
        P('maxie1', MAXIE, shown=('beach', 'clearing'), at='beach', slot=0),
        P('archie1', ARCHIE, shown=('beach', 'clearing'), at='beach', slot=1),
        P('tabitha1', TABITHA, shown=('beach', 'clearing'), at='beach', slot=2),
        P('shelly1', SHELLY, shown=('beach', 'clearing'), at='beach', slot=3),
        P('rival1', RIVAL, shown=('beach', 'clearing'), at='beach', slot='side'),
        P('mg12', GM, shown=('beach', 'clearing'), near=(SE, ('warp', 0))),
        P('aq14', GF, shown=('beach', 'clearing'), near=(SE, ('warp', 0))),
        # the clearing
        P('vesper', VESPER, shown=('clearing', 'after'), at='clearing', slot=0),
        P('lati', 'OBJ_EVENT_GFX_SPECIES(LATIOS)', shown=('clearing', 'after'), at='clearing', slot=1),
        P('rival2', RIVAL, shown=('clearing', 'dawn'), at='clearing', slot='side'),
        P('zinnia1', ZINNIA, at='clearing', slot=2),
        # dawn on the beach
        P('maxie2', MAXIE, shown=('dawn', 'end'), at='dawn', slot=0),
        P('archie2', ARCHIE, shown=('dawn', 'end'), at='dawn', slot=1),
        P('steven2', STEVEN, shown=('dawn', 'end'), at='dawn', slot=2),
        P('wallace2', WALLACE, shown=('dawn', 'end'), at='dawn', slot=3),
        P('zinnia2', ZINNIA, shown=('dawn', 'end'), at='dawn', slot=4),
        P('shelly2', SHELLY, shown=('dawn', 'end'), at='dawn', slot=5),
        P('rival3', RIVAL, shown=('dawn', 'end'), at='dawn', slot='side'),
    ],
    meeting=Say(H(10, 3)) + [Close(), Leave('rival_meet', 'steven_meet', 'wallace_meet', 'maxie_meet', 'archie_meet')],
    steps=[
        Step('sail', HB, chain=True, actions=[Fade(), Warp(SE, 13, 22)]),
        Step('beach', SE, anchor=(13, 22), actions=[Msg(H(10, 4)), Close(), Msg(H(10, 5)), Close()]),
        Step('path', SE, anchor=('warp', 0), on=('talk', 'mg12'), actions=[
            Multi('H10_MG12', 'ShadowH10_Mg12', 'H10_AQ14', 'ShadowH10_Mg12', 'RIVAL10')]),
        Step('clearing', SI, anchor=('warp', 0), actions=[
            Msg(H(10, 6)), Close(), Msg(H(10, 7)), Close(), Flash(), Cry('LATIOS'), Flash(), Msg(H(10, 8)), Close(),
            Msg(H(10, 9)), Close(), Msg('ShadowH10_BattleAdminVesper_Intro'), Close(),
            If(VESPER_LATI, [Multi('H10_VESPER_LATIAS', 'ShadowH10_BattleAdminVesper', None, None, 'RIVAL10', intro=False)],
               [Multi('H10_VESPER_LATIOS', 'ShadowH10_BattleAdminVesper', None, None, 'RIVAL10', intro=False)])]),
        Step('after', SI, chain=True, actions=[
            If(('special2', 'LATIAS'), [SetFlag('FLAG_PW_SHADOW_HOENN_LATI_SNAGGED')]),
            If(('special2', 'LATIOS'), [SetFlag('FLAG_PW_SHADOW_HOENN_LATI_SNAGGED')]),
            If(('flag', 'FLAG_PW_SHADOW_HOENN_LATI_SNAGGED'), [Msg(H(10, 10)), Close(), Rm('lati')],
               [Msg(H(10, 11)), Close()]),
            Cry('SALAMENCE'), Add('zinnia1'), Msg(H(10, 12)), Close(), Msg(H(10, 13)), Close(), Flash(),
            Rm('vesper', 'lati'), Fade(), Warp(SE, 13, 22)]),
        Step('dawn', SE, anchor=(13, 22), actions=[
            Msg(H(10, 14)), Close(), Msg(H(10, 15)), Close(), Msg(H(10, 16)), Close(), Fade(), Msg(H(10, 17)), Close(),
            SetFlag('FLAG_PW_SHADOW_HOENN_DONE'),
            Finish('maxie2', 'archie2', 'steven2', 'wallace2', 'zinnia2', 'shelly2', 'rival3')]),
    ]))
