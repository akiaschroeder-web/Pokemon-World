# Pokémon World: the Kalos update - Part 3, Hyperspace Johto. Format: see part1.py.

from .beats import N, T, B, Scene

PART = "Part 3 — Hyperspace Johto"
INTRO = ("On the way to {HERO}'s battle, a ring tears open over Goldenrod's crossroads. Through it is Johto again: "
         "every map, in hyperspace mode (NEW: inverted colours, a slow Ultra Space ripple, Kalos encounters, no "
         "people). It is Johto as the player remembers it, made by something that has only ever seen it through "
         "them. Hoopa is behind it, waiting at the top of Mt. Silver; the Kalos Trainers it pulled through are "
         "waiting in the Gyms and the League. {HERO} and Korrina come along and are with the player in every Gym "
         "room. The portal stays open, both ways, until the Hall of Fame (Part 4).")

SCENES = [
Scene("The ring", "GoldenrodCity_Hns, the crossroads 33,24", [
    N("Night tint. The player walks north towards the Department Store. At the crossroads: the music cuts "
      "out [music: stop]. A high, delighted laugh echoes from nowhere [cry: Hoopa, pitched up]. The player "
      "stops [emote ?]. Then [ShakeCamera, medium, long] and a point of light opens at (33,24) "
      "[FLDEFF_RAYQUAZA_SPOTLIGHT, recoloured gold], spreads into a ring the size of a doorway (NEW: Hyperspace "
      "ring sprite, opening animation: a gold hoop that grows from a dot, rim sparkling [FLDEFF_SPARKLE]). "
      "Inside the hoop: Goldenrod, upside down in colour, rippling."),
    T("KalosRing_Open",
      (None, "A golden ring is hanging in the air above the crossroads."),
      (None, "Through it, you can see Goldenrod City. The same streets. The same tower. But the colours are "
             "wrong, and nothing is moving.")),
    N("Running footsteps. Korrina skates in from the west [emote !!], Lucario at her heels. {HERO} comes down "
      "from the Department Store's direction at a run, Floette glowing hard [FLDEFF_SPARKLE x3]."),
    T("KalosRing_Korrina",
      ("KORRINA", "{PLAYER}! Don't touch it! Don't... okay, you're not touching it. Good. Great. Nobody touch it."),
      N("Korrina skids to a stop beside the player [walk, fast]. Lucario walks a slow circle round the "
        "ring, staring at it [walk, slow, round the ring], then plants itself in front of it."),
      ("KORRINA", "Lucario felt it from across the city. Its aura's going haywire. Mine too, honestly."),
      N("{HERO} pulls up on the player's other side [walk, fast], out of breath [walk in place, fast]."),
      ("{HERO}", "Floette too."),
      N("{HERO} takes one step towards the ring [walk 1], then stops."),
      ("{HERO}", "...That's not Lumiose's power. It's something else. Something that's laughing at us.")),
    N("The laugh again, from inside the ring this time [cry: Hoopa]. A small golden ring (NEW sprite, hand-sized) "
      "pops out of the big one, bounces twice on the pavement [ShakeCamera, tiny x2], rolls to the player's feet "
      "and lies still."),
    T("KalosRing_Invite",
      ("KORRINA", "Did that thing just... throw us an invitation?"),
      N("Everyone looks down at the little ring [face down]."),
      ("{HERO}", "It did."),
      N("{HERO} turns to the player [face player]."),
      ("{HERO}", "{PLAYER}. Our battle can wait. I want to know what's on the other side."),
      ("KORRINA", "Of course you do. Of course we're doing this."),
      N("Korrina pushes off and skates a quick circle round the three of them [walk, fast, circle], "
        "ending between them and the ring."),
      ("KORRINA", "Okay! Rules! We stick together. If anything turns Rogue, Lucario and I handle the Mega. "
                  "If anything gets weird, we come straight back here."),
      ("{HERO}", "Everything's already weird."),
      N("Korrina stamps a foot [jump in place]; Lucario sighs [cry: Lucario, soft]."),
      ("KORRINA", "WEIRDER, then!")),
    N("The player may go in now or later; the ring stays open (stepping onto 33,24 warps). Going in: the "
      "screen goes white from the centre outward [warpwhitefade], with a rising tone [music: Hyperspace "
      "sting, NEW]."),
]),

Scene("Hyperspace Goldenrod", "Hyperspace GoldenrodCity_Hns, arrive at 33,25", [
    N("Arrive facing up at (33,25). Hyperspace mode: colours inverted, a slow horizontal ripple on the map "
      "(NEW effect, planned), the Pokémon World ambience replaced by a low hum [music: Z-A's Hyperspace "
      "Lumiose (MUS_STREAM_ZA_HYPERSPACE)]. {HERO} and Korrina step out behind the player (they appear with "
      "[FLDEFF_OW_ENCOUNTER_SPAWN_ANIM]). The ring behind them hangs in the air, still open. Nobody is in the "
      "streets. A green, hexagonal object lies on the ground at (34,25): the Zygarde Cube."),
    T("KalosHyper_Arrive",
      ("KORRINA", "...Okay. Okay okay okay. This is weird. This qualifies as weirder."),
      N("{HERO} raises a hand; everyone stops [walk in place, stop]."),
      ("{HERO}", "Listen."),
      N("The three look around in turn [face left, face right, face up]."),
      (None, "No traffic. No radio. No voices. Only a faint hum, everywhere and nowhere."),
      N("Korrina skates a few tiles up the empty street and back [walk, fast, up 3, down 3]."),
      ("KORRINA", "It's Goldenrod. It's exactly Goldenrod. Every sign, every flowerpot. Except there's nobody "
                  "here. Not one person."),
      N("{HERO} walks to the nearest flowerpot [walk 2] and touches it [walk in place, slow]."),
      ("{HERO}", "It's like a memory of the city. Somebody remembered every building and forgot every person.")),
    N("The camera eases right to the Cube [camera pan], which pulses green [FLDEFF_SPARKLE, recoloured green]. "
      "{HERO} turns to look at it [emote !]."),
    T("KalosHyper_Cube",
      ("{HERO}", "That's a Zygarde Cube."),
      N("{HERO} walks to the Cube and kneels beside it [walk] [walk in place, slow]."),
      ("{HERO}", "Zygarde watches over the balance of an entire region. When something's wrong with the land, "
                 "it breaks into Cells and spreads out to hold it together."),
      ("KORRINA", "Is that your Zygarde? The one from Lumiose?"),
      N("{HERO} shakes their head [face left, face right] and looks up at Korrina [face]."),
      ("{HERO}", "No. Mine's home, asleep in the Wild Zone. This one's... local. Johto's."),
      N("{HERO} stands and looks back at the ring over the crossroads [face the ring]."),
      ("{HERO}", "Something tore a hole between Johto and wherever this is. Johto's Zygarde came apart trying to "
                 "hold the seams shut. Its Cells are scattered all through this place.")),
    N("The player examines the Cube. It lifts off the ground [FLDEFF_SPARKLE] and floats to the player."),
    T("KalosHyper_CubeTake",
      (None, "The Zygarde Cube rose from the ground and drifted into {PLAYER}'s hands. It's warm, and humming in "
             "time with the hum all around."),
      (None, "{PLAYER} received the ZYGARDE CUBE!"),
      N("{HERO} steps back to give the player room [step back]."),
      ("{HERO}", "It chose you. Of course it did. It's Johto's Zygarde, and you're Johto's Champion."),
      ("{HERO}", "Cells glow green. Walk over one and the Cube takes it in. Gather enough, and Zygarde can come "
                 "back together."),
      N("Korrina has drifted up the street [walk up 3]; she calls from there, and the camera pans to "
        "her and on to a lit Gym [camera pan]."),
      ("KORRINA", "There's something else. Look at the Gyms."),
      (None, "Every Gym in Hyperspace Johto has its lights on.")),
    T("KalosHyper_Gyms",
      ("KORRINA", "Nobody's on the streets. But somebody's in the Gyms. Lucario can feel them."),
      N("Lucario's aura flares [FLDEFF_SPARKLE, blue]. Korrina turns slowly on the spot, pointing at "
        "Gym after Gym [face left, up, right]."),
      ("KORRINA", "...And I know them. All of them. That's Viola. That's Grant. That's Clemont, and Ramos, and "
                  "Olympia, and Wulfric, and Valerie..."),
      ("KORRINA", "Those are Kalos's Gym Leaders! All eight! Well. Seven. I'm right here. But Lucario's "
                  "feeling eight."),
      ("{HERO}", "Whatever made this place pulled them through too. Into Johto's Gyms."),
      N("Korrina skates back to the others [walk, fast] and punches the air [jump in place]."),
      ("KORRINA", "Then we go Gym to Gym. We find out what happened. And if they want a battle... "
                  "Ha! When do Gym Leaders ever not want a battle?")),
]),

Scene("Zygarde's Cells", "everywhere in Hyperspace Johto", [
    N("100 Cells across 84 maps (cells.json). A Cell is a small green twinkle on the ground (NEW: looping "
      "sparkle sprite, recoloured [FLDEFF_SPARKLE]). Stepping on one collects it silently: a soft chime and "
      "a brief green flash at the player's feet, no text box. Milestones show a message."),
    N("At 10, once there's a free tile next to the player (checked again at every step until there is): the "
      "Cube shakes [ShakeCamera, small], green light spills out onto that tile, and Zygarde 10% Forme forms "
      "there, facing the player."),
    T("KalosCells_10",
      (None, "The Zygarde Cube is shaking!"),
      (None, "Green light is spilling out of it!")),
    T("KalosCells_10_Form",
      (None, "Ten Cells came together into a small, quick shape.")),
    N("[cry: Zygarde 10%] It sniffs the air [walk in place, fast] and looks up at the player [emote ?]."),
    T("KalosCells_10_Look",
      (None, "It sniffed the air, looked at {PLAYER}...")),
    N("[jump in place]"),
    T("KalosCells_10_Stay",
      (None, "...and decided to stay.")),
    N("[the Cube draws it in; fanfare] Zygarde joins the party (or the PC)."),
    T("KalosCells_10_Got",
      (None, "{PLAYER} received Zygarde, 10% Forme!")),
    T("KalosCells_50",
      (None, "The Zygarde Cube is glowing brightly!"),
      (None, "Zygarde can now take its 50% Forme. Choose its Forme at the Cube.")),
    T("KalosCells_100",
      (None, "The Zygarde Cube is blazing with green light!"),
      (None, "All one hundred Cells have come home."),
      (None, "Somewhere in Johto, far below the ground, something very old let out a long breath."),
      (None, "Zygarde has awakened its true power! In battle, when its strength runs low, it will change into "
             "its Complete Forme.")),
    N("At 100: [ShakeCamera, slow, long] and the hyperspace ripple on the current map stills for a moment, "
      "as if the seams just held."),
    T("KalosCells_Check",
      (None, "ZYGARDE CUBE. The Cells are humming. Some are still out there.")),
]),

Scene("Gym rooms — the shared setup", "each Hyperspace Gym door", [
    N("Each Gym's door leads to a copy of the Elite Four's 13x13 room instead of the Gym, recoloured with the "
      "leader's type (NEW: the hyperspace tint per Gym). Leader at (6,6), the player enters at (6,12), {HERO} at "
      "(5,11) and Korrina at (7,11). The leaders are real: pulled out of their own day in Kalos by a ring "
      "under their feet. Levels: Viola 55, Ramos 56, Clemont 57, Korrina (memory) 58, Grant 60, Olympia 61, "
      "Wulfric 63, Valerie 65. They can be fought in any order; the script below goes by level. Every leader's "
      "room exits back to the hyperspace town."),
    N("Shared Gym staging: the player walks up from the door to (6,12) [walk up]; {HERO} and Korrina "
      "come in behind and fan out to (5,11) and (7,11) [walk]. While talking, the leader leaves (6,6) "
      "to meet the player and goes back for the battle; {HERO} and Korrina turn to face whoever is "
      "speaking [face]. Specific movement is listed in each room below."),
]),

Scene("Viola", "Hyperspace Violet City Gym", [
    N("Viola is crouched, camera to her eye, photographing the inverted room. [FLDEFF_PHOTO_FLASH] as the "
      "player enters [emote !]."),
    T("KalosViola_Before",
      ("VIOLA", "Oh! People! Real ones! Hold that expression. ...Got it!"),
      N("Viola lowers the camera and walks down to the player [walk down 3], circling once to look at "
        "them from every side [walk, round the player]."),
      ("VIOLA", "I was photographing a Surskit on Santalune's pond. I leaned in for the close-up and the pond "
                "turned into a ring and I fell straight through. Camera first. Priorities!"),
      N("Viola turns to each of the three in turn [face left, face right, face player]."),
      ("VIOLA", "Korrina! And... the Lumiose hero? And a Trainer I don't know. With that look on their face."),
      ("KORRINA", "It's okay, Viola. We don't know what's going on either. We're finding out."),
      N("Viola backs up to her spot [walk up 3, facing the player]."),
      ("VIOLA", "Whatever brought us here built this room for a battle. I'm a Gym Leader. I know a stage when "
                "I'm standing on one."),
      ("VIOLA", "My sister Alexa would say get the story first. But I'm the photographer. I get the moment."),
      N("Viola raises the camera [walk in place] [FLDEFF_PHOTO_FLASH]."),
      ("VIOLA", "Ready? Say cheese!")),
    B("KalosViolaBattle", "TRAINER_PW_KALOS_VIOLA", "Gym Leader Viola (Bug, Lv. 55)",
      "Let's see your determination, through my lens!",
      "...That's a winning photo. Of you.",
      "Every picture is a moment you can't get back. That's why I take so many."),
    T("KalosViola_After",
      ("VIOLA", "You know what's strange? I'm not scared. I should be, but I'm not. This place doesn't feel "
                "angry. It feels... curious. Like a child looking through a window."),
      N("Viola walks to the player [walk down 3] and holds out a photo."),
      ("VIOLA", "Here. Take this. The first photo I took in here. The ring, just before it closed behind me."),
      (None, "The photo shows a golden ring and, inside it, two big green eyes, mid-blink."),
      N("{HERO} leans over the player's shoulder to look [walk 1]."),
      ("{HERO}", "Those eyes are laughing."),
      N("Viola wanders back to the middle of the room, already framing another shot [walk] "
        "[FLDEFF_PHOTO_FLASH]. Idle: she keeps wandering and photographing [wander, 2 tiles]."),
      ("VIOLA", "Find whoever owns them. And tell them I want a proper portrait.")),
    T("KalosViola_Idle",
      ("VIOLA", "I'll stay here a little longer. The light's too strange to leave. Go on!")),
]),

Scene("Ramos", "Hyperspace Azalea Town Gym", [
    N("Ramos is examining a potted plant that, here, has inverted leaves; he's humming."),
    T("KalosRamos_Before",
      ("RAMOS", "Ho! Visitors! Come in, come in, mind the plant. It's had a strange day. So have I."),
      N("Ramos sets down his shears and toddles over [walk down 3, slow]."),
      ("RAMOS", "One moment I'm pruning the hedges in Coumarine, the next the hedge has a hole in it and I'm "
                "here. At my age! Hoho!"),
      N("Ramos walks back to the plant and beckons [walk up 2, face player] [emote !]; the player steps"
        " closer [walk 1]."),
      ("RAMOS", "But look. This plant's leaves are the wrong colour, but it's still reaching for the light. "
                "There's no light here and it's reaching anyway. Stubborn little sprout."),
      N("Ramos turns from the plant and takes his place [walk up 1, face down]."),
      ("RAMOS", "You young ones are the same. Strange places don't stop you growing. Let's see how tall you've "
                "got.")),
    B("KalosRamosBattle", "TRAINER_PW_KALOS_RAMOS", "Gym Leader Ramos (Grass, Lv. 56)",
      "Roots deep, branches high! Show me what you've grown into!",
      "Hoho! Tall and sturdy! A fine tree!",
      "A garden's never finished. Neither are you. That's the joy of it."),
    T("KalosRamos_After",
      ("RAMOS", "When I was young I thought strength was a mighty oak. Now I think it's moss. It grows on stone. "
                "It grows in shade. It's there when the oak's long gone."),
      N("Ramos walks past the player to {HERO} [walk] and peers up at Floette."),
      ("RAMOS", "You, young Lumiose hero. You carry that Floette like it might break."),
      ("{HERO}", "...It might."),
      N("Ramos pats {HERO}'s arm [walk in place] and wanders back to his plant [walk]."),
      ("RAMOS", "Hoho. It's survived three thousand years. It won't break. It's been waiting for someone to "
                "stop treating it gently. Flowers like the sun, not the shade."),
      (None, "{HERO} looks at Floette for a long moment. Floette looks back.")),
    T("KalosRamos_Idle",
      ("RAMOS", "I'll tend this sprout until somebody comes to send us home. It's good to have something to "
                "tend.")),
]),

Scene("Clemont", "Hyperspace Goldenrod City Gym", [
    N("Clemont is kneeling beside a half-built machine bristling with wires; something sparks [FLDEFF_SPARKLE] "
      "and a little puff of smoke rises [FLDEFF_ASH, one puff]. He jumps."),
    T("KalosClemont_Before",
      ("CLEMONT", "Ah! Don't mind that. That was... intended. Mostly. Hello!"),
      N("Clemont scrambles up [jump in place] and hurries over, wiping his glasses [walk down 3]."),
      ("CLEMONT", "I was testing a new power cell in my lab when a ring opened under it. I dived after the cell. "
                  "I caught the cell! I did not catch myself."),
      N("Clemont walks to the wall and holds a gadget against it [walk, face up] [FLDEFF_SPARKLE, "
        "small], then turns back, puzzled [face down] [emote ?]."),
      ("CLEMONT", "I've been measuring this place for hours. There's no electricity here. None. Every light is "
                  "on and none of it's powered. It's like the city is remembering being lit."),
      N("Clemont's shoulders slump [walk in place, slow]."),
      ("CLEMONT", "Bonnie will be furious I went somewhere interesting without her."),
      N("Clemont pushes up his glasses with a gleam [FLDEFF_SPARKLE, one, at his face] and strikes a "
        "pose [jump in place]."),
      ("CLEMONT", "But, as a scientist, I must collect all the data I can. And a battle is wonderful data!")),
    B("KalosClemontBattle", "TRAINER_PW_KALOS_CLEMONT", "Gym Leader Clemont (Electric, Lv. 57)",
      "Let's run the experiment! Hypothesis: I win!",
      "Hypothesis... disproven! Brilliantly!",
      "A failed experiment still teaches you something. This one taught me a lot."),
    T("KalosClemont_After",
      ("CLEMONT", "Thank you! I have a theory now. This place doesn't run on power. It runs on attention."),
      N("Clemont paces back and forth as he explains [walk left 2, walk right 2]."),
      ("CLEMONT", "Every Gym's lit because someone's in it. The streets are empty because nobody's watching "
                  "them. Something here only keeps alive what someone's looking at."),
      N("Korrina steps forward [walk 1]."),
      ("KORRINA", "So if we stopped paying attention...?"),
      N("Clemont freezes [emote !!] and glances up at the lights [face up]."),
      ("CLEMONT", "Then I'd suggest we don't! Ahaha! ...Please don't."),
      N("Clemont trots back to his machine [walk]; it sparks again [FLDEFF_SPARKLE] [ShakeCamera, "
        "tiny]."),
      ("CLEMONT", "Oh, and whoever made the rings is extremely strong. Psychic and Ghost readings off the chart. "
                  "And it giggles. My sensors are very clear on the giggling.")),
    T("KalosClemont_Idle",
      ("CLEMONT", "I'm building a Clembot out of whatever this place has lying around. It keeps turning out "
                  "upside down. Fascinating!")),
]),

Scene("Korrina and Korrina", "Hyperspace Ecruteak City Gym", [
    N("The room is Shalour's Tower of Mastery in miniature (the Gym tint: warm stone). At (6,6) stands Korrina "
      "— the Gym-era Korrina, in her old outfit (pw_kalos_korrina_gym), Lucario beside her. A memory copy. The "
      "real Korrina at (7,11) freezes [emote !!] [music: stop]."),
    T("KalosKorrina_Before",
      ("KORRINA", "...No."),
      N("The memory-Korrina skates down to meet them [walk down 3, fast] and stops with a flourish "
        "[jump in place]."),
      ("KORRINA?", "Hey! Challengers! Welcome to the Shalour Gym! I'm Korrina, and I'm the..."),
      N("She looks from the player to the real Korrina and back [face left, face right] [emote ?]."),
      ("KORRINA?", "...Huh. Why do you look like me?"),
      N("The real Korrina steps forward, slowly [walk up 1, slow]."),
      ("KORRINA", "Because I am you. Kind of. Later. You're... me, from before Lumiose. Before the Rogue Megas."),
      N("The memory-Korrina skates a circle round the real one, staring [walk, fast, round her]."),
      ("KORRINA?", "That's the weirdest thing anyone's ever said to me. Is it a trick? I love tricks!"),
      N("{HERO} steps up beside the real Korrina [walk 1]."),
      ("{HERO}", "It's not her. Not really. There's no ring that could pull Korrina in, because Korrina's already "
                 "here."),
      ("{HERO}", "So this place made one. Out of what it saw in you."),
      ("KORRINA", "Out of what I... remember being."),
      N("The memory-Korrina skates back to (6,6) and bounces on her heels [walk up 3, jump in place "
        "x2]; her Lucario copies her."),
      ("KORRINA?", "Hey, are you guys going to battle or what? I just got my Mega Ring! Grandpa only gave it to "
                   "me last week! I haven't even used it in a real fight yet!"),
      N("The real Korrina turns to {HERO} [face]."),
      ("KORRINA", "...She's so loud. Was I that loud?"),
      ("{HERO}", "You're that loud now."),
      N("Korrina steps back beside {HERO} [step back] and turns to the player [face player]."),
      ("KORRINA", "{PLAYER}. You battle her. I... can't. I don't know what I'd do. Please.")),
    B("KalosKorrinaMemoryBattle", "TRAINER_PW_KALOS_KORRINA_MEMORY", "Gym Leader Korrina (memory; Fighting, Lv. 58)",
      "My first real Mega battle! Lucario, let's show them how it's done!",
      "Whoa! I lost? I LOST? ...Okay. Okay! That's how you learn!",
      "Grandpa says the Mega Ring doesn't make you strong. It just shows everyone how strong you already were. "
      "I think I get it now."),
    N("After the battle, the real Korrina steps forward. The two Lucario look at each other a long moment; "
      "the young one bows. The camera holds on the two Korrinas [camera pan]."),
    T("KalosKorrina_After",
      ("KORRINA", "Hey. Me. Can I tell you something?"),
      ("KORRINA?", "You're a weird ghost version of future me, so... sure?"),
      N("The real Korrina walks up until the two of them are face to face [walk up 3, slow]."),
      ("KORRINA", "In a few years, a city's going to need you. Megas are going to go Rogue all over Lumiose. "
                  "You're going to see Lucario hurt. You're going to be scared."),
      ("KORRINA", "And you're going to think the Mega Ring was a mistake. That Grandpa should never have given it "
                  "to you."),
      N("The young Lucario walks over to the real one [walk]; they stand side by side."),
      ("KORRINA", "He wasn't wrong. You'll be okay. Lucario will be okay. And there'll be people there. Good "
                  "people. A whole team."),
      ("KORRINA?", "...That's a lot. I don't really get it."),
      N("The real Korrina reaches out and straightens the memory-Korrina's collar [walk in place, "
        "slow]."),
      ("KORRINA", "You don't have to. I didn't. Just don't stop skating, okay?"),
      ("KORRINA?", "Ha! As if!")),
    N("The memory-Korrina laughs and, still laughing, fades from the feet up into green and gold sparkles "
      "[FLDEFF_SPARKLE, rising, x8]; her Lucario last of all. [cry: Lucario, soft]. The real Lucario lets out "
      "a breath. The music returns slowly."),
    T("KalosKorrina_End",
      ("KORRINA", "...Ha. She didn't even say goodbye. Rude. That's definitely me."),
      N("Korrina turns her back on everyone for a moment [face up]; Lucario steps up to her side "
        "[walk]. Then she turns round [face down]."),
      ("KORRINA", "Thanks, {PLAYER}. And {HERO}. I'm fine. I'm totally fine. Lucario, stop looking at me like "
                  "that."),
      ("{HERO}", "You're allowed not to be."),
      N("Korrina skates one slow lap of the room [walk, slow, round the room] and stops by the door."),
      ("KORRINA", "...Yeah. I know. Come on. Let's go find out who's doing this, so I can yell at them.")),
    T("KalosKorrina_Idle",
      (None, "The room is empty. A faint scuff on the floor marks where someone skated a figure-eight.")),
]),

Scene("Grant", "Hyperspace Olivine City Gym", [
    N("The room's walls are climbing walls, hand-holds inverted. Grant is halfway up the back wall, calm, "
      "chalk on his hands. He drops down lightly [ShakeCamera, tiny] when the player arrives."),
    T("KalosGrant_Before",
      ("GRANT", "Hm. Company."),
      N("Grant walks over, wiping chalk off his hands [walk down 3] [walk in place]."),
      ("GRANT", "I was on the cliffs above Cyllage. Reached for a hold that turned out to be a ring. "
                "First time I've ever fallen up."),
      N("Grant looks back up at the wall [face up], then at the player [face down]."),
      ("GRANT", "I've been climbing these walls since. They don't go anywhere. That's fine. Most walls don't. "
                "You climb them to find out what you're made of."),
      ("GRANT", "Korrina says you're Johto's Champion. Then you've climbed a lot of walls."),
      N("Grant walks back to the foot of the wall [walk up 3] and turns [face down]."),
      ("GRANT", "I'm one more. Let's see how you climb this one.")),
    B("KalosGrantBattle", "TRAINER_PW_KALOS_GRANT", "Gym Leader Grant (Rock, Lv. 60)",
      "Every wall can be climbed. Show me your route.",
      "...You found a route I didn't see.",
      "The wall doesn't care if you fall. That's what makes it honest."),
    T("KalosGrant_After",
      ("GRANT", "You know the difference between a good climber and a great one?"),
      ("GRANT", "A good climber looks up. A great one looks back down sometimes, to see how far they've come. "
                "Then looks up again."),
      N("Grant walks over to {HERO} [walk]."),
      ("GRANT", "{HERO}. You've been looking down this whole time. At that Floette."),
      ("{HERO}", "...I'm keeping an eye on it."),
      N("{HERO} looks up [face up]. Floette rises above {HERO}'s head [walk up, slow] [FLDEFF_SPARKLE]."),
      ("GRANT", "It doesn't need you to. Look up. It's following you, not the other way round.")),
    N("Afterwards Grant walks back to the wall and climbs it again [walk up, slow, onto the wall]; he "
      "talks from up there."),
    T("KalosGrant_Idle",
      ("GRANT", "There's a hold up there I can't reach yet. I'll get it before someone sends us home.")),
]),

Scene("Olympia", "Hyperspace Cianwood City Gym", [
    N("The room is dark, starlit [darkness, light] with a sundial pattern on the floor (NEW tint). Olympia "
      "stands perfectly still, eyes closed; her Meowstic float beside her. She speaks before the player "
      "reaches her."),
    T("KalosOlympia_Before",
      ("OLYMPIA", "You came. Of course you came. The stars were very clear."),
      N("Olympia opens her eyes [emote !] and glides forward without a sound [walk down 2, slow]; her "
        "Meowstic float after her."),
      ("OLYMPIA", "I did not fall through a ring. I saw it coming three days ago. I packed a bag. I waited by "
                  "the sundial. I stepped in."),
      N("Korrina stomps forward [walk 1, fast] [emote !!]."),
      ("KORRINA", "...You KNEW about this?"),
      N("Olympia doesn't look at Korrina. She turns slowly on the spot, looking at the starlit ceiling "
        "[face left, up, right, down]."),
      ("OLYMPIA", "I knew a door would open. I didn't know where to. Doors are like that. The stars show you "
                  "the door, never the room."),
      N("Olympia walks to {HERO} [walk] and bows to Floette [walk in place, slow]."),
      ("OLYMPIA", "{HERO}. The Floette's light is different from the last time I saw it. Softer. It has stopped "
                  "being afraid."),
      N("Olympia returns to the centre of the sundial [walk] and faces the player."),
      ("OLYMPIA", "And you, Johto's Champion. Your future is very loud. Let us quiet it a little.")),
    B("KalosOlympiaBattle", "TRAINER_PW_KALOS_OLYMPIA", "Gym Leader Olympia (Psychic, Lv. 61)",
      "The stars have already decided this. Let us find out what they said.",
      "...As I saw. Exactly as I saw.",
      "Destiny is not a chain. It is a path someone walked before you. You may still choose your steps."),
    T("KalosOlympia_After",
      ("OLYMPIA", "I will tell you three things, and then I will be quiet."),
      N("Olympia lifts a hand; one star over the north wall brightens [FLDEFF_SPARKLE]. She faces it "
        "[face up]."),
      ("OLYMPIA", "The one who laughs waits at the highest place in Johto. It is not cruel. It has simply never "
                  "been told no."),
      N("She turns to {HERO} [face]."),
      ("OLYMPIA", "The Champion of Kalos waits at the end of a hall, with a question for {HERO}."),
      ("OLYMPIA", "And a flower will change hands before the next new moon."),
      N("{HERO} steps forward [walk 1]."),
      ("{HERO}", "...Whose hands?"),
      N("Olympia turns her back on everyone [face up] and closes her eyes."),
      ("OLYMPIA", "I said I would be quiet.")),
    T("KalosOlympia_Idle",
      ("OLYMPIA", "...")),
]),

Scene("Wulfric", "Hyperspace Mahogany Town Gym", [
    N("[weather: snow, light, inside the room (NEW: the snow weather confined to the Gym room)] The floor is "
      "ice; Wulfric is laughing, sitting on an Avalugg-shaped block of it."),
    T("KalosWulfric_Before",
      ("WULFRIC", "HA! Visitors! In the snow! Welcome, welcome!"),
      N("Wulfric hops off the ice block [jump] and slides across the ice towards the player [slide down"
        " 3, the ice's own movement]."),
      ("WULFRIC", "I was out on the ice past Snowbelle, minding my own business, when the ice got a hole in it "
                  "shaped like a ring. Into the water I went! And out into here! Dry! Ha!"),
      ("WULFRIC", "Funny place. Cold, though. I like it."),
      N("Wulfric slides over to Korrina and claps her on the back [walk] [ShakeCamera, tiny]."),
      ("WULFRIC", "Korrina! Good to see you! Still skating on everything that isn't ice?"),
      N("Korrina skates a showy circle on the ice [walk, fast, circle] and wobbles at the end [walk in "
        "place, fast]."),
      ("KORRINA", "Ice is for amateurs, Wulfric!"),
      N("Wulfric laughs [jump in place] and slides back to his spot [slide up 3]."),
      ("WULFRIC", "HA! Then you can watch from the side. Champion! Let's warm up!")),
    B("KalosWulfricBattle", "TRAINER_PW_KALOS_WULFRIC", "Gym Leader Wulfric (Ice, Lv. 63)",
      "An icy battle to warm the heart! Bring it!",
      "HA! I'm warmed up, all right! Well done!",
      "You can't stop a glacier. But you can always walk around it. Smart Trainers walk around it."),
    T("KalosWulfric_After",
      ("WULFRIC", "In Snowbelle we say: the ice remembers everything. Footprints from last winter, the winter "
                  "before. It all freezes in."),
      N("Wulfric scoops up a handful of snow [walk in place] and watches it fall [face up]."),
      ("WULFRIC", "This whole place is like that. Johto, frozen the way somebody remembers it."),
      ("WULFRIC", "But ice melts. Every spring. And nobody's sad about it, because then it's spring!"),
      N("Wulfric slides over to {HERO} [walk] and bends down to Floette's level [walk in place, slow]."),
      ("WULFRIC", "Ha! Don't let a memory freeze you, Lumiose kid. That Floette's had enough winters.")),
    T("KalosWulfric_Idle",
      ("WULFRIC", "I'm building a snow Avalugg. Then a snow Wulfric. Then a snow you! Ha!")),
]),

Scene("Valerie", "Hyperspace Blackthorn City Gym", [
    N("The room is pale pink and full of slow, floating petals [FLDEFF_SPARKLE, pink, drifting down, looping]. "
      "Valerie stands with her back to the door, looking at the wall as if it were a window."),
    T("KalosValerie_Before",
      ("VALERIE", "...Oh. You've found me. Hello. Forgive me. I was somewhere else for a moment."),
      N("Valerie turns, slowly, to face them [face down] and drifts a few steps closer [walk down 2, "
        "slow]."),
      ("VALERIE", "Do you know, I was born in Johto? Long ago, before Laverre, before the Gym. I've not been "
                  "back in years and years."),
      N("She looks round the room, at each wall in turn [face left, up, right]."),
      ("VALERIE", "And now here I am. In Johto. Except it's wrong. The colours are wrong. And no one is here."),
      ("VALERIE", "It's like coming home and finding everyone has moved away and left the lamps on for me."),
      N("Valerie walks a small, slow loop, as if dancing alone [walk, slow, a small loop]."),
      ("VALERIE", "I'm not sad, I think. Or I am, a little, and that's all right. Sadness is a kind of "
                  "fairy too. It flutters in and it leaves when it wants."),
      N("She returns to her place [walk up 2] and faces the player."),
      ("VALERIE", "Shall we battle? It would help. Here, in the only Johto I have.")),
    B("KalosValerieBattle", "TRAINER_PW_KALOS_VALERIE", "Gym Leader Valerie (Fairy, Lv. 65)",
      "Let me dance in this pale little dream with you, for a while.",
      "...How lovely. It was lovely to lose to you.",
      "When you go back to the real Johto... walk through Ecruteak in autumn for me. Would you?"),
    T("KalosValerie_After",
      ("VALERIE", "I'm the last Gym, aren't I? The others are all waiting too. And beyond us..."),
      N("Valerie turns to the north wall [face up], listening."),
      ("VALERIE", "At the end of Johto, in the great Plateau, there are more of us. The Elite Four. Diantha. "
                  "And Kalos's Champion. I can feel them, like music from another room."),
      N("Valerie walks to {HERO} [walk, slow]."),
      ("VALERIE", "{HERO}. Floette reminds me of a flower I pressed in a book as a girl, here in Johto. "
                  "I kept the book for years after I'd forgotten why."),
      ("VALERIE", "Some things don't need a reason to be kept. They only need someone to keep them."),
      ("{HERO}", "...And when that someone can't anymore?"),
      N("Valerie looks at the player for a long moment [face player], then back at {HERO} [face]."),
      ("VALERIE", "Then they find someone new. That's how a flower gets passed from book to book.")),
    T("KalosValerie_Idle",
      ("VALERIE", "I'll stay with the petals a while. Go on to the Plateau. I'll know when you've arrived.")),
]),

Scene("Xerneas", "Hyperspace IlexForest_Hns, 32,37 (the shrine)", [
    N("Deep in the inverted forest, the shrine glows. On approach: the music falls away; the screen tints "
      "slowly towards blue-white [palette tint]; tiny lights rise from the grass [FLDEFF_SPARKLE, rising, "
      "rainbow-recoloured, looping]. Xerneas stands before the shrine, antlers shining (NEW overworld sprite)."),
    T("KalosXerneas",
      (None, "The forest is completely silent. Even the hum has stopped."),
      N("The player walks up to the shrine, slowly [player: walk up 3, slow]."),
      (None, "A great deer-like Pokémon stands before the shrine. Its antlers glow every colour at once."),
      N("Xerneas takes two steps towards the player [walk down 2, slow]; green spreads under each hoof "
        "[FLDEFF_SPARKLE, green]."),
      (None, "Where it has stepped, the inverted grass has turned green again. Real green."),
      N("Xerneas turns its head to the shrine [face up], back to the player [face down], and lowers its"
        " antlers [walk in place, slow]."),
      (None, "It is looking at the shrine as though it knows who used to live there.")),
    N("[cry: Xerneas] [ShakeCamera, gentle] [flash white] Battle (Lv. 70)."),
    T("KalosXerneas_After",
      (None, "Where Xerneas stood, a ring of real green grass remains, and in the middle, a single white "
             "flower.")),
]),

Scene("Yveltal", "Hyperspace BurnedTower_1F_Hns, 12,7", [
    N("[weather: ash fall inside the tower, FLDEFF_ASH, heavy] The burned beams creak [ShakeCamera, tiny, "
      "repeating]. A huge winged shape is curled in the open upper hall (NEW overworld sprite, Yveltal "
      "cocooned-style dark wings). The tint darkens to red-black around it."),
    T("KalosYveltal",
      (None, "The Burned Tower. The place where fire took everything, and three Pokémon were reborn from it."),
      N("The player walks in under the broken roof [player: walk up 3, slow]."),
      (None, "A great dark shape is wrapped around itself in the ruin. It is not sleeping. It is waiting."),
      (None, "Everything near it is grey. The beams, the floor, the ash in the air."),
      N("The player takes one more step [player: walk up 1]; Yveltal's head comes up [walk in place, "
        "slow]."),
      (None, "It unfolds one wing and looks straight at {PLAYER}.")),
    N("[cry: Yveltal] [ShakeScreen, strong] [flash red] Battle (Lv. 70)."),
    T("KalosYveltal_After",
      (None, "The ash has stopped falling. A thin line of light comes in from the broken roof.")),
]),

Scene("Volcanion", "Hyperspace MtMortar_B1F_Hns, 34,26", [
    N("[weather: fog, heavy; NEW recolour to steam white] Hissing [ShakeCamera, tiny]. Volcanion is half "
      "hidden in steam (NEW overworld sprite). When the player is two tiles away it fires a jet of steam over "
      "their head [FLDEFF_ASH, white, fast, horizontal]."),
    T("KalosVolcanion",
      (None, "A blast of scalding steam roars past, a hand's width overhead!"),
      N("The player ducks [player: walk in place, fast] [emote !]. Volcanion stamps forward out of the "
        "fog [walk down 1] [ShakeCamera, tiny]."),
      (None, "A Pokémon like a walking furnace glares from the fog. It doesn't want company. "
             "It especially doesn't want human company."),
      N("Volcanion paces sideways without taking its eyes off the player [walk left 2, walk right 2, "
        "facing the player]."),
      (None, "...But it hasn't left either. It's watching to see whether {PLAYER} will run.")),
    N("[cry: Volcanion] Battle (Lv. 70). If the player runs from the battle, the steam clears and it's still "
      "there next time."),
    T("KalosVolcanion_After",
      (None, "The fog thins. For a moment, the cave is warm instead of scalding.")),
]),

Scene("Diancie", "Hyperspace UnionCave_B2F_Hns, 35,24", [
    N("The far room glitters: pink crystal grows from the walls (NEW tile recolour in this room only). "
      "Diancie floats over the water (NEW overworld sprite), surrounded by sparkles [FLDEFF_SPARKLE, pink, "
      "orbiting]."),
    T("KalosDiancie",
      (None, "The walls of this cave are growing diamonds."),
      (None, "A small, jewelled Pokémon floats in the middle of it all, making them. One at a time. Very "
             "carefully."),
      N("Diancie notices the player [emote !], hesitates, then floats across the water to them [walk "
        "down 3, slow]."),
      (None, "It holds one up to {PLAYER}, like a gift, or a question.")),
    N("[cry: Diancie] Battle (Lv. 70)."),
    T("KalosDiancie_After",
      (None, "The diamonds on the walls stay. They catch the light from nowhere and throw it everywhere.")),
]),

Scene("Magearna", "Hyperspace GoldenrodCity_RadioTower_5F_Hns, 27,7", [
    N("The director's floor. Every radio in the tower is on, all playing the same soft, mechanical music box "
      "melody [music: a music-box track, NEW or a quiet existing one]. Magearna stands by the window "
      "(NEW overworld sprite), its heart glowing pink."),
    T("KalosMagearna",
      (None, "Every radio on this floor is playing the same little tune."),
      (None, "A small, clockwork Pokémon stands at the window, looking out over the empty Goldenrod. "
             "The tune is coming from inside its chest."),
      (None, "Someone built it, a very long time ago, and gave it a heart. It has outlived them by centuries."),
      N("The player walks up beside it at the window [player: walk]. Magearna turns [face player] and "
        "takes three stiff clockwork steps closer [walk, slow, 3]."),
      (None, "It turns. It tilts its head at {PLAYER}, the way someone does at a friend they haven't seen in a "
             "while.")),
    N("[cry: Magearna] Battle (Lv. 70)."),
    T("KalosMagearna_After",
      (None, "The radios go quiet one by one, until only the last one plays the tune to the end.")),
]),

Scene("Hoopa", "Hyperspace MtSilver_SummitDay_Hns, 10,6 (where Red stands)", [
    N("Only reachable after the Hall of Fame (Part 4). The summit, inverted; snow falling upward (NEW: snow "
      "weather reversed, or plain snow). Rings hang everywhere in the air, dozens, small and large, slowly "
      "turning (NEW ring sprites). Through each, a glimpse of somewhere else: Lumiose, the Tower of Mastery, "
      "Snowbelle's ice. At (10,6), where Red stands in the real world, a small, mischievous Pokémon sits "
      "cross-legged in the air, juggling three rings (NEW overworld sprite: Hoopa Confined). It laughs [cry: "
      "Hoopa]. {HERO} and Korrina have followed the player up [FLDEFF_OW_ENCOUNTER_SPAWN_ANIM] (after the League they "
      "wait by the crossroads whenever the player opens the Hyperspace Ring, and come along to the summit only)."),
    T("KalosHoopa",
      ("KORRINA", "THAT's the giggle. That's the giggle Clemont's sensors heard."),
      N("Hoopa zips round the summit through its own rings: it vanishes into one and pops out of "
        "another behind the player [FLDEFF_OW_ENCOUNTER_SPAWN_ANIM at both], giggling [cry: Hoopa]. "
        "Everyone spins round to follow it [face, all]."),
      ("{HERO}", "Hoopa. The Pokémon that moves things through rings."),
      N("Hoopa drifts back above (10,6) and hangs there upside down."),
      ("{HERO}", "It found the strongest Trainers in Kalos and pulled them through. Then it found you. "
                 "And it built them all a Johto to battle in. Out of what you remember."),
      N("Korrina stomps forward [walk 2, fast] and shakes a fist [jump in place]. Hoopa copies her "
        "exactly [jump in place]."),
      ("KORRINA", "Why? WHY would you do that? Viola fell in a pond! Wulfric fell through ICE!"),
      (None, "Hoopa laughs, holds up a ring, and through it shows the Hall of Fame: {PLAYER}, a moment ago, "
             "shaking the Champion's hand."),
      N("{HERO} steps up beside Korrina [walk]."),
      ("{HERO}", "...It wanted to watch. That's all. Something exciting was about to happen, and it wanted a "
                 "better seat."),
      N("Korrina throws up her hands and turns away [face away]."),
      ("KORRINA", "That's the most annoying, most adorable thing I've ever heard."),
      ("{HERO}", "Olympia said it had never been told no."),
      N("{HERO} and Korrina step aside, one each way [walk left 1, walk right 1], leaving the path to "
        "Hoopa open."),
      ("{HERO}", "{PLAYER}. I think it's your turn.")),
    N("Hoopa's rings all spin at once [ShakeScreen, strong]; it grows, unbound, into its huge form with a flash "
      "[flash white, long] [cry: Hoopa, deep]. (NEW: Hoopa Unbound overworld sprite for the moment of the change, "
      "or the flash hides the swap.) Battle (Lv. 75; Hoopa Unbound, catchable)."),
    T("KalosHoopa_After",
      (None, "The rings over the summit close one by one, softly, like eyes."),
      N("The player walks up to where Hoopa sat [player: walk up 1]; Korrina comes up beside them "
        "[walk]."),
      ("KORRINA", "...Do you think it learned anything?"),
      N("{HERO} looks out over the edge, at Johto far below [face down]."),
      ("{HERO}", "It learned somebody could tell it no. And still want it around."),
      ("{HERO}", "That's most of what anybody learns.")),
    N("If Hoopa is caught, it holds the Prison Bottle (or the bottle is found where it sat). The summit "
      "returns to its ordinary inverted stillness."),
]),
Scene("Kalos Gym Badges", "each Hyperspace Gym, after the leader's battle line", [
    N("The leader hands over their Badge (its fanfare plays); it shows in the Badge Case's Kalos row."),
    T("KalosBadge_Viola",
      (None, "{PLAYER} received the BUG BADGE!")),
    T("KalosBadge_Ramos",
      (None, "{PLAYER} received the PLANT BADGE!")),
    T("KalosBadge_Clemont",
      (None, "{PLAYER} received the VOLTAGE BADGE!")),
    T("KalosBadge_Korrina",
      (None, "{PLAYER} received the RUMBLE BADGE!")),
    T("KalosBadge_Grant",
      (None, "{PLAYER} received the CLIFF BADGE!")),
    T("KalosBadge_Olympia",
      (None, "{PLAYER} received the PSYCHIC BADGE!")),
    T("KalosBadge_Wulfric",
      (None, "{PLAYER} received the ICEBERG BADGE!")),
    T("KalosBadge_Valerie",
      (None, "{PLAYER} received the FAIRY BADGE!")),
]),
]
