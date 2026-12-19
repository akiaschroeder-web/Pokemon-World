# Pokemon World: everyone who enters the Pokemon World Championships (worlds.py turns this into src/data/pw_worlds.h).
#
# E(name, source trainer, overworld graphics, song, rank, team, before the battle, beaten, ...)
#   source: the trainer (src/data/*.party) whose class and picture are used; cls / pic override them
#   rank:   1 Leaders and Captains, 2 Elite Four and Brains, 3 Champions: the odds in the matches the player doesn't fight
#   team:   six species. SPECIES^ITEM holds a Mega Stone or Z-Crystal, SPECIES^DMAX Dynamaxes (its Gigantamax form if it
#           has one), SPECIES^TERA:TYPE Terastallizes. The FIRST mark is the trainer's gimmick; in the final all four are
#           used, and worlds.py adds the ones a team doesn't mark.
#   lines:  two strings, or the number of a person of Black 2's PWT, who says their own lines from there
#   who:    only there if ... (RED: the player isn't Red; LEAF: the player is Red; and so on)
ROSTER = []


def E(name, src, gfx, song, rank, team, before=None, beaten=None, **kw):
    ROSTER.append(dict(name=name, src=src, gfx=gfx, song=song, rank=rank, team=team.split(), before=before, beaten=beaten, **kw))


LEADER, E4, CHAMPION = 'TRAINER_CLASS_LEADER', 'TRAINER_CLASS_ELITE_FOUR', 'TRAINER_CLASS_CHAMPION'

# ---------------------------------------------------------------- Kanto
K, KE = 'MUS_RG_VS_GYM_LEADER', 'MUS_RG_VS_GYM_LEADER'
E('Brock', 'BROCK', 'BROCK', K, 1, 'STEELIX^STEELIXITE GOLEM KABUTOPS TYRANITAR AERODACTYL RHYPERIOR', 20)
E('Misty', 'MISTY', 'MISTY', K, 1, 'STARMIE^STARMINITE GYARADOS LAPRAS LANTURN MILOTIC BLASTOISE', 21)
E('Lt. Surge', 'LEADER_LT_SURGE', 'LT_SURGE', K, 1, 'RAICHU^RAICHUNITE_X ELECTRODE MAGNEZONE ELECTIVIRE JOLTEON LANTURN', 22)
E('Erika', 'ERIKA', 'ERIKA', K, 1, 'VICTREEBEL^VICTREEBELITE VILEPLUME TANGROWTH JUMPLUFF BELLOSSOM EXEGGUTOR', 23)
E('Sabrina', 'SABRINA', 'SABRINA', K, 1, 'ALAKAZAM^ALAKAZITE ESPEON MR_MIME SLOWKING EXEGGUTOR METAGROSS', 24)
E('Blaine', 'BLAINE', 'BLAINE', K, 1, 'CHARIZARD^CHARIZARDITE_Y ARCANINE NINETALES MAGMORTAR RAPIDASH FLAREON', 25)
E('Janine', 'JANINE', 'HNS_JANINE', 'MUS_HG_VS_GYM_LEADER_KANTO', 1, 'CROBAT^POISONIUM_Z VENOMOTH WEEZING NIDOQUEEN ROSERADE TENTACRUEL', 35)
E('Blue', 'BLUE', 'BLUE', 'MUS_RG_VS_CHAMPION', 3, 'PIDGEOT^PIDGEOTITE ALAKAZAM ARCANINE EXEGGUTOR RHYPERIOR GYARADOS', 14, cls=CHAMPION)
E('Lorelei', 'ELITE_FOUR_LORELEI_2', 'LORELEI', KE, 2, 'SLOWBRO^SLOWBRONITE LAPRAS CLOYSTER JYNX DEWGONG MAMOSWINE',
  "The whole world is here, and every one\nof them came to win.\\pGood. I'd be bored with anything less.\nFreeze.",
  "You broke the ice. All of it.")
E('Bruno', 'BRUNO_2', 'BRUNO', 'MUS_HG_VS_GYM_LEADER', 2, 'MACHAMP^DMAX STEELIX HITMONLEE HITMONCHAN HITMONTOP POLIWRATH',
  "I've trained in mountains on every\ncontinent for a day like this.\\pWe will grind you down with our\nsuperior power! Hoo hah!",
  "My job is done. Go face your next\nchallenge.")
E('Agatha', 'ELITE_FOUR_AGATHA_2', 'AGATHA', KE, 2, 'GENGAR^GENGARITE CROBAT MISMAGIUS ARBOK WEEZING MAROWAK_ALOLA',
  "They asked if I was too old for a world\ntournament. Hah!\\pI'll show you how a real Trainer\nbattles!",
  "Oh, my. You're something special, child.")
E('Koga', 'KOGA_2', 'KOGA', 'MUS_HG_VS_GYM_LEADER', 2, 'BEEDRILL^BEEDRILLITE CROBAT MUK TENTACRUEL NIDOKING VENOMOTH',
  "Fwahahahaha! Confusion, sleep, poison...\nThe world's stage is the same as any.\\pBehold the techniques of the ninja!",
  "You have proven your worth!")
E('Will', 'WILL_2', 'HNS_WILL', 'MUS_HG_VS_GYM_LEADER', 2, 'GARDEVOIR^GARDEVOIRITE XATU SLOWBRO JYNX EXEGGUTOR GRUMPIG',
  "I have trained all around the world, and\nnow the world has come to me.\\pLosing is not an option!",
  "I can't believe it. But I'll keep making\nmyself better.")
E('Karen', 'HNS_KAREN_2', 'HNS_KAREN', 'MUS_HG_VS_GYM_LEADER', 2, 'HOUNDOOM^HOUNDOOMINITE UMBREON WEAVILE HONCHKROW ABSOL SPIRITOMB',
  "Strong Pokémon, weak Pokémon. That's only\nthe perception of people.\\pI'm here with my favorites. Are you?",
  "I like your style. You understand what's\nimportant.")
E('Lance', 'LANCE_2', 'LANCE', 'MUS_HG_VS_CHAMPION', 3, 'DRAGONITE^DRAGONINITE CHARIZARD GYARADOS AERODACTYL SALAMENCE KINGDRA', 15)
E('Red', 'RED_2', 'RED', 'MUS_HG_VS_CHAMPION', 3, 'CHARIZARD^CHARIZARDITE_X PIKACHU@LIGHT_BALL VENUSAUR BLASTOISE SNORLAX LAPRAS',
  "......", "...!", who='RED')
E('Leaf', 'PW_LEAF_MT_SILVER', 'LEAF', 'MUS_HG_VS_CHAMPION', 3, 'VENUSAUR^VENUSAURITE PIKACHU@LIGHT_BALL CHARIZARD BLASTOISE SNORLAX ESPEON',
  "I started out with one Pokémon in Pallet\nTown, same as you.\\pShow me how far you've come!",
  "That was the best battle I've had in\nyears!", who='LEAF', female=True)

