@ Pokémon World: key items that had no way to be got (the owner's placements, Dec 2026). The people are placed
@ by tools/pokemon_world/story_world.py.

@ ---------------------------------------------------------------- the Rotom Catalog
@ a bored employee beside each place Rotom changes its form by hand (Eterna's Rotom room, Shopping Mall Nine's
@ storeroom in both Unovas) sells it, dearly
PW_KeyItems_EventScript_RotomCatalog::
	lock
	faceplayer
	checkitem ITEM_ROTOM_CATALOG
	goto_if_eq VAR_RESULT, TRUE, PW_KeyItems_EventScript_RotomCatalogHave
	msgbox PW_KeyItems_Text_RotomCatalogOffer, MSGBOX_DEFAULT
	showmoneybox 0, 0
	msgbox PW_KeyItems_Text_RotomCatalogPrice, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PW_KeyItems_EventScript_RotomCatalogNo
	checkmoney 100000
	goto_if_eq VAR_RESULT, FALSE, PW_KeyItems_EventScript_RotomCatalogPoor
	removemoney 100000
	updatemoneybox
	playse SE_SHOP
	waitse
	hidemoneybox
	giveitem ITEM_ROTOM_CATALOG
	msgbox PW_KeyItems_Text_RotomCatalogSold, MSGBOX_DEFAULT
	release
	end

PW_KeyItems_EventScript_RotomCatalogNo:
	hidemoneybox
	msgbox PW_KeyItems_Text_RotomCatalogNo, MSGBOX_DEFAULT
	release
	end

PW_KeyItems_EventScript_RotomCatalogPoor:
	hidemoneybox
	msgbox PW_KeyItems_Text_RotomCatalogPoor, MSGBOX_DEFAULT
	release
	end

PW_KeyItems_EventScript_RotomCatalogHave:
	msgbox PW_KeyItems_Text_RotomCatalogHave, MSGBOX_DEFAULT
	release
	end

PW_KeyItems_Text_RotomCatalogOffer:
	.string "Yaaawn… Nobody ever comes back here.\n"
	.string "Oh! A customer. Huh.\p"
	.string "Trainers keep lugging their Rotom in\n"
	.string "here to hop between appliances.\p"
	.string "I've got a Rotom Catalog. Your Rotom\n"
	.string "can pick an appliance anywhere with it.$"

PW_KeyItems_Text_RotomCatalogPrice:
	.string "It's ¥100,000. Not a penny less.\n"
	.string "Want it?$"

PW_KeyItems_Text_RotomCatalogSold:
	.string "Pleasure doing business.\n"
	.string "Now I can get back to doing nothing.$"

PW_KeyItems_Text_RotomCatalogNo:
	.string "Suit yourself. Yaaawn…$"

PW_KeyItems_Text_RotomCatalogPoor:
	.string "You don't have that much money.\n"
	.string "Figures. Yaaawn…$"

PW_KeyItems_Text_RotomCatalogHave:
	.string "You already bought the catalog.\n"
	.string "Back to my nap…$"

@ ---------------------------------------------------------------- the professors' rewards
@ Talking to a professor (story_world.py WRAPS) checks the Pokédex first: the Exp. Charm for 50 Pokémon caught and
@ the Catching Charm for 100 (any professor), the Pokémon Box Link for their own region's page complete, the
@ Glimmering Charm from Juniper once Terapagos is caught. Galar: Magnolia until the region is cleared, then Sonia.
@ Then the professor's own script. C: PW_ProfessorReward (src/pw_forms.c).
@ VAR_0x8004: the dex page (DEX_MODE_x), VAR_0x8005: PW_PROF_x (0 any, 1 Juniper, 2 Magnolia, 3 Sonia),
@ STR_VAR_1: the professor's name.
PW_KeyItems_EventScript_ProfessorRewards::
	specialvar VAR_RESULT, PW_ProfessorReward
	goto_if_eq VAR_RESULT, 1, PW_KeyItems_EventScript_ProfCatching
	goto_if_eq VAR_RESULT, 2, PW_KeyItems_EventScript_ProfBoxLink
	goto_if_eq VAR_RESULT, 3, PW_KeyItems_EventScript_ProfGlimmering
	goto_if_eq VAR_RESULT, 4, PW_KeyItems_EventScript_ProfExp
	return

PW_KeyItems_EventScript_ProfExp:
	lock
	faceplayer
	msgbox PW_KeyItems_Text_ProfExp, MSGBOX_DEFAULT
	giveitem ITEM_EXP_CHARM
	msgbox PW_KeyItems_Text_ProfExp2, MSGBOX_DEFAULT
	goto PW_KeyItems_EventScript_ProfessorRewards

PW_KeyItems_EventScript_ProfCatching:
	lock
	faceplayer
	msgbox PW_KeyItems_Text_ProfCatching, MSGBOX_DEFAULT
	giveitem ITEM_CATCHING_CHARM
	msgbox PW_KeyItems_Text_ProfCatching2, MSGBOX_DEFAULT
	goto PW_KeyItems_EventScript_ProfessorRewards

PW_KeyItems_EventScript_ProfBoxLink:
	lock
	faceplayer
	msgbox PW_KeyItems_Text_ProfBoxLink, MSGBOX_DEFAULT
	giveitem ITEM_POKEMON_BOX_LINK
	msgbox PW_KeyItems_Text_ProfBoxLink2, MSGBOX_DEFAULT
	goto PW_KeyItems_EventScript_ProfessorRewards

PW_KeyItems_EventScript_ProfGlimmering:
	lock
	faceplayer
	msgbox PW_KeyItems_Text_ProfGlimmering, MSGBOX_DEFAULT
	giveitem ITEM_GLIMMERING_CHARM
	msgbox PW_KeyItems_Text_ProfGlimmering2, MSGBOX_DEFAULT
	goto PW_KeyItems_EventScript_ProfessorRewards

PW_KeyItems_EventScript_ProfOakFr::
	call_if_set FLAG_PWFR_FINISHED, PW_Frontier_EventScript_OakHome   @ Pokémon World: once, after the Frontier story
	setvar VAR_0x8004, 2
	setvar VAR_0x8005, 0
	bufferstring STR_VAR_1, PW_KeyItems_Text_NameOakFr
	call PW_KeyItems_EventScript_ProfessorRewards
	goto PalletTown_ProfessorOaksLab_EventScript_ProfOak

PW_KeyItems_EventScript_ProfOakHg::
	call_if_set FLAG_PWFR_FINISHED, PW_Frontier_EventScript_OakHome   @ Pokémon World: once, after the Frontier story
	setvar VAR_0x8004, 2
	setvar VAR_0x8005, 0
	bufferstring STR_VAR_1, PW_KeyItems_Text_NameOakHg
	call PW_KeyItems_EventScript_ProfessorRewards
	goto PalletTown_Lab_Hns_EventScript_Oak

PW_KeyItems_EventScript_ProfElm::
	setvar VAR_0x8004, 3
	setvar VAR_0x8005, 0
	bufferstring STR_VAR_1, PW_KeyItems_Text_NameElm
	call PW_KeyItems_EventScript_ProfessorRewards
	goto NewBarkTown_Lab_Hns_EventScript_Elm

PW_KeyItems_EventScript_ProfBirch::
	setvar VAR_0x8004, 0
	setvar VAR_0x8005, 0
	bufferstring STR_VAR_1, PW_KeyItems_Text_NameBirch
	call PW_KeyItems_EventScript_ProfessorRewards
	goto LittlerootTown_ProfessorBirchsLab_EventScript_Birch

PW_KeyItems_EventScript_ProfRowan::
	setvar VAR_0x8004, 4
	setvar VAR_0x8005, 0
	bufferstring STR_VAR_1, PW_KeyItems_Text_NameRowan
	call PW_KeyItems_EventScript_ProfessorRewards
	goto SandgemLab_EventScript_Rowan

PW_KeyItems_EventScript_ProfJuniperBw::
	setvar VAR_0x8004, 5
	setvar VAR_0x8005, 1
	bufferstring STR_VAR_1, PW_KeyItems_Text_NameJuniperBw
	call PW_KeyItems_EventScript_ProfessorRewards
	goto Unova_NuvemaTown_JunipersLab_EventScript_Npc0

PW_KeyItems_EventScript_ProfJuniperB2::
	setvar VAR_0x8004, 5
	setvar VAR_0x8005, 1
	bufferstring STR_VAR_1, PW_KeyItems_Text_NameJuniperB2
	call PW_KeyItems_EventScript_ProfessorRewards
	goto Unova2_NuvemaTown_Z396_EventScript_Npc1

PW_KeyItems_EventScript_ProfMagnolia::
	setvar VAR_0x8004, 6
	setvar VAR_0x8005, 2
	bufferstring STR_VAR_1, PW_KeyItems_Text_NameMagnolia
	call PW_KeyItems_EventScript_ProfessorRewards
	goto Swsh_EventScript_8B17291

PW_KeyItems_Text_NameMagnolia:
	.string "Prof. Magnolia$"

PW_KeyItems_EventScript_ProfSonia::
	call PW_Shadow_EventScript_GalarAfterSonia
	setvar VAR_0x8004, 6
	setvar VAR_0x8005, 3
	bufferstring STR_VAR_1, PW_KeyItems_Text_NameSonia
	call PW_KeyItems_EventScript_ProfessorRewards
	goto Swsh_EventScript_88F5A34

PW_KeyItems_Text_NameSonia:
	.string "Prof. Sonia$"

PW_KeyItems_Text_NameOakFr:
	.string "Prof. Oak$"

PW_KeyItems_Text_NameOakHg:
	.string "Prof. Oak$"

PW_KeyItems_Text_NameElm:
	.string "Prof. Elm$"

PW_KeyItems_Text_NameBirch:
	.string "Prof. Birch$"

PW_KeyItems_Text_NameRowan:
	.string "Prof. Rowan$"

PW_KeyItems_Text_NameJuniperBw:
	.string "Prof. Juniper$"

PW_KeyItems_Text_NameJuniperB2:
	.string "Prof. Juniper$"

PW_KeyItems_Text_ProfCatching:
	.string "{STR_VAR_1}: Oh! May I see your\n"
	.string "Pokédex for a moment?\p"
	.string "…My word! You've registered over\n"
	.string "100 Pokémon!\p"
	.string "A Trainer who catches like that\n"
	.string "deserves this.$"

PW_KeyItems_Text_ProfCatching2:
	.string "{STR_VAR_1}: The Catching Charm makes\n"
	.string "critical captures happen more often!$"

PW_KeyItems_Text_ProfBoxLink:
	.string "{STR_VAR_1}: Wait… this region's page\n"
	.string "of your Pokédex is complete!\p"
	.string "Every Pokémon, caught. That's an\n"
	.string "incredible achievement!\p"
	.string "Please, take this as my thanks.$"

PW_KeyItems_Text_ProfBoxLink2:
	.string "{STR_VAR_1}: With the Pokémon Box Link,\n"
	.string "you can reach your Boxes anywhere!$"

PW_KeyItems_Text_ProfGlimmering:
	.string "{STR_VAR_1}: Your Pokédex has\n"
	.string "Terapagos in it! The Tera Pokémon…\p"
	.string "I've been studying the crystals\n"
	.string "Terastal energy leaves behind.\p"
	.string "This charm formed from them.\n"
	.string "It should be yours.$"

PW_KeyItems_Text_ProfGlimmering2:
	.string "{STR_VAR_1}: The Glimmering Charm\n"
	.string "draws out Tera crystals' shine!$"

PW_KeyItems_Text_ProfExp:
	.string "{STR_VAR_1}: Let me take a look at\n"
	.string "your Pokédex…\p"
	.string "50 Pokémon registered already!\n"
	.string "You and your team are growing fast.\p"
	.string "Here, this should help them grow\n"
	.string "even faster.$"

PW_KeyItems_Text_ProfExp2:
	.string "{STR_VAR_1}: With the Exp. Charm, your\n"
	.string "Pokémon earn more Exp. in battle!$"
