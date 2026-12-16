# Pokémon World: the Paldea story in later Unova - Part 1, the Castelia docks.
# Source of truth for the dialogue: tools/pokemon_world/paldea_script/build.py turns it into
# data/scripts/pw_paldea_text.inc (game text) and the script doc's markdown.
#
# Beats:  N("stage direction")                                  doc only; effects are named in [brackets]
#         T("Label", ("SPEAKER", "text"), ...)                    one message (each tuple = a new speaker box)
#         B("Name", "TRAINER_CONST", who, intro, defeat, after)   a battle's three lines
# Placeholders: {PLAYER}.
# Effects use the same names as the Kalos script (kalos_script/part1.py's header); NEW marks a new one.
#
# Levels: the story can start at any point in later Unova, so every battle in Parts 1-2 uses the level band
# for the player's later Unova badge count (LEVELS below). Part 3's battles are fixed (post-game).

from .beats import N, T, B, Scene

PART = "Part 1 — The Castelia docks"
INTRO = ("The Paldea story runs in later Unova only. From the first time the player reaches Castelia City in "
         "later Unova, Nemona, Penny and Arven stand on the Castelia piers, looking lost; they stay there until "
         "the player talks to them, at any point in the story. The three of them were helping escort a large "
         "shipment of Paldean Pokémon, and a Tera crystal for the Terarium, to Blueberry Academy off Unova's "
         "coast. Neo Team Plasma attacked the ship near Castelia: the Pokémon escaped into Unova, and Plasma "
         "took the crystal. Talking to the trio turns on Paldean Pokémon (not legendaries, not Paradox "
         "Pokémon) in Unova's wild encounters (FLAG_PW_PALDEA_WILD). The cast: Nemona, a Champion-ranked "
         "student who would rather battle than breathe; Penny, a shy hacker who loves Eevee; and Arven, a "
         "gruff cook who looks after everyone, Mabosstiff most of all. His mother, Professor Sada, died before "
         "the three of them reached Area Zero; the AI she left behind went through her time machine into the past to shut it down.")

LEVELS = ("Battle levels by later Unova badges: 0-1 badges, Lv 14-17; 2, Lv 20-23; 3, Lv 26-29; 4, Lv 32-35; "
          "5, Lv 38-41; 6, Lv 44-47; 7, Lv 50-53; 8 or the League, Lv 56-60. Partners and rivals use the top "
          "of the band.")