# ---------------------------------------------------------------- Johto
J = 'MUS_HG_VS_GYM_LEADER'
E('Falkner', 'FALKNER_2', 'HNS_FALKNER', J, 1, 'PIDGEOT^PIDGEOTITE CROBAT SWELLOW HONCHKROW XATU NOCTOWL', 27)
E('Bugsy', 'BUGSY_2', 'HNS_BUGSY', J, 1, 'SCIZOR^SCIZORITE HERACROSS PINSIR SHUCKLE YANMEGA ARMALDO', 28)
E('Whitney', 'WHITNEY_2', 'HNS_WHITNEY', J, 1, 'LOPUNNY^LOPUNNITE MILTANK BLISSEY TAUROS AMBIPOM URSARING', 29)
E('Morty', 'MORTY_2', 'HNS_MORTY', J, 1, 'GENGAR^GENGARITE MISMAGIUS BANETTE DUSKNOIR CHANDELURE FROSLASS', 30)
E('Chuck', 'CHUCK_2', 'HNS_CHUCK', J, 1, 'HERACROSS^HERACRONITE POLIWRATH MACHAMP HITMONTOP HITMONCHAN ANNIHILAPE', 31)
E('Jasmine', 'JASMINE_2', 'HNS_JASMINE', J, 1, 'STEELIX^STEELIXITE MAGNEZONE FORRETRESS SKARMORY AMPHAROS LUCARIO', 32)
E('Pryce', 'PRYCE_2', 'HNS_PRYCE', J, 1, 'MAMOSWINE^ICIUM_Z JYNX DEWGONG CLOYSTER LAPRAS WEAVILE', 33)
E('Clair', 'CLAIR_2', 'HNS_CLAIR', J, 1, 'ALTARIA^ALTARIANITE KINGDRA DRAGONITE SALAMENCE GYARADOS GARCHOMP', 34)

# ---------------------------------------------------------------- Hoenn
H, HE, HB = 'MUS_VS_GYM_LEADER', 'MUS_VS_ELITE_FOUR', 'MUS_VS_FRONTIER_BRAIN'
E('Roxanne', 'ROXANNE_5', 'ROXANNE', H, 1, 'AGGRON^AGGRONITE PROBOPASS ARMALDO CRADILY GOLEM RELICANTH', 36)
E('Brawly', 'BRAWLY_5', 'BRAWLY', H, 1, 'MEDICHAM^MEDICHAMITE HARIYAMA BRELOOM MACHAMP HERACROSS MIENSHAO', 37)
E('Wattson', 'WATTSON_5', 'WATTSON', H, 1, 'MANECTRIC^MANECTITE MAGNEZONE ELECTRODE ROTOM AMPHAROS RAICHU', 38)
E('Flannery', 'FLANNERY_5', 'FLANNERY', H, 1, 'CAMERUPT^CAMERUPTITE TORKOAL CHANDELURE BLAZIKEN HOUNDOOM MAGMORTAR', 39)
E('Norman', 'NORMAN_5', 'NORMAN', H, 1, 'KANGASKHAN^KANGASKHANITE SLAKING AMBIPOM STARAPTOR EXPLOUD BLISSEY', 40)
E('Winona', 'WINONA_5', 'WINONA', H, 1, 'ALTARIA^ALTARIANITE SKARMORY PELIPPER TROPIUS SWELLOW HONCHKROW', 41)
E('Tate', 'TATE_AND_LIZA_5', 'TATE', H, 1, 'GALLADE^GALLADITE SOLROCK XATU BRONZONG CLAYDOL REUNICLUS', 42, pic='TRAINER_PIC_B2_124')
E('Liza', 'TATE_AND_LIZA_5', 'LIZA', H, 1, 'GARDEVOIR^GARDEVOIRITE LUNATONE ESPEON GOTHITELLE CLAYDOL GRUMPIG', 43, pic='TRAINER_PIC_B2_125', female=True)
E('Juan', 'JUAN_5', 'JUAN', H, 1, 'SHARPEDO^SHARPEDONITE KINGDRA POLITOED WALREIN CRAWDAUNT WHISCASH', 44)
E('Sidney', 'SIDNEY', 'SIDNEY', HE, 2, 'ABSOL^ABSOLITE SHIFTRY SHARPEDO ZOROARK SCRAFTY MANDIBUZZ',
  "That's a good look you've got there. I\nlike that!\\pLet's you and me enjoy a battle only\nthis stage can give us!",
  "Well, how do you like that? I lost!\nEh, it was fun, so it doesn't matter.")
E('Phoebe', 'PHOEBE', 'PHOEBE', HE, 2, 'SABLEYE^SABLENITE DUSKNOIR BANETTE CHANDELURE DRIFBLIM MISMAGIUS',
  "Ahahaha! My grandmother's watching from\nMt. Pyre, I just know it.\\pCome on! Can you even inflict damage on\nmy Pokémon?",
  "Oh, darn. I've gone and lost!")
E('Glacia', 'GLACIA', 'GLACIA', HE, 2, 'GLALIE^GLALITITE FROSLASS VANILLUXE BEARTIC ABOMASNOW WALREIN',
  "I came to Hoenn from afar to hone my\nskills. Now I've traveled once more.\\pLet me battle with my all.",
  "You and your Pokémon... How hot your\nspirits burn!")
E('Drake', 'DRAKE', 'DRAKE', HE, 2, 'SALAMENCE^SALAMENCITE ALTARIA FLYGON KINGDRA DRAGALGE HAXORUS',
  "For us to battle with Pokémon as\npartners, do you know what is needed?\\pIf you do, then let the world see it!",
  "Superb, it should be said.")
E('Steven', 'STEVEN', 'STEVEN', 'MUS_VS_CHAMPION', 3, 'METAGROSS^METAGROSSITE SKARMORY CLAYDOL AGGRON CRADILY ARMALDO', 16, cls=CHAMPION)
E('Wallace', 'WALLACE', 'WALLACE', 'MUS_VS_CHAMPION', 3, 'GYARADOS^GYARADOSITE MILOTIC WAILORD TENTACRUEL LUDICOLO WHISCASH', 17)
E('Noland', 'NOLAND', 'NOLAND', HB, 2, 'SCIZOR^SCIZORITE MAGNEZONE PORYGON_Z BLISSEY METAGROSS STARMIE',
  "Rentals were all I could get past the\nFactory door. These are my own!\\pDon't go hard on the machinery, hey?",
  "Good going! Knowledge like yours beats\nany machine.")
E('Greta', 'GRETA', 'GRETA', HB, 2, 'HERACROSS^HERACRONITE UMBREON SHEDINJA GENGAR BRELOOM MEDICHAM',
  "Hey! The fight I've been waiting for!\\pDon't you dare hold back on me!",
  "No way! Good grief!\nYou are tough!")
E('Tucker', 'TUCKER', 'TUCKER', HB, 2, 'SWAMPERT^SWAMPERTITE SALAMENCE CHARIZARD METAGROSS LATIAS BLAZIKEN',
  "Ahahaha! Do you hear it? The roar of the\ncrowd! It's bigger than the Dome's!\\pLet's give them their money's worth!",
  "Grr... What the...\nMy fans! I'll be back for you!")
E('Lucy', 'LUCY', 'LUCY', HB, 2, 'GYARADOS^GYARADOSITE SEVIPER SHUCKLE MILOTIC STEELIX ARBOK',
  "Luck took you this far, did it?\\pI don't believe in luck running out.\nI believe in ending it.",
  "Hmph... Humph...")
E('Spenser', 'SPENSER', 'SPENSER', HB, 2, 'LAPRAS^DMAX CROBAT SLAKING ARCANINE SUICUNE TORKOAL',
  "Your Pokémon have their own hearts. Do\nyou trust them, with the world watching?\\pShow this old man!",
  "Ah, your bond holds even here.\nThat is true strength.")
