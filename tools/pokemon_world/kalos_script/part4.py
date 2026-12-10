# Pokémon World: the Kalos update - Part 4, the Hyperspace League. Format: see part1.py.

from .beats import N, T, B, Scene

PART = "Part 4 — The Hyperspace League"
INTRO = ("Hyperspace Indigo Plateau. The Kalos Elite Four wait in Will's, Koga's, Bruno's and Karen's rooms at "
         "(6,6), Diantha in Lance's room at (6,8), and {CHAMP} in the Hall of Fame at (5,4). Levels about 70; "
         "Diantha 75; {CHAMP} in the 80s. Like the real League, the four can be taken in order and there's no "
         "leaving once started. {HERO} and Korrina wait in the Plateau's lobby during the Elite Four and walk "
         "in behind the player for Diantha and the Hall of Fame. Clearing it gives the Kalos Champion Ribbon.")

SCENES = [
Scene("The Plateau", "Hyperspace Indigo Plateau, lobby", [
    N("The lobby is empty: no nurse, no clerk. The heal machine still works when examined (it hums and "
      "heals). The four doors' lights are on."),
    T("KalosPlateau_Lobby",
      ("KORRINA", "Malva, Siebold, Wikstrom, Drasna. Lucario can feel all four of them through those doors."),
      N("Korrina drops onto the lobby bench [walk, face down]; Lucario sits at her feet."),
      ("KORRINA", "We'll wait here. The Elite Four's for one Trainer at a time. That's how it's always been."),
      N("{HERO} leans against the wall by the door [walk 1, face player]."),
      ("{HERO}", "...Go on. We'll come when it's the Champion."),
      N("Korrina calls after the player as they reach the first door [player: walk up; face down]."),
      ("KORRINA", "And {PLAYER}? Malva's going to be mean to you. It's not personal. It's just Malva.")),
    T("KalosPlateau_Heal",
      (None, "The healing machine hums to life on its own. Your Pokémon were restored to full health!"),
      (None, "Somebody here wants this to be a fair fight.")),
]),

Scene("Malva", "Hyperspace Indigo Plateau, Will's room (6,6)", [
    N("The room tinted fire-red (NEW per-room tint). Malva stands with her arms folded and her visor down; "
      "she pushes it up as the player arrives. [weather: drought-style heat shimmer, NEW indoor]"),
    T("KalosMalva_Before",
      ("MALVA", "So. Johto's Champion. They made you walk all the way through a dream to get here, did they?"),
      N("Malva walks a slow half-circle round the player, arms folded [walk, slow, round the player]."),
      ("MALVA", "I was reading the evening news in Lumiose when the camera turned into a ring. Live. On air. "
                "Two million people watched me disappear."),
      ("MALVA", "Do you know what they'll say? 'Malva vanishes. Former Team Flare, you know. Probably on the run.'"),
      N("Malva stops with her back to the player [face up]."),
      ("MALVA", "And they'll be right to wonder. I followed a man who wanted to burn the world down and keep "
                "only the beautiful parts. I thought he was a visionary."),
      ("MALVA", "He wanted AZ's old weapon. The one that ended a war three thousand years ago. He nearly fired it."),
      N("She turns her head, only a little [face left]."),
      ("MALVA", "...I heard AZ died. In that hotel. Peacefully, they said."),
      ("MALVA", "Good. Somebody in that story should have got a peaceful ending."),
      N("Malva snaps her visor down [walk in place, fast], turns [face player], and walks back to (6,6)"
        " [walk up 2]."),
      ("MALVA", "Enough. You didn't come to watch me be sorry. You came to battle. Let's burn.")),
    B("KalosMalvaBattle", "TRAINER_PW_KALOS_MALVA", "Elite Four Malva (Fire, Lv. 70)",
      "I'll reduce you to ash, Champion. Then we'll see if you rise.",
      "...Hmph. You don't burn easily.",
      "Fire doesn't choose what it destroys. People do. Remember the difference."),
    T("KalosMalva_After",
      ("MALVA", "When I go back, they'll ask where I went. I'll tell them the truth: somewhere honest."),
      N("Malva walks to the side of the room and faces the wall as if there were a window in it [walk "
        "right 2, face right]."),
      ("MALVA", "That room in Lumiose with the flower on the sill. Team MZ. I've walked past it. I never went in."),
      N("She doesn't turn round."),
      ("MALVA", "...Tell the hero with the Floette that I'm glad it's them carrying it. Don't tell them I "
                "said 'glad'. Go.")),
]),

Scene("Siebold", "Hyperspace Indigo Plateau, Koga's room (6,6)", [
    N("Tinted deep sea blue. Siebold stands at a small table laid for one, with a plate under a cloche. "
      "[FLDEFF_SPARKLE, blue, drifting up like bubbles, looping]"),
    T("KalosSiebold_Before",
      ("SIEBOLD", "Ah. Welcome. Please excuse the table. I was plating a dish at Le Wow when the ring opened "
                  "beneath the counter. I refused to leave the plate behind."),
      N("Siebold lifts the cloche a crack, peers in [walk in place, slow], and lowers it."),
      ("SIEBOLD", "It has gone cold, of course. Everything here is a little cold. Nothing here has a flavour. "
                  "Have you noticed? The air tastes of nothing."),
      ("SIEBOLD", "This place is a recipe with every ingredient listed and nothing in the pot."),
      N("Siebold walks round the table to the player [walk] and breathes in, eyes closed [walk in "
        "place, slow]."),
      ("SIEBOLD", "But you. You taste of something. Salt from the coast, smoke from a tower, the sweetness of a "
                  "long journey nearly over."),
      N("Siebold returns to the table [walk] and straightens the cutlery [walk in place]."),
      ("SIEBOLD", "Let me see how you hold up over heat. Battle is the only real kitchen.")),
    B("KalosSieboldBattle", "TRAINER_PW_KALOS_SIEBOLD", "Elite Four Siebold (Water, Lv. 70)",
      "Allow me to serve you a battle of the finest quality.",
      "Exquisite. Truly. Compliments to the Trainer.",
      "A great dish is never only the chef. It is the farmer, the fisherman, the fire. Battles are the same."),
    T("KalosSiebold_After",
      ("SIEBOLD", "Do you know why I became a chef? Because a meal is gone the moment it's finished. "
                  "You can't keep it. You can only remember it."),
      N("Siebold walks slowly back to the table [walk, slow]."),
      ("SIEBOLD", "Everyone wants to make things that last forever. AZ tried. Three thousand years of lasting. "
                  "I don't think he enjoyed one meal."),
      ("SIEBOLD", "Make things that end beautifully, Champion. That is my only advice."),
      (None, "Siebold lifts the cloche. The plate is empty except for a single white petal."),
      ("SIEBOLD", "...Curious. That wasn't the dish I made.")),
]),

Scene("Wikstrom", "Hyperspace Indigo Plateau, Bruno's room (6,6)", [
    N("Tinted steel grey. Wikstrom stands in full armour, sword planted point-down before him, and scowls "
      "at the door. When the player enters, his visor clangs [ShakeCamera, tiny]."),
    T("KalosWikstrom_Before",
      ("WIKSTROM", "HALT! Who approaches?! ...Ah. A challenger. Of course. Forgive me. A knight must always ask."),
      N("Wikstrom marches down to the player, armour clanking at every step [walk down 3] [ShakeCamera,"
        " tiny, each step]."),
      ("WIKSTROM", "I am Wikstrom! A knight of Kalos's Elite Four! I was mid-oath in my chamber when the floor "
                   "became a ring. I finished the oath on the way down. A knight finishes his oaths."),
      ("WIKSTROM", "Tell me, Champion. In Johto's stories, do your kings keep their promises?"),
      N("Wikstrom turns away [face up] and paces [walk left 2, walk right 2]."),
      ("WIKSTROM", "Kalos had a king once. AZ. Three thousand years ago he swore to protect his people, and "
                   "then he built a weapon that ended a war by ending far too much."),
      ("WIKSTROM", "I have thought about him all my life. A king who broke the oath to keep it. "
                   "I have never decided if he was a villain or a fool."),
      N("He stops pacing, head bowed [walk in place, slow]."),
      ("WIKSTROM", "...Only that he paid, and paid, and paid. Three thousand years of paying."),
      N("Wikstrom wheels round [face down] [jump in place] and marches back to his sword [walk up 3]."),
      ("WIKSTROM", "Now! Draw! A battle is the only honest conversation between strangers!")),
    B("KalosWikstromBattle", "TRAINER_PW_KALOS_WIKSTROM", "Elite Four Wikstrom (Steel, Lv. 70)",
      "En garde! Steel against steel!",
      "...Bested. Fairly. A knight accepts it with a bow.",
      "A blade is only as honourable as the hand that holds it. Yours is steady."),
    T("KalosWikstrom_After",
      ("WIKSTROM", "I have decided, Champion. Watching you."),
      N("Wikstrom plants his sword point-down and kneels before it [walk in place, slow]."),
      ("WIKSTROM", "AZ was not a villain, nor a fool. He was a man who did a terrible thing for love, and then "
                   "spent the rest of time trying to deserve to be forgiven."),
      ("WIKSTROM", "That is the hardest oath of all. The one with no end."),
      N("He rises [jump in place, small] and salutes the player [face player]."),
      ("WIKSTROM", "...I hope someone told him he had kept it. At the end. A knight would want to hear that.")),
]),

Scene("Drasna", "Hyperspace Indigo Plateau, Karen's room (6,6)", [
    N("Tinted dusky purple. Drasna sits on a folding stool with a thermos of tea, wrapped in a shawl, "
      "looking delighted to have company [emote heart]."),
    T("KalosDrasna_Before",
      ("DRASNA", "Oh, dear me, a visitor! Come in, come in. Would you like tea? I brought my thermos. "
                 "I always bring my thermos. You never know when you'll fall through a ring."),
      N("Drasna gets up off her stool [jump in place, small] and toddles over with the thermos [walk "
        "down 2], offering a cup."),
      ("DRASNA", "I was feeding my Noivern on the cliffs above Snowbelle. Noivern spotted the ring first. "
                 "Silly thing flew straight in, and I went after it."),
      N("She turns round once, delighted [face left, up, right, down] [emote heart]."),
      ("DRASNA", "And now here I am, in Johto! At my age! I've always wanted to see Blackthorn. They say there's "
                 "a family there who've raised dragons for a thousand years."),
      ("DRASNA", "Dragons live a very long time, you know. Longer than people. Much longer."),
      N("Drasna walks back to her stool [walk up 2] and sits [face down]."),
      ("DRASNA", "When you raise them, you have to accept that they'll miss you one day. That's the kindest "
                 "thing about dragons and the saddest. They remember for you."),
      N("Drasna hops up again [jump in place] and rolls up her sleeves."),
      ("DRASNA", "Now! Enough of an old woman's chatter. Let's see what you've got, dear!")),
    B("KalosDrasnaBattle", "TRAINER_PW_KALOS_DRASNA", "Elite Four Drasna (Dragon, Lv. 70)",
      "Oh, I do hope you won't hold back! My dragons certainly won't!",
      "Oh, my! My, my! You're simply wonderful, dear!",
      "There's no shame in losing to someone strong. Only in pretending you didn't."),
    T("KalosDrasna_After",
      ("DRASNA", "Do you know what I think about, when I think of that king? Of AZ?"),
      ("DRASNA", "Not the war. Not the weapon. I think about how tired he must have been. Three thousand "
                 "years. Most of us get eighty, and we're worn out by the end."),
      N("Drasna pours a cup from the thermos [walk in place, slow] and raises it to nobody [face up]."),
      ("DRASNA", "When I heard he'd passed, I wasn't sad. I made a pot of tea and said, well done, old thing. "
                 "You can rest now."),
      ("DRASNA", "...Go on, then. Diantha's waiting. She's been waiting the most patiently of all of us. "
                 "Actresses are good at that.")),
]),

Scene("Diantha", "Hyperspace Indigo Plateau, Lance's room (6,8)", [
    N("{HERO} and Korrina come in behind the player [FLDEFF_OW_ENCOUNTER_SPAWN_ANIM] and stop at the door. "
      "The room is pale gold. Diantha stands centre-stage, as if under a spotlight "
      "[FLDEFF_RAYQUAZA_SPOTLIGHT, recoloured soft gold], Gardevoir at her side."),
    T("KalosDiantha_Before",
      ("DIANTHA", "Welcome. You found your way through a whole world made of memories to reach this room. "
                  "That's quite an entrance."),
      N("Diantha steps out of the light and walks down to the player [walk down 2]; Gardevoir follows a"
        " step behind."),
      ("DIANTHA", "I was on a film set in Lumiose. A death scene, of all things. I'd just said my final line "
                  "when the floor opened. The director must be furious. Or delighted."),
      ("DIANTHA", "When I arrived, the others were already in their rooms. Nobody told us to wait for you. "
                  "We simply knew. Like knowing where to stand when the curtain rises."),
      N("Diantha looks past the player to the door [face]; {HERO} and Korrina come forward [walk 2]."),
      ("DIANTHA", "{HERO}. Korrina. It's good to see you both. You look tired, {HERO}."),
      ("{HERO}", "...It's been a long night."),
      ("DIANTHA", "It has been a long few years, I think. For all of us in Kalos."),
      N("Diantha walks back into the light [walk up 2] and turns [face down]."),
      ("DIANTHA", "On screen, I play queens, and thieves, and women who save the world. People sometimes ask "
                  "which one is really me."),
      ("DIANTHA", "None of them. The real me is the one standing here, with Gardevoir, about to battle someone "
                  "she's only just met, for the joy of it."),
      N("Gardevoir steps up beside her [walk 1]; Diantha bows [walk in place, slow]."),
      ("DIANTHA", "{PLAYER}. Shall we? No script. No second takes.")),
    B("KalosDianthaBattle", "TRAINER_PW_KALOS_DIANTHA", "Kalos Champion Diantha (Lv. 75)",
      "Gardevoir and I have been looking forward to this. Let's give them a performance to remember!",
      "...Bravo. Truly, bravo.",
      "The best performances are the ones where you forget you're performing."),
    T("KalosDiantha_After",
      ("DIANTHA", "Ah... That was wonderful. I haven't felt that free in a long time."),
      N("Diantha turns to the door at the back [face up]; it opens [door animation]."),
      ("DIANTHA", "Through that door is the Hall of Fame. Someone's waiting for you there. Someone who's waited "
                  "a very long time to ask one question."),
      ("DIANTHA", "{HERO}, I think the question is for you."),
      N("{HERO} walks up beside the player [walk]."),
      ("{HERO}", "...Olympia said."),
      N("Diantha steps aside to clear the way [walk right 1, face left]."),
      ("DIANTHA", "Then let's not keep them waiting.")),
]),

Scene("The Hall of Fame", "Hyperspace Indigo Plateau, Hall of Fame (5,4)", [
    N("The Hall of Fame's monitor is dark. {CHAMP} stands in front of it, back to the door, in X and Y's "
      "Champion look. {HERO} and Korrina follow the player in. Floette, on {HERO}'s shoulder, goes very "
      "still [emote !]. [music: the room's music stops]"),
    T("KalosChamp_Before",
      ("{CHAMP}", "Diantha said a Trainer from Johto was coming. That everybody else had lost."),
      ("{CHAMP}", "I'm {CHAMP}. Kalos's Champion. For now, anyway."),
      N("Staging for the next line: [face down], then [emote !!] as {CHAMP} sees Floette."),
      (None, "{CHAMP} turns around and sees Floette."),
      ("{CHAMP}", "..."),
      N("{CHAMP} takes one step forward without seeming to mean to [walk 1, slow]."),
      ("{CHAMP}", "...That's AZ's Floette."),
      ("{HERO}", "Yes."),
      N("{CHAMP} walks slowly past the player to the dark monitor [walk, slow] and looks at its screen "
        "[face up]."),
      ("{CHAMP}", "I battled him. Years ago. When I was barely more than a kid. An enormous old man, in Lumiose, "
                  "on the day of my Champion's parade, asking me to show him what a Trainer and Pokémon could be."),
      ("{CHAMP}", "And when it was over... Floette came back. Out of nowhere. I watched them find each other "
                  "after three thousand years. I've never forgotten his face."),
      N("{CHAMP} turns back round [face down]."),
      ("{CHAMP}", "I heard he died. In Lumiose. I never went to see him. I always thought there'd be time."),
      N("{CHAMP} walks to {HERO} [walk 2, slow]."),
      ("{CHAMP}", "...{HERO}. Were you there?"),
      ("{HERO}", "I was."),
      ("{CHAMP}", "Was he happy? At the end?")),
    N("Long pause. Floette lifts off {HERO}'s shoulder and floats to {CHAMP}; it circles {CHAMP} once, slowly "
      "[FLDEFF_SPARKLE x3], then returns to {HERO}."),
    T("KalosChamp_Answer",
      ("{HERO}", "He said thank you to everybody. By name. Then he sat with Floette in the lobby."),
      ("{HERO}", "He was smiling. Floette was in his lap."),
      ("{HERO}", "I think the last thing he saw was a flower."),
      ("{CHAMP}", "..."),
      ("{CHAMP}", "Thank you."),
      N("{CHAMP} turns away for a moment [face up]. Korrina scrubs at her eyes [walk in place, fast]; "
        "Lucario politely faces the wall [face left]."),
      ("KORRINA", "...Okay. I'm not crying. Lucario's crying. That's Lucario."),
      N("{CHAMP} turns back [face down], laughing at themself, and walks back to the monitor [walk]."),
      ("{CHAMP}", "Ha. Sorry. That's not how a Champion's meant to greet a challenger."),
      ("{CHAMP}", "{PLAYER}. You walked through a dream of your own region and beat the best that Kalos has. "
                  "I don't know what Hoopa wants, but I know what I want."),
      N("{CHAMP} reaches for a Poké Ball [walk in place] [FLDEFF_POKEBALL_TRAIL]."),
      ("{CHAMP}", "I want to see what you've become. The way AZ wanted to see what I had. Let's do this right.")),
    B("KalosChampBattle", "TRAINER_PW_KALOS_CHAMP", "Kalos Champion {CHAMP} (Lv. 80s)",
      "Show me everything. I'll show you everything back.",
      "...That's it. That's what he meant.",
      "A Trainer and Pokémon, all the way. That's all it ever was."),
    T("KalosChamp_After",
      ("{CHAMP}", "AZ asked me once what a Trainer and their Pokémon could be together. I didn't have an answer "
                  "then. I just battled."),
      N("{CHAMP} walks to the player [walk 2] and holds out a hand; they shake [walk in place, both]."),
      ("{CHAMP}", "I think you just answered him. For both of us."),
      N("{CHAMP} turns to the monitor and beckons [face up]; everyone walks over to the machine [walk, "
        "all]."),
      ("{CHAMP}", "Come on. The Hall of Fame's waiting. Even in a dream, it should have your name in it.")),
    N("The Hall of Fame monitor turns on with a flash [FLDEFF_HALL_OF_FAME_RECORD] and the usual Hall of Fame "
      "sequence plays, but with the hyperspace tint and a Kalos music cue. The Kalos Champion Ribbon is given "
      "to the party. Then the monitor goes white [flash white]."),
    T("KalosChamp_Ribbon",
      (None, "{PLAYER}'s Pokémon received the KALOS CHAMPION RIBBON!")),
]),

Scene("The way back", "Hyperspace Hall of Fame, then GoldenrodCity_Hns 33,24", [
    N("The air in the Hall ripples [ShakeCamera, slow]. A ring opens in the middle of the room (NEW ring "
      "sprite), showing Goldenrod's crossroads at dawn, in real colour. Hoopa's laugh echoes [cry: Hoopa], "
      "pleased."),
    T("KalosBack_Ring",
      N("Everyone turns to the ring [face, all]."),
      ("{CHAMP}", "There's our door home. I suppose the show's over."),
      N("{CHAMP} walks a slow circle round the ring, admiring it [walk, slow, round the ring]."),
      ("{CHAMP}", "The others will find theirs. Viola will want a photo of hers. Wikstrom will want to salute "
                  "his."),
      N("Korrina skates over to {CHAMP} [walk, fast]."),
      ("KORRINA", "{CHAMP}, are you coming to Goldenrod?"),
      ("{CHAMP}", "Not today. I've got someone in Lumiose I should've visited a long time ago. "
                  "A hotel lobby, and a flower on a windowsill."),
      N("{CHAMP} walks to {HERO} [walk] and gives Floette a small bow [walk in place, slow]; Floette "
        "bobs back [jump in place]."),
      ("{CHAMP}", "{HERO}. Take care of Floette. Or let Floette take care of you. I think that's how it works.")),
    N("{CHAMP} steps into a second, smaller ring that opens beside them and is gone [FLDEFF_SPARKLE]. The "
      "player, {HERO} and Korrina step through the big one: [warpwhitefade]. Goldenrod, dawn, real colours. "
      "People are coming out of their houses. The ring over the crossroads shrinks to the size of a bracelet "
      "and drops into the player's hand."),
    T("KalosBack_Goldenrod",
      N("Korrina skates a joyful circle round the crossroads [walk, fast, circle] [emote !!]. "
        "Passers-by stop and stare up at the ring [face up]."),
      ("KORRINA", "Colour! Noise! People! Hi, people! I missed you!"),
      N("The player holds up both hands as the ring comes down [player: walk in place, facing up]."),
      (None, "The ring above the crossroads shrank smaller and smaller, until it fell into {PLAYER}'s hand. "
             "It's warm, and a tiny bit ticklish."),
      (None, "{PLAYER} received the HYPERSPACE RING!"),
      N("{HERO} walks over [walk]."),
      ("{HERO}", "Hoopa left you a way back. It wants you to visit."),
      ("{HERO}", "...The Gyms will be empty now. But the Cells are still there. And the legends. And Hoopa, "
                 "at the top of Johto, waiting for somebody to tell it no."),
      N("Korrina yawns enormously [walk in place, slow]."),
      ("KORRINA", "I'm going to bed for a week. Then I'm telling Grandpa EVERYTHING."),
      ("{HERO}", "{PLAYER}."),
      N("{HERO} turns towards the Department Store [face up], then back to the player [face player]."),
      ("{HERO}", "The roof. We still have a battle."),
      ("{HERO}", "Not tonight. Tomorrow. I want to say something first. I want to say it properly. "
                 "Come to the roof when you're ready.")),
    N("{HERO} and Korrina head west, towards the room. The Hyperspace Ring: use it at Goldenrod's crossroads "
      "to open the portal again (the Gyms' leaders are gone; Cells, legendaries and Hoopa remain)."),
    T("KalosRing_Use",
      (None, "{PLAYER} held up the Hyperspace Ring. It grew, and grew, until it hung over the crossroads like a "
             "door.")),
    T("KalosRing_WrongPlace",
      (None, "The Hyperspace Ring is quivering. It wants to be used at Goldenrod's central crossroads.")),
]),
]