SCENES = [
Scene("Castelia — three people on a pier", "Castelia City, the piers", [
    N(LEVELS),
    N("Trigger: talk to any of the three. Nemona paces at the end of the pier, Penny sits on a crate with a "
      "laptop on her knees, Arven stares out at the water with his arms folded. Mabosstiff lies at his feet. "
      "[music: Scarlet's academy theme, quietly, over Castelia's.]"),
    T("PaldeaDocks_Hello",
      ("NEMONA", "Oh! Hi! Sorry, are we in your way? We're kind of having a day."),
      N("Nemona stops pacing and looks the player up and down [walk in place, facing the player] [emote !]."),
      ("NEMONA", "...Wait. You're a Trainer. A strong one. I can always tell!"),
      ("NEMONA", "I'm Nemona! Champion rank, from Paldea! Want to battle? Right now? Please say yes. No. Wait. "
                 "We can't. Not today.")),
    T("PaldeaDocks_Penny",
      ("PENNY", "...Nemona. Use your words. Like a normal person."),
      N("Penny doesn't look up from her laptop."),
      ("PENNY", "Um. I'm Penny. That's Arven. We're from Paldea too. We're sort of... stranded."),
      ("ARVEN", "We're not stranded. We're waiting for a ship that's never coming back. That's different.")),
    T("PaldeaDocks_Story",
      ("ARVEN", "We were helping move a shipment to Blueberry Academy. It's a school on an island off Unova's "
                "coast."),
      ("ARVEN", "A lot of Pokémon from Paldea. Wigglers, Smoliv, Fidough, Tinkatink, you name it. Blueberry's "
                "Terarium was going to be their new home."),
      ("NEMONA", "And a Tera crystal! A big one, for the Terarium's dome. That's why they asked us. Penny can "
                 "read Tera energy like a book."),
      ("PENNY", "...I said I could read it a little. Nobody listens.")),
    N("Arven turns away from the water. Mabosstiff lifts its head and whines [cry: Mabosstiff]."),
    T("PaldeaDocks_Attack",
      ("ARVEN", "We were nearly here when a ship came out of the fog. A huge one. It flew."),
      ("ARVEN", "People in black uniforms came on board. They went straight for the crystal. They didn't care "
                "about anything else."),
      ("PENNY", "When they broke into the hold, the cages opened. Every Pokémon got out. They jumped into the "
                "sea and swam for the shore."),
      ("NEMONA", "So they're all out there now! All over Unova! Paldean Pokémon in every bush!"),
      ("NEMONA", "Which is kind of amazing, honestly. But also a big problem.")),
    N("A message box with no speaker, the kind used for something the world now does [palette tint, brief]:"),
    T("PaldeaDocks_Wild",
      (None, "The Pokémon from the ship have spread across Unova. Paldean Pokémon can now be found in the "
             "wild.")),
    N("FLAG_PW_PALDEA_WILD is set."),
    N("Nemona looks at the player again, then digs in her bag [emote !]."),
    T("PaldeaDocks_Starter",
      ("NEMONA", "Oh! One thing didn't go in the sea! The academy's partner Pokémon were in my bag, not the hold."),
      ("NEMONA", "Three of them. They were going to Blueberry's new students. But I think one of them already picked "
                 "you. Look at it!"),
      ("ARVEN", "Nemona, those aren't yours to give away."),
      ("NEMONA", "Director Clavell said to give them to promising Trainers! That's exactly what I'm doing!"),
      ("NEMONA", "So? Sprigatito, Fuecoco or Quaxly? Take your time. Actually, don't. I want to battle it.")),
    N("Choice menu: Sprigatito / Fuecoco / Quaxly, each shown with its picture and cry, then 'Are you sure?' Yes / "
      "No. The player receives the one they pick at the band's bottom level, with its Hidden Ability off and a "
      "Poké Ball. VAR_PW_PALDEA_STARTER keeps which one (1 Sprigatito, 2 Fuecoco, 3 Quaxly); Nemona keeps the "
      "one strong against it, as in Scarlet and Violet."),
    T("PaldeaDocks_StarterGot",
      (None, "{PLAYER} received {STR_VAR_1} from Nemona!"),
      ("NEMONA", "Then I'll take {STR_VAR_2}! It's strong against yours. That's how rivals work!"),
      ("PENNY", "...She's been waiting all year to say that.")),
    T("PaldeaDocks_TeraOrb",
      ("NEMONA", "Oh, and you'll need this. Every student in Paldea gets one."),
      (None, "{PLAYER} received the Tera Orb!"),
      ("NEMONA", "It lets your Pokémon Terastallize! Once per battle. It shines like a crystal when it does!"),
      ("PENNY", "It recharges at a Pokémon Center. Um. It only works with Tera energy around. Which, thanks to "
                "the crystal, is... everywhere in Unova now."),
      ("ARVEN", "Great. Now everyone in Unova can do it.")),
    N("ITEM_TERA_ORB is given (the expansion's Tera Orb: one Terastallization per battle, recharged at a Pokémon "
      "Center). FLAG_PW_PALDEA_STARTER is set."),
]),

Scene("Castelia — black uniforms", "Castelia City, the piers", [
    N("Penny's laptop beeps [emote !]. She points down the pier, where two Neo Team Plasma grunts carry a "
      "metal crate stamped with a Paldean emblem toward a waiting boat."),
    T("PaldeaDocks_Spotted",
      ("PENNY", "Those uniforms. That's them. That crate's from our ship!"),
      ("ARVEN", "Hey! You! Put that down!"),
      N("The grunts turn [emote !] and drop the crate with a clang."),
      ("PLASMA GRUNT", "The kids from the cargo ship? Ugh, of all the luck."),
      ("PLASMA GRUNT", "Neo Team Plasma doesn't answer to children. Get lost.")),
    T("PaldeaDocks_NemonaAsks",
      ("NEMONA", "Hey, you. Strong Trainer. Wanna battle with me instead of against me? Just this once?"),
      ("NEMONA", "It's still a battle. I'll take it!")),
    N("Multi battle: the player and Nemona against both grunts. Nemona's team at this point: Pawmot, Lycanroc "
      "and her starter's final form (Skeledirge, Meowscarada or Quaquaval: the one strong against the "
      "Paldean starter Nemona just gave the player), at the top of the level band. In the Paldea story Nemona, "
      "Penny and Arven only Terastallize their aces (Nemona her starter, to its own type), never anything else. Each grunt has two Pokémon from "
      "black/white Plasma's lists (Watchog, Liepard, Scraggy, Trubbish, Sandile, Golbat)."),
    B("PaldeaDocks_GruntA", "TRAINER_PW_PALDEA_PLASMA_DOCKS_A", "Neo Team Plasma Grunt",
      "Colress wants that crystal more than anything. You won't get it back.",
      "Ugh! The Frigate's already gone anyway!",
      "The crystal's on the Frigate. Good luck finding a ship that flies."),
    B("PaldeaDocks_GruntB", "TRAINER_PW_PALDEA_PLASMA_DOCKS_B", "Neo Team Plasma Grunt",
      "We freeze cities for a living. You're nothing.",
      "Fine! Take the stupid crate! It's just Pokémon food!",
      "Colress says that crystal sings. Weird guy."),
    N("The grunts jump into their boat and roar off toward the open sea. Arven opens the crate: it's full of "
      "Paldean berries and sandwich picks. He laughs, once, despite himself."),
]),

Scene("Castelia — the trail", "Castelia City, the piers", [
    T("PaldeaDocks_After",
      ("NEMONA", "That was so fun! You're incredible! We HAVE to battle properly. One day soon. Promise me!"),
      ("ARVEN", "Focus, Nemona. They said Colress. And a Frigate."),
      ("PENNY", "Neo Team Plasma. Their ship can fly. That's the one that hit us. They took the crystal for "
                "this Colress person.")),
    N("Penny's laptop shows a map of Unova. A faint trail of light runs west from Castelia [FLDEFF_SPARKLE on "
      "the screen]."),
    T("PaldeaDocks_Tracker",
      ("PENNY", "Um. Okay. Good news. Tera crystals leak energy. Wherever that Frigate flies, the crystal "
                "leaves a little trail behind."),
      ("PENNY", "And the Pokémon that escaped... some of them will wander into it. They'll soak it up. They "
                "might even Terastallize on their own."),
      ("ARVEN", "Wild Pokémon, Terastallized, out where nobody's ready for them. Great."),
      ("NEMONA", "Or AWESOME! Wild Tera battles! In Unova!")),
    T("PaldeaDocks_Plan",
      ("ARVEN", "Here's the deal. We split up and follow the trail. Penny tracks it. We find the Pokémon, and "
                "we find out where that crystal ends up."),
      N("Arven turns to the player [face player]."),
      ("ARVEN", "You know Unova better than we do. You don't have to help. But... it'd be good if you did."),
      ("PENNY", "I'll send the readings to your Xtransceiver. Um. If that's okay. I already did it. Sorry."),
      ("NEMONA", "We'll meet you along the way! And every time we meet, maybe a little battle? Just a tiny "
                 "one?")),
    N("Arven presses a bundle wrapped in a napkin into the player's hands: the player receives "
      "5 Sitrus Berries. The trio leaves the pier together, Nemona waving the whole way. "
      "VAR_PW_PALDEA_STATE becomes 1 (the Tera trail is open; Part 2)."),
    T("PaldeaDocks_Received",
      (None, "{PLAYER} received 5 Sitrus Berries! Arven's handwriting on the wrapper says: FOR THE ROAD.")),
]),
]