E('Brandon', 'BRANDON', 'BRANDON', HB, 2, 'REGISTEEL^DMAX REGIROCK REGICE ARTICUNO ZAPDOS MOLTRES',
  "I've dug through ruins the world over!\\pNothing down there beats the thrill of\nstanding up here. Bring it on!",
  "Hah! There's always a bigger discovery\naround the corner.")
E('Anabel', 'ANABEL', 'ANABEL', HB, 2, 'LATIOS^LATIOSITE ENTEI RAIKOU SNORLAX METAGROSS ALAKAZAM',
  "The Battle Tower taught me how many\nstrong Trainers there are.\\pPlease, let me see your strength.",
  "...That was wonderful. Thank you.")

# ---------------------------------------------------------------- Sinnoh
S, SE, SC = 'MUS_VS_GYM_LEADER', 'MUS_VS_ELITE_FOUR', 'MUS_VS_FRONTIER_BRAIN'
E('Roark', 'SN_ROARK_2', 'SINNOH_ROARK', S, 1, 'AERODACTYL^AERODACTYLITE RAMPARDOS PROBOPASS GOLEM TYRANITAR RELICANTH', 45)
E('Gardenia', 'SN_GARDENIA_2', 'SINNOH_GARDENIA', S, 1, 'ROSERADE^GRASSIUM_Z TORTERRA BRELOOM TANGROWTH LEAFEON CHERRIM', 46)
E('Fantina', 'SN_FANTINA_2', 'SINNOH_FANTINA', S, 1, 'GENGAR^GENGARITE MISMAGIUS DRIFBLIM DUSKNOIR SPIRITOMB JELLICENT', 47)
E('Maylene', 'SN_MAYLENE_2', 'SINNOH_MAYLENE', S, 1, 'LUCARIO^LUCARIONITE MEDICHAM INFERNAPE TOXICROAK GALLADE MACHAMP', 48)
E('Crasher Wake', 'SN_WAKE_2', 'SINNOH_WAKE', S, 1, 'GYARADOS^GYARADOSITE FLOATZEL EMPOLEON LUDICOLO GASTRODON POLIWRATH', 49)
E('Byron', 'SN_BYRON_2', 'SINNOH_BYRON', S, 1, 'AGGRON^AGGRONITE BASTIODON BRONZONG MAGNEZONE EXCADRILL FORRETRESS', 50)
E('Candice', 'SN_CANDICE_2', 'SINNOH_CANDICE', S, 1, 'FROSLASS^FROSLASSITE ABOMASNOW WEAVILE GLACEON MAMOSWINE MEDICHAM', 51)
E('Volkner', 'SN_VOLKNER_2', 'SINNOH_VOLKNER', S, 1, 'ELECTIVIRE^ELECTRIUM_Z LUXRAY RAICHU JOLTEON LANTURN ROTOM_WASH', 52)
E('Aaron', 'SN_AARON_2', 'SINNOH_AARON', SE, 2, 'SCIZOR^SCIZORITE DRAPION YANMEGA VESPIQUEN HERACROSS VIKAVOLT',
  "Bug Pokémon are beautiful, and they're\ntough. The whole world's going to know!\\pI've trained hard for this. Let's go!",
  "I lost... But Bug Pokémon will keep on\ngrowing. So will I!")
E('Bertha', 'SN_BERTHA_2', 'SINNOH_BERTHA', SE, 2, 'RHYPERIOR^GROUNDIUM_Z HIPPOWDON GLISCOR MAMOSWINE WHISCASH GOLEM',
  "Well, well. You're quite the adorable\nTrainer. Come all this way, too!\\pNow let this old lady see how much\nyou've learned.",
  "Goodness! Such strength, and kindness\nbehind it.")
E('Flint', 'SN_FLINT_2', 'SINNOH_FLINT', SE, 2, 'HOUNDOOM^HOUNDOOMINITE INFERNAPE MAGMORTAR RAPIDASH FLAREON ARCANINE',
  "Are you fired up? Because I'm on fire!\\pVolkner had better be watching. Let's\nburn this stage down!",
  "...Phew! Burned down to nothing!\nThat was hot!")
E('Lucian', 'SN_LUCIAN_2', 'SINNOH_LUCIAN', SE, 2, 'GALLADE^GALLADITE MR_MIME ESPEON BRONZONG ALAKAZAM GIRAFARIG',
  "I had just finished my book. Your timing\nis excellent.\\pI will now give you my full attention.",
  "I see. A fine ending.\nI shall begin the next chapter.")
E('Cynthia', 'SN_CYNTHIA_2', 'SINNOH_CYNTHIA', 'MUS_DPP_VS_CYNTHIA', 3, 'GARCHOMP^GARCHOMPITE SPIRITOMB ROSERADE MILOTIC LUCARIO TOGEKISS', 18)
E('Palmer', None, 'SINNOH_PALMER', SC, 2, 'DRAGONITE^DRAGONINITE RHYPERIOR MILOTIC HEATRAN REGIGIGAS CRESSELIA',
  "So here's where you climbed to! The view\nfrom a Tower has nothing on this.\\pCome! Show the world your power!",
  "Wonderful! I've never been so glad to\nlose in front of so many.", cls='TRAINER_CLASS_PW_TOWER_TYCOON', pic='TRAINER_PIC_SINNOH_TOWER_TYCOON_PALMER')
E('Thorton', None, 'SINNOH_THORTON', SC, 2, 'METAGROSS^METAGROSSITE MAGNEZONE PORYGON_Z BRONZONG ELECTIVIRE SCIZOR',
  "I've got the data on every entrant here.\nYours was interesting.\\pLet's see if my machine's right.",
  "Huh... That wasn't in the numbers.", cls='TRAINER_CLASS_FACTORY_HEAD', pic='TRAINER_PIC_SINNOH_FACTORY_HEAD_THORTON')
E('Argenta', None, 'SINNOH_ARGENTA', SC, 2, 'SALAMENCE^SALAMENCITE HIPPOWDON GLISCOR MILOTIC TOGEKISS ARCANINE',
  "A Hall, a stadium... It makes no\ndifference to me, dear.\\pGive me a battle worth standing for!",
  "Marvelous. Simply marvelous.", cls='TRAINER_CLASS_PW_HALL_MATRON', pic='TRAINER_PIC_SINNOH_HALL_MATRON_ARGENTA', female=True)
E('Darach', None, 'SINNOH_DARACH', SC, 2, 'GALLADE^GALLADITE STARAPTOR EMPOLEON HOUNDOOM ENTEI LUCARIO',
  "My Lady has allowed me to enter in my\nown name today.\\pAs her valet, I shall not disgrace it.",
  "I have shown myself wanting.\nI offer you my congratulations.", cls='TRAINER_CLASS_PW_CASTLE_VALET', pic='TRAINER_PIC_SINNOH_CASTLE_VALET_DARACH')
E('Dahlia', None, 'SINNOH_DAHLIA', SC, 2, 'BLAZIKEN^BLAZIKENITE TOGEKISS MEDICHAM DUSKNOIR LUDICOLO ZAPDOS',
  "No roulette up here! Just you, me, and\nall that noise!\\pI love it! Let's dance!",
  "Ahh! And there goes my lucky streak!", cls='TRAINER_CLASS_PW_ARCADE_STAR', pic='TRAINER_PIC_SINNOH_ARCADE_STAR_DAHLIA', female=True)

# ---------------------------------------------------------------- Unova
U, UE, UC = 'MUS_B2_VS_GYMLEADER', 'MUS_BW_VS_SHITENNO', 'MUS_BW_VS_CHAMP'
O = 'UNOVA2_OBJ'
E('Cilan', 'B2_CILAN_496', O + '85', U, 1, 'SIMISAGE^TERA:GRASS FERROTHORN SERPERIOR WHIMSICOTT LILLIGANT MARACTUS', 11, cls=LEADER)
E('Chili', 'B2_CHILI_494', O + '179', U, 1, 'EMBOAR^EMBOARITE SIMISEAR HEATMOR DARMANITAN ARCANINE CAMERUPT', 9, cls=LEADER)
E('Cress', 'B2_CRESS_495', O + '178', U, 1, 'SAMUROTT^WATERIUM_Z SIMIPOUR SEISMITOAD AZUMARILL SLOWKING CRAWDAUNT', 10, cls=LEADER)
E('Lenora', 'BW_LENORA_21', O + '86', U, 1, 'KANGASKHAN^KANGASKHANITE WATCHOG STOUTLAND SAWSBUCK LICKILICKY BRAVIARY', 12, pic='TRAINER_PIC_B2_19')
E('Burgh', 'B2_BURGH_766', O + '225', U, 1, 'LEAVANNY^BUGINIUM_Z CRUSTLE ESCAVALIER ACCELGOR SCOLIPEDE DURANT', 2)
E('Elesa', 'B2_ELESA_767', O + '226', U, 1, 'EELEKTROSS^EELEKTROSSITE ZEBSTRIKA EMOLGA AMPHAROS LUXRAY GALVANTULA', 3)
E('Clay', 'B2_CLAY_768', O + '227', U, 1, 'EXCADRILL^EXCADRITE KROOKODILE GOLURK SEISMITOAD FLYGON MAMOSWINE', 4)
E('Skyla', 'B2_SKYLA_769', O + '228', U, 1, 'SWANNA^TERA:FLYING SWOOBAT UNFEZANT ARCHEOPS BRAVIARY SIGILYPH', 5)
E('Brycen', 'BW_BRYCEN_131', O + '91', U, 1, 'BEARTIC^TERA:ICE CRYOGONAL VANILLUXE WEAVILE WALREIN DEWGONG', 13, pic='TRAINER_PIC_B2_53')
E('Drayden', 'B2_DRAYDEN_770', O + '229', U, 1, 'HAXORUS^DMAX DRUDDIGON HYDREIGON FLYGON SALAMENCE ALTARIA', 6)
E('Cheren', 'B2_CHEREN_764', O + '223', U, 1, 'STOUTLAND^NORMALIUM_Z PORYGON_Z CINCCINO LICKILICKY BOUFFALANT UNFEZANT', 0)
E('Roxie', 'B2_ROXIE_765', O + '224', U, 1, 'SCOLIPEDE^SCOLIPITE GARBODOR TOXICROAK DRAPION CROBAT AMOONGUSS', 1)
E('Marlon', 'B2_MARLON_771', O + '230', U, 1, 'JELLICENT^DMAX CARRACOSTA WAILORD STARMIE MANTINE CLOYSTER', 7)
E('Shauntal', 'B2_SHAUNTAL_777', O + '93', UE, 2, 'CHANDELURE^CHANDELURITE COFAGRIGUS GOLURK DRIFBLIM JELLICENT FROSLASS',
  "Every one of these battles is a chapter.\nI've filled two notebooks already.\\pNow then. How shall ours be written?",
  "I'm... dumbfounded! What a scene\nthis will make!")
E('Grimsley', 'B2_GRIMSLEY_778', O + '94', UE, 2, 'SCRAFTY^SCRAFTINITE BISHARP KROOKODILE LIEPARD ABSOL TYRANITAR',
  "The stakes have never been higher than\nthey are in this ring.\\pI wouldn't miss it for the world. Shall\nwe see who comes out ahead?",
  "Ah, well. Losing big has a beauty of\nits own.")
E('Caitlin', 'B2_CAITLIN_780', O + '96', UE, 2, 'METAGROSS^METAGROSSITE GOTHITELLE REUNICLUS MUSHARNA SIGILYPH GALLADE',
  "All this clamor... It quite woke me up.\\pI shall appear before you with grace. Do\nsee that you are worthy of it.",
  "You and your Pokémon are both excellent\nand elegant.")
E('Marshal', 'B2_MARSHAL_779', O + '95', UE, 2, 'CONKELDURR^FIGHTINIUM_Z THROH SAWK MIENSHAO LUCARIO MACHAMP',
  "My master Alder fights in this\ntournament too. I will not shame him.\\pGreetings, Challenger. I will defeat\nyou with all I have!",
  "Whew! Well battled!")
E('Iris', 'B2_IRIS_781', O + '298', UC, 3, 'HAXORUS^DMAX HYDREIGON ARCHEOPS LAPRAS AGGRON SALAMENCE',
  "I've been looking forward to this so,\nso much!\\pMy Pokémon and I are going to give it\neverything. You'd better too!",
  "Aghhhh... I did my best, but we lost!\nYou're amazing!")
E('Alder', 'B2_ALDER_582', O + '97', UC, 3, 'VOLCARONA^BUGINIUM_Z CONKELDURR REUNICLUS KROOKODILE CHANDELURE BRAVIARY', 19, cls=CHAMPION)
E('N', 'B2_N_785', O + '103', 'MUS_BW_VS_N', 3, 'ZEKROM^TERA:DRAGON ZOROARK KLINKLANG VANILLUXE CARRACOSTA ARCHEOPS',
  "So many Pokémon, and all of them are\nhappy to be here. I can hear it.\\pI once wanted to end this. Now, I want\nto see it with them.",
  "Thank you. My friends say that they\nenjoyed it.")
E('Hilbert', 'SWSH_425', 'PW_HILBERT_NPC', 'MUS_BW_VS_RIVAL', 3, 'GIGALITH^DMAX COFAGRIGUS GOTHITELLE VANILLUXE MIENSHAO BOUFFALANT',
  "I've been looking for someone for a long\ntime. The trail led me back home.\\pJust for today, I'm a Trainer again.",
  "Wow. I've missed this!", who='HILBERT', cls=CHAMPION, pic='TRAINER_PIC_PW_HILBERT')
E('Hilda', 'SWSH_409', 'PW_HILDA_NPC', 'MUS_BW_VS_RIVAL', 3, 'AUDINO^AUDINITE CONKELDURR SAWK ARCHEOPS RUNERIGUS CHANDELURE',
  "I've been looking for someone for a long\ntime. The trail led me back home.\\pJust for today, I'm a Trainer again.",
  "Wow. I've missed this!", who='HILDA', cls=CHAMPION, pic='TRAINER_PIC_PW_HILDA', female=True)
E('Benga', 'B2_BENGA_202', O + '304', 'MUS_BW_VS_RIVAL', 2, 'GARCHOMP^GARCHOMPITE VOLCARONA DRAGONITE LATIOS LATIAS HYDREIGON',
  "You! I've been waiting to battle you\nagain!\\pGrandpa's around here somewhere. I'm\ngoing to show him who's stronger!",
  "Aw, man! You're so strong, it's fun!")
E('Ingo', 'PW_INGO', 'PW_SIDE_WARDEN_INGO_UNOVA', 'MUS_BW_BATTLE_SUBWAY', 2, 'CHANDELURE^CHANDELURITE GLISCOR MACHAMP TANGROWTH EXCADRILL KLINKLANG',
  "I have come back along a very long line\nto stand here.\\pFollow the rules, drive safely... and\ndepart for victory! All aboard!",
  "Bravo! Excellent! You have brought us\nto our destination!")
E('Emmet', 'PW_EMMET', O + '107', 'MUS_BW_BATTLE_SUBWAY', 2, 'EELEKTROSS^EELEKTROSSITE ARCHEOPS ESCAVALIER GALVANTULA DURANT GARBODOR',
  "I am Emmet. My brother is here too. We\nentered together. I like that.\\pI like winning more than anything else.\nAll aboard!",
  "I am Emmet. I lost to you.\nYou are very strong.")

# ---------------------------------------------------------------- Kalos
KG, KF, KC = 'MUS_STREAM_KALOS_VS_GYM_LEADER', 'MUS_STREAM_KALOS_VS_ELITE_FOUR', 'MUS_STREAM_KALOS_VS_CHAMPION'
E('Viola', 'PW_KALOS_VIOLA', 'PW_KALOS_VIOLA', KG, 1, 'SCOLIPEDE^SCOLIPITE MASQUERAIN VIVILLON VOLCARONA SCIZOR GALVANTULA',
  "That determined look in your eyes... I\nhave to get it on film!\\pMy lens is always focused on victory!",
  "You and your Pokémon make such a\nperfect picture!")
E('Grant', 'PW_KALOS_GRANT', 'PW_KALOS_GRANT', KG, 1, 'BARBARACLE^BARBARACITE CARBINK AERODACTYL AURORUS TYRANTRUM GIGALITH',
  "There is only one thing I wish for:\nthat by surpassing one another...\\p...we find a way to even greater heights.\nThis is the highest wall yet!",
  "You are a wall I'm unable to surmount!")
E('Korrina', 'PW_KALOS_KORRINA_REMATCH', 'PW_KALOS_KORRINA', KG, 1, 'LUCARIO^LUCARIONITE MIENSHAO MACHAMP HAWLUCHA PANGORO FALINKS',
  "Lady Korrina, here to battle!\\pTime for Lucario and me to show the\nworld what Mega Evolution can do!",
  "Oh wow! You had such awesome moves!")
E('Ramos', 'PW_KALOS_RAMOS', 'PW_KALOS_RAMOS', KG, 1, 'VICTREEBEL^VICTREEBELITE JUMPLUFF BRELOOM CHESNAUGHT GOGOAT TREVENANT',
  "Eh? So it's you again, sprout. This\ngrand garden suits ye.\\pLet's have a tussle and see what's\ngrown!",
  "Yeh believe in yer Pokémon. And they\nbelieve in yeh, too.")
E('Clemont', 'PW_KALOS_CLEMONT', 'PW_KALOS_CLEMONT', KG, 1, 'EELEKTROSS^EELEKTROSSITE EMOLGA MAGNEZONE GALVANTULA HELIOLISK LUXRAY',
  "I calculated the bracket seventeen\ntimes. You were in my way every time!\\pBonnie's cheering for me, so I can't\nlose!",
  "Your passion for battle inspires me!")
E('Valerie', 'PW_KALOS_VALERIE', 'PW_KALOS_VALERIE', KG, 1, 'MAWILE^MAWILITE MR_MIME AROMATISSE CLEFABLE SYLVEON FLORGES',
  "Oh, if only I could wear the shape of a\nPokémon on such a stage...\\pCome. Let us flutter and dance!",
  "I hope the sun is shining tomorrow.\nThat would be reason enough to smile.")
E('Olympia', 'PW_KALOS_OLYMPIA', 'PW_KALOS_OLYMPIA', KG, 1, 'MEOWSTIC_F^MEOWSTICITE SIGILYPH SLOWKING GOTHITELLE MALAMAR ESPURR',
  "A ritual to decide your fate and the\nworld's. The battle begins!\\pThe stars have already seen its end.",
  "Create your own path. Let nothing get in\nyour way. Your fate, your future.")
E('Wulfric', 'PW_KALOS_WULFRIC', 'PW_KALOS_WULFRIC', KG, 1, 'ABOMASNOW^ABOMASITE CRYOGONAL WEAVILE FROSLASS AVALUGG AURORUS',
  "You know what? We all talk big about\nwhat you learn from battling.\\pBut really, I just do it 'cause it's fun.\nWho cares about the rest? Let's go!",
  "Outstanding! I'm tough as an iceberg,\nbut you smashed me through and through!")
E('Malva', 'PW_KALOS_MALVA', 'PW_KALOS_MALVA', KF, 2, 'PYROAR^PYROARITE HOUNDOOM TORKOAL CHANDELURE TALONFLAME NINETALES',
  "The cameras follow me wherever I go, and\ntoday I'm the one being reported on.\\pI still haven't forgiven you, you know.\nBurn.",
  "What news... So a new breeze is blowing.")
E('Siebold', 'PW_KALOS_SIEBOLD', 'PW_KALOS_SIEBOLD', KF, 2, 'STARMIE^STARMINITE KINGDRA CLAWITZER GYARADOS BARBARACLE BLASTOISE',
  "Is a battle that vanishes when it ends\nstill art? I say it is.\\pI shall prove it, before the whole world.",
  "I shall store my memory of you, and this\nbattle, forever in my heart.")
E('Wikstrom', 'PW_KALOS_WIKSTROM', 'PW_KALOS_WIKSTROM', KF, 2, 'SKARMORY^SKARMORITE KLEFKI PROBOPASS SCIZOR AEGISLASH BISHARP',
  "Well met, young challenger! Verily am I\nthe famed blade of hardened steel!\\pLet the battle to prove our mettle begin!\nEn garde!",
  "Glorious! The trust that you share with\nyour honorable Pokémon surpasses mine!")
E('Drasna', 'PW_KALOS_DRASNA', 'PW_KALOS_DRASNA', KF, 2, 'DRAGALGE^DRAGALGITE DRUDDIGON ALTARIA NOIVERN GOODRA HAXORUS',
  "You must be a strong Trainer. Yes, quite\nstrong indeed, to be up here.\\pOh, how lovely! I hope you don't mind if\nI go all out?",
  "Oh, dear me. That sure was a quick\nbattle... I do hope you'll have another!")
E('Diantha', 'PW_KALOS_DIANTHA', 'PW_KALOS_DIANTHA', KC, 3, 'GARDEVOIR^GARDEVOIRITE HAWLUCHA TYRANTRUM AURORUS GOURGEIST_SUPER GOODRA',
  "Of every stage I've stood on, I believe\nthis is my favorite.\\pLet us give them a scene that no one\nhere will forget.",
  "Witnessing the noble spirits of you and\nyour Pokémon... I'm moved.")
E('Calem', 'PW_KALOS_CHAMP', 'PW_KALOS_CALEM_NPC', KC, 3, 'GRENINJA^GRENINJITE MEOWSTIC_M ALTARIA ABSOL JOLTEON TALONFLAME',
  "I've wanted to see how I'd do against the\nwhole world.\\pAnd against you. No regrets, all right?",
  "You really are something else.\nCongratulations.", who='CALEM')
E('Serena', 'PW_KALOS_CHAMP_ALT', 'PW_KALOS_SERENA_NPC', KC, 3, 'DELPHOX^DELPHOXITE MEOWSTIC_F ALTARIA ABSOL VAPOREON PYROAR',
  "I've wanted to see how I'd do against the\nwhole world.\\pAnd against you. No regrets, all right?",
  "You really are something else.\nCongratulations.", who='SERENA', female=True)

# X and Y's own theme for the Chatelaines isn't in the game: Kalos's Elite Four theme plays
CH = dict(cls='TRAINER_CLASS_PW_CHATELAINE', female=True)
E('Nita', None, 'PW_MAISON_NITA', KF, 2, 'LANDORUS^TERA:GROUND THUNDURUS TORNADUS HYDREIGON GYARADOS AEGISLASH',
  "The Battle Maison's Nita has arrived!\nMy sisters said I should behave myself.\\pToo bad for you, I only do that after I\nwin!",
  "Whaaat?! No fair!\nOne more time!", pic='TRAINER_PIC_PW_MAISON_NITA', **CH)
E('Evelyn', None, 'PW_MAISON_EVELYN', KF, 2, 'LATIAS^LATIASITE LATIOS ENTEI RAIKOU SUICUNE TOGEKISS',
  "I usually battle with two Pokémon side\nby side. Today it's one at a time.\\pBut my sisters are watching over me. I\nwon't disappoint them!",
  "Oh... Sisters, I'm sorry.\nIt was a lovely battle, though.", pic='TRAINER_PIC_PW_MAISON_EVELYN', **CH)
E('Dana', None, 'PW_MAISON_DANA', KF, 2, 'TERRAKION^ROCKIUM_Z COBALION VIRIZION KELDEO METAGROSS SALAMENCE',
  "So you made it to me. Good.\nI was hoping for a proper opponent.\\pThe Battle Maison's Dana will show you\nhow it's done!",
  "Hmph! I'll give you that one.\nYou earned it.", pic='TRAINER_PIC_PW_MAISON_DANA', **CH)
E('Morgan', None, 'PW_MAISON_MORGAN', KF, 2, 'ZAPDOS^DMAX ARTICUNO MOLTRES CRESSELIA GARCHOMP VOLCARONA',
  "As the eldest of the Battle Maison's\nsisters, I bid you welcome.\\pLet us make this a battle of elegance\nfrom the first move to the last.",
  "Exquisite. You would be welcome at our\nMaison any time.", pic='TRAINER_PIC_PW_MAISON_MORGAN', **CH)

# ---------------------------------------------------------------- Alola
A, AK, AE = 'MUS_STREAM_ALOLA_VS_TRAINER', 'MUS_STREAM_ALOLA_VS_KAHUNA', 'MUS_STREAM_ALOLA_VS_ELITE_FOUR'
E('Ilima', 'PW_ALOLA_ILIMA', 'PW_ALOLA_ILIMA', A, 1, 'GUMSHOOS^NORMALIUM_Z SMEARGLE KOMALA TOUCANNON BEWEAR ORANGURU',
  "What a pleasure, to share such a stage\nwith you.\\pPlease, show me how your Pokémon shine!",
  "Superb! I could ask for no finer battle.")
E('Lana', 'PW_ALOLA_LANA', 'PW_ALOLA_LANA', A, 1, 'ARAQUANID^WATERIUM_Z LANTURN CLOYSTER LAPRAS PRIMARINA GOLISOPOD',
  "I once reeled in a tournament even\nbigger than this one...\\pThat was a joke. This battle isn't.",
  "You got away from me.\nWhat a big one...")
E('Kiawe', 'PW_ALOLA_KIAWE', 'PW_ALOLA_KIAWE', A, 1, 'MAROWAK_ALOLA^FIRIUM_Z ARCANINE TALONFLAME SALAZZLE TURTONATOR INCINEROAR',
  "I carry the dance of my ancestors with\nme, even this far from the volcano!\\pFeel the heat of it!",
  "Your fire burned brighter than mine!")
E('Mallow', 'PW_ALOLA_MALLOW', 'PW_ALOLA_MALLOW', A, 1, 'TSAREENA^GRASSIUM_Z SHIINOTIC LURANTIS GOGOAT DECIDUEYE COMFEY',
  "I packed enough lunch for everybody in\nthe waiting room!\\pBut first, let's cook up a great battle!",
  "Mmm! That battle had the perfect spice!")
E('Sophocles', 'PW_ALOLA_SOPHOCLES', 'PW_ALOLA_SOPHOCLES', A, 1, 'VIKAVOLT^ELECTRIUM_Z TOGEDEMARU GOLEM_ALOLA MAGNEZONE ELECTIVIRE RAICHU_ALOLA',
  "S-so many people... My hands won't stop\nshaking.\\pB-but my Pokémon are fully charged! We\ncan do this!",
  "Ohhh... We blew a fuse!")
E('Mina', 'PW_ALOLA_MINA', 'PW_ALOLA_MINA', A, 1, 'RIBOMBEE^FAIRIUM_Z KLEFKI GRANBULL WIGGLYTUFF MIMIKYU TAPU_FINI',
  "Huh? Oh, it's my turn. I was painting\nthe crowd.\\pGo on, then. Give me something worth\nputting on canvas.",
  "Whoa. I need to draw that before I\nforget it.")
E('Hala', 'PW_ALOLA_HALA', 'PW_ALOLA_HALA', AK, 2, 'CRABOMINABLE^FIGHTINIUM_Z HARIYAMA POLIWRATH BEWEAR ANNIHILAPE PASSIMIAN',
  "The islands have sent this old Kahuna to\nsee what the world is made of!\\pCome! Let us give the crowd a true\nbattle!",
  "Hoh! What a fine Trainer you have\nbecome!")
E('Olivia', 'PW_ALOLA_OLIVIA_E4', 'PW_ALOLA_OLIVIA', AE, 2, 'LYCANROC_MIDNIGHT^LYCANIUM_Z RELICANTH CARBINK GOLEM_ALOLA PROBOPASS AERODACTYL',
  "A hard heart makes for a hard battle.\nMine's softer than I let on.\\pBut my Rock types aren't! Here I come!",
  "You shine brighter than any gem in my\nshop.")
E('Nanu', 'PW_ALOLA_NANU', 'PW_ALOLA_NANU', AK, 2, 'PERSIAN_ALOLA^DARKINIUM_Z SABLEYE KROOKODILE HONCHKROW ABSOL MUK_ALOLA',
  "They dragged me all the way out here for\nthis. What a pain.\\p...Well, I'm up here. Might as well do it\nright.",
  "Hmph. Guess I can go home now.\nGood for you, kid.")
E('Hapu', 'PW_ALOLA_HAPU', 'PW_ALOLA_HAPU', AK, 2, 'MUDSDALE^GROUNDIUM_Z GOLURK GASTRODON FLYGON DUGTRIO_ALOLA PALOSSAND',
  "Mudsdale and I walked into this ring\ntogether, and so we shall leave it.\\pFace me with all you have!",
  "I see! You have not let up for a\nmoment, have you?")
E('Acerola', 'PW_ALOLA_ACEROLA_E4', 'PW_ALOLA_ACEROLA', AE, 2, 'SABLEYE^SABLENITE DRIFBLIM DHELMISE FROSLASS PALOSSAND MIMIKYU',
  "Ta-da! Acerola of the old royal family,\nat your service!\\pMy Ghost Pokémon really wanted to meet\nyou!",
  "I'm... whoa, I'm speechless!")
E('Molayne', 'PW_ALOLA_MOLAYNE', 'PW_ALOLA_MOLAYNE', AE, 2, 'METAGROSS^METAGROSSITE KLEFKI BISHARP MAGNEZONE DUGTRIO_ALOLA AEGISLASH',
  "Kukui told me to loosen up and enjoy it.\nEasy for him to say!\\pAll right. Let's make it a good one.",
  "Ha! I had a lot of fun. I mean it.")
E('Kahili', 'PW_ALOLA_KAHILI', 'PW_ALOLA_KAHILI', AE, 2, 'TOUCANNON^FLYINIUM_Z SKARMORY CROBAT ORICORIO_BAILE MANDIBUZZ ALTARIA',
  "I've won tournaments on courses all over\nthe world. The pressure doesn't scare me.\\pLet's see how you handle it!",
  "Well played. Every stroke of it.")
E('Kukui', 'PW_ALOLA_KUKUI_POPPLIO', 'PW_ALOLA_KUKUI', 'MUS_STREAM_ALOLA_VS_KUKUI', 3, 'INCINEROAR^INCINIUM_Z LYCANROC_MIDDAY NINETALES_ALOLA AERODACTYL MAGNEZONE SNORLAX',
  "Woo! Every move there is, all in one\nplace! I'm in heaven, yeah!\\pLet's see if yours hit as hard as Alola's!",
  "Oh yeah! What a battle! Every move of it\nwas a dream!", cls=CHAMPION)

# ---------------------------------------------------------------- Galar
G = 'MUS_STREAM_SWSH_VS_GYM_LEADER'
W = 'SWSH_'
E('Milo', 'SWSH_304', W + 'BROCK', G, 1, 'FLAPPLE^DMAX ELDEGOSS LUDICOLO BELLOSSOM CHERRIM SHIFTRY',
  "Blimey, what a crowd! Reminds me of my\nflock on a busy day.\\pThis is sure to be a challenging battle!\nWe'll stand firm together!",
  "The power of Grass has wilted...\nWhat an incredible battler!")
E('Nessa', 'SWSH_307', W + 'MISTY', G, 1, 'DREDNAW^DMAX SEAKING BARRASKEWDA GYARADOS SEISMITOAD CARRACOSTA',
  "I've walked plenty of runways, but this\nis where I shine brightest.\\pMy Pokémon and I will wash you away!",
  "You're a fantastic Trainer. I'm left\nspeechless.")
E('Kabu', 'SWSH_308', W + 'LT_SURGE', G, 1, 'CENTISKORCH^DMAX MAROWAK_ALOLA NINETALES INFERNAPE MAGMORTAR ARCANINE',
  "I have lost, and I have risen again.\nThat is how I came to stand here.\\pLet us both burn with all we have!",
  "Great Pokémon and a great Trainer!\nOf course you would win!")
E('Bea', 'SWSH_311', W + 'BRUNO', G, 1, 'MACHAMP^DMAX SIRFETCHD PANGORO LUCARIO BLAZIKEN PASSIMIAN',
  "My spirit does not waver, whoever is\nwatching.\\pLet's see whether yours does.",
  "Your spirit didn't break.\nMine was the one that did.")
E('Allister', 'SWSH_310', W + 'ERIKA', G, 1, 'GENGAR^DMAX DUSKNOIR RUNERIGUS POLTEAGEIST CURSOLA SPIRITOMB',
  "...There are... a lot of people. But...\nmy friends are here too.\\p...You can't see all of them. Um...\nh-here I come.",
  "...Nngh. My mask almost came off...")
E('Opal', 'SWSH_418', W + 'KOGA', G, 2, 'ALCREMIE^DMAX WEEZING_GALAR MAWILE TOGEKISS SYLVEON HATTERENE',
  "Well now, a stage like this could do with\na bit more pink.\\pLet's have a look at you, dear. How much\npink have you got?",
  "You've the right sort of pink, my dear.\nJust the right sort.")
E('Bede', 'SWSH_312', W + 'RS_BRENDAN', 'MUS_STREAM_SWSH_VS_BEDE', 2, 'HATTERENE^DMAX RAPIDASH_GALAR MAWILE GARDEVOIR FLORGES SYLVEON',
  "Of all the people I could have drawn...\nNaturally, it's you.\\pVery well. Let the world see which of us\nis truly elite!",
  "Hmph! I'll concede this one.\nJust this one.")
E('Gordie', 'SWSH_339', W + 'GIOVANNI', G, 1, 'COALOSSAL^DMAX SHUCKLE STONJOURNER GIGALITH TYRANTRUM RHYPERIOR',
  "Every eye in the place is on me, and I\nwouldn't have it any other way!\\pLet's rock this stadium!",
  "Ugh! I'm crushed!\nYou're the real star of the show.")
E('Melony', 'SWSH_336', W + 'SABRINA', G, 1, 'LAPRAS^DMAX DARMANITAN_GALAR EISCUE MR_RIME BEARTIC ABOMASNOW',
  "My boy's in this tournament too, you\nknow. I'm not going easy on him either!\\pNow let's see you stand up to the cold!",
  "Goodness me, you've thawed me right out!")
E('Piers', 'SWSH_337', W + 'AGATHA', 'MUS_STREAM_SWSH_VS_PIERS', 2, 'OBSTAGOON^TERA:DARK MALAMAR SCRAFTY ABSOL DRAPION TREVENANT',
  "Biggest gig I've ever played, this.\nNo Dynamax, mind. Never needed it.\\pSpikemuth's own Piers! Get ready for a\nmosh pit with me and my party!",
  "Me an' my team gave it our best. Let's\nmeet up again for a battle some time.")
E('Marnie', 'SWSH_344', W + 'RS_MAY', 'MUS_STREAM_SWSH_VS_MARNIE', 2, 'GRIMMSNARL^DMAX MORPEKO TOXICROAK SCRAFTY LIEPARD TOXTRICITY',
  "All of Spikemuth's up there cheerin'.\nCan you hear 'em?\\pI can't let 'em down. Not even for you.",
  "...You're well strong, you are.\nI'm glad it was you.")
E('Raihan', 'SWSH_338', W + 'BLAINE', G, 2, 'DURALUDON^DMAX TURTONATOR FLYGON NOIVERN HAXORUS KOMMO_O',
  "Hold it, hold it... One for the fans.\nThere! Got us both in.\\pRight! Leon's waiting at the top, so I'm\ngoing through you!",
  "I've lost. But I still look good, so I\nsuppose I'll snap one more.")
E('Leon', 'SWSH_738', W + 'PROF_OAK', 'MUS_STREAM_SWSH_VS_CHAMPION', 3, 'CHARIZARD^DMAX AEGISLASH DRAGAPULT HAXORUS RHYPERIOR RILLABOOM',
  "This is it! This is exactly what I\ndreamed of when I thought all this up!\\pEvery Trainer here, pushing each other\nhigher! Now, let's have a champion time!",
  "Thank you for the greatest battle\nI've ever had!", cls=CHAMPION)
E('Mustard', 'SWSH_342', W + 'MAN', 'MUS_STREAM_SWSH_VS_MUSTARD_FINAL', 3, 'URSHIFU_RAPID_STRIKE^DMAX KOMMO_O LUXRAY CORVIKNIGHT LYCANROC_MIDDAY TREVENANT',
  "Woo-hoo! Hiya, champ! Fancy meeting\nyou all the way up here.\\p...Now then. No more messing about. Show\nme everything you've got.",
  "Ahh, that took me right back!\nYou're a wonder, you are.")
E('Peony', 'SWSH_343', W + 'BIKER', 'MUS_STREAM_SWSH_VS_PEONY', 2, 'COPPERAJAH^DMAX AGGRON PERRSERKER BRONZONG SCIZOR MELMETAL',
  "Aye, aye! It's the old Steel Leader\nhimself, back in the ring!\\pMy girl's watchin', so I can't go easy!\nCharge!",
  "Bwahaha! Flattened! Brilliant, that was!")
E('Klara', 'SWSH_340', W + 'OLD_MAN_LYING_DOWN', 'MUS_STREAM_SWSH_VS_KLARA', 1, 'SLOWBRO_GALAR^DMAX DRAPION TOXAPEX WEEZING_GALAR SCOLIPEDE DRAGALGE',
  "Eee! Look at all my future fans! They're\ngonna adore me!\\pYou'll be a sweetie and lose, won't you?\nOr else.",
  "Argh! In front of EVERYONE?!")
E('Avery', 'SWSH_341', W + 'OLD_MAN_2', 'MUS_STREAM_SWSH_VS_AVERY', 1, 'SLOWBRO_GALAR^DMAX RAPIDASH_GALAR WOBBUFFET ALAKAZAM XATU ESPEON',
  "At last, a venue that befits my\nelegance.\\pDo try to keep up. I'd hate for the\naudience to be bored.",
  "How... how dreadfully inelegant of me.")

# ---------------------------------------------------------------- Paldea
P, PE = 'MUS_STREAM_PALDEA_VS_GYM_LEADER', 'MUS_STREAM_PALDEA_VS_ELITE_FOUR'
D = 'PW_PALDEA_'
E('Katy', D + 'KATY', D + 'KATY', P, 1, 'URSARING^TERA:BUG LOKIX SPIDOPS FORRETRESS HERACROSS GALVANTULA',
  "I baked for the whole waiting room this\nmorning. Did you get one?\\pGood! You'll need your strength. Time to\nbattle, sweetie!",
  "Oh, that was a treat from start to\nfinish!")
E('Brassius', D + 'BRASSIUS', D + 'BRASSIUS', P, 1, 'SUDOWOODO^TERA:GRASS ARBOLIVA BRELOOM LILLIGANT SCOVILLAIN TSAREENA',
  "A hundred masters upon one stage! It is\nitself a masterpiece!\\pLet us add to it, you and I! Avant-garde!",
  "Ahh, that was avant-garde!")
E('Iono', D + 'IONO', D + 'IONO', P, 1, 'MISMAGIUS^TERA:ELECTRIC KILOWATTREL BELLIBOLT LUXRAY ELECTRODE_HISUI ROTOM',
  "Ello, ello, hola! Ciao and bonjour! It's\nIono, live from the PWT!\\pThe view count's going bonkers! Let's\ngive 'em a show!",
  "Aww, whaaat?! Well, the chat's loving\nyou, at least!")
E('Kofu', D + 'KOFU', D + 'KOFU', P, 1, 'CRABOMINABLE^TERA:WATER VELUZA WUGTRIO CLAWITZER DONDOZO PALAFIN',
  "Ha ha! I didn't forget my wallet this\ntime! I checked twice!\\pNow, let me serve you something fresh!",
  "Delicious! Now that's a battle that\nsatisfies!")
E('Larry', D + 'LARRY_E4', D + 'LARRY', PE, 2, 'FLAMIGO^TERA:FLYING STARAPTOR DRIFBLIM TROPIUS TALONFLAME DUDUNSPARCE',
  "Ms. Geeta put my name down. It counts\nas overtime, apparently.\\p...Shall we begin?",
  "I see. Then I can have my lunch early.")
E('Ryme', D + 'RYME', D + 'RYME', P, 1, 'TOXTRICITY^TERA:GHOST BANETTE MIMIKYU HOUNDSTONE SPIRITOMB CERULEDGE',
  "Yo! The whole world came to hear me\nrhyme, and I'm right on time!\\pHit the beat! Make it hot! Show me\neverything you got!",
  "You blew up the spot!\nThat was hot!")
E('Tulip', D + 'TULIP', D + 'TULIP', P, 1, 'FLORGES^TERA:PSYCHIC FARIGIRAF GARDEVOIR ESPATHRA GALLADE HATTERENE',
  "Under lights like these, every flaw\nshows.\\pFortunately, I haven't any. Shall we?",
  "How beautifully you battle. I'd love to\ndo your makeup.")
E('Grusha', D + 'GRUSHA', D + 'GRUSHA', P, 1, 'ALTARIA^TERA:ICE FROSMOTH BEARTIC CETITAN WEAVILE GLACEON',
  "I used to dream of a world stage like\nthis. A different sport, though.\\p...Try not to slip. The ice won't care\nthat you came this far.",
  "...Cold. But I'm not upset.\nThat's strange.")
E('Rika', D + 'RIKA', D + 'RIKA', PE, 2, 'CLODSIRE^TERA:GROUND DONPHAN HIPPOWDON CAMERUPT TOEDSCRUEL GASTRODON',
  "Well, hey there! No interview today, I\npromise.\\pJust you, me, and my Pokémon. Ready?",
  "Whew! You passed, and then some!")
E('Poppy', D + 'POPPY', D + 'POPPY', PE, 2, 'TINKATON^TERA:STEEL MAGNEZONE COPPERAJAH CORVIKNIGHT BRONZONG ORTHWORM',
  "Hi! I'm Poppy! I got to stay up past\nbedtime for this!\\pI'm very strong, so you better watch out!",
  "Awww! You beat Poppy!\nYou're super-duper strong!")
E('Hassel', D + 'HASSEL', D + 'HASSEL', PE, 2, 'BAXCALIBUR^TERA:DRAGON NOIVERN DRAGALGE DRAGONITE HAXORUS FLAPPLE',
  "Forgive me. So many fine Trainers in one\nplace... I was already in tears.\\pAhem! Come! Let my dragons teach you a\nlesson in passion!",
  "Waaah! Magnificent!\nSimply magnificent!")
E('Geeta', D + 'GEETA', D + 'GEETA', 'MUS_STREAM_PALDEA_VS_GEETA', 3, 'KINGAMBIT^TERA:DARK SALAMENCE GALLADE DONDOZO AVALUGG ESPATHRA',
  "I had hoped the bracket would bring us\ntogether.\\pAs La Primera, I ask you: show me how\nmuch you have grown.",
  "Splendid. Absolutely splendid.")
E('Nemona', D + 'NEMONA_2A', D + 'NEMONA', 'MUS_STREAM_PALDEA_VS_NEMONA', 3, 'PAWMOT^TERA:ELECTRIC LYCANROC_MIDDAY GOODRA DUDUNSPARCE ORTHWORM SKELEDIRGE',
  "It's you! It's really you! I've been\nhoping for this all day!\\pA battle with you in front of the whole\nworld? Best! Day! EVER!",
  "That was SO good! Can we go again?\nRight after this?")
E('Kieran', 'PW_KIERAN_4', 'PW_SIDE_KIERAN', 'MUS_STREAM_PALDEA_VS_KIERAN_CHAMPION', 3, 'HYDRAPPLE^TERA:FIGHTING SINISTCHA INCINEROAR KINGAMBIT DRAGONITE POLITOED',
  "I was the Champion at Blueberry once.\nI didn't like who I was then.\\pThis time, I just want to battle you for\nreal.",
  "Wowzers... You're still so far ahead.\nBut that was fun!")
