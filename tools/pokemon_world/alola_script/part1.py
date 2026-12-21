# Pokémon World: the Alola story on the Sevii Islands - Part 1, the Island Challenge.
# Source of truth for the dialogue: tools/pokemon_world/alola_script/build.py turns it into
# data/scripts/pw_alola_text.inc (game text) and the script doc's markdown.
#
# Beats:  N("stage direction")                         doc only
#         T("Label", ("SPEAKER", "text"), ...)           one message (each tuple = a new speaker box);
#                                                        speaker None = narration
#         B("Name", "TRAINER_CONST", intro, defeat, after) a battle's three lines (labels made from Name)
# Placeholders: {PLAYER}; {HOME} home region, {HAU_STARTER}, {DEVICE}, {LEGEND}, {OTHER} (buffered by the
# scripts, see build.py).

from .beats import N, T, B, Scene

PART = "Part 1 — The Island Challenge"
INTRO = ("The story starts the first time the player steps onto One Island after becoming Champion of any region. "
         "Kukui runs a short Island Challenge across all seven islands as part of an Alola–Sevii culture festival.")

SCENES = [
Scene("One Island — the festival", "One Island, plaza", [
    N("Garlands of flowers hang across the plaza and drums play somewhere out of sight. Hau is bouncing on the "
      "spot beside Kukui at (14,10); Kahuna Hala stands at (9,13). The scene starts as the player steps into the "
      "plaza."),
    T("AlolaFestival_HauSpots",
      ("HAU", "Hey! Hey, over here! You're {PLAYER}, right? The one who just became Champion over in {HOME}?"),
      ("HAU", "Everybody on the boat was talking about you! I'm Hau! I came all the way from Alola for the festival!"),
      ("HAU", "Gramps says I'm supposed to be representing. I'm not totally sure what that means. I think it means "
              "eating a lot of the food.")),
    T("AlolaFestival_KukuiIntro",
      ("KUKUI", "Easy there, cousin, let them catch their breath! Alola, {PLAYER}! I'm Professor Kukui."),
      ("KUKUI", "I study Pokémon moves back in Alola. The flashier and the more powerful, the better! Woo!"),
      ("KUKUI", "We brought a little piece of the islands with us. Food, music, dancing, Pokémon from home... "
                "and one more thing."),
      ("KUKUI", "In Alola, young Trainers go on a journey called the Island Challenge."),
      ("KUKUI", "They travel from island to island, take on Trials set by Captains, then face the Kahuna who watches "
                "over each island in a grand trial."),
      ("KUKUI", "For this festival, the Captains and the Kahunas came along too. They're spread out across all seven "
                "of the Sevii Islands right now."),
      ("KUKUI", "Clear every Trial, beat every Kahuna, and you get to challenge me for the Champion Ribbon.")),
    T("AlolaFestival_KukuiInvite",
      ("KUKUI", "A Champion from {HOME} taking on the Island Challenge? Now THAT is a lesson I want to see!"),
      ("KUKUI", "What do you say, {PLAYER}? You in?")),
    N("If the player says no, Kukui laughs and says the offer stands; talking to him again asks again."),
    T("AlolaFestival_KukuiDecline",
      ("KUKUI", "Ha! No pressure, cousin. The offer stands for the whole festival."),
      ("KUKUI", "Come talk to me whenever you're ready!")),
    T("AlolaFestival_KukuiYes",
      ("KUKUI", "Woo! I knew it the second I saw you!"),
      ("KUKUI", "First things first. Every challenger in Alola starts with a partner Pokémon from the islands."),
      ("KUKUI", "I brought three with me. Take a good look, and pick the one that calls to you!")),
    N("Three Poké Balls appear on the festival table. The player picks Rowlet, Litten or Popplio; Hau takes the one "
      "that's strong against it."),
    T("AlolaFestival_HauPicks",
      ("HAU", "Ooh, good pick! Then I'll take {HAU_STARTER}! Look at that face!"),
      ("HAU", "We're gonna be rivals, {PLAYER}! Real ones, like in the stories!")),
    T("AlolaFestival_ZRing",
      ("KUKUI", "One more thing. Hold out your wrist."),
      (None, "Kukui fastened a bracelet set with a glittering stone around {PLAYER}'s wrist."),
      ("KUKUI", "That's a Z-Ring. When a Trainer and their Pokémon are truly in sync, it lets them unleash a Z-Move."),
      ("KUKUI", "Every Trial you clear earns you a Z-Crystal. Set one in the Ring, strike the pose, and pour "
                "everything you've got into a single attack!"),
      ("KUKUI", "And here's a crystal to get you started, for your new partner's type.")),
    T("AlolaFestival_KukuiWhere",
      ("KUKUI", "Your first two Captains are on this island. Ilima's waiting on the beach at the top of Kindle Road, "
                "and Kiawe's up on Mt. Ember."),
      ("KUKUI", "Beat them both, and come back here for Kahuna Hala."),
      ("KUKUI", "Oh, and a heads-up. Guzma said he'd be adding his own twist to the challenge. Keep your eyes open "
                "out there!")),
    T("AlolaFestival_HauChallenge",
      ("HAU", "Wait wait wait! We just got new partners!"),
      ("HAU", "You know what that means. We HAVE to battle. It's like, the rule.")),
    B("AlolaHau1", "TRAINER_PW_ALOLA_HAU_1",
      "My very first battle with {HAU_STARTER}! Let's make it a good one!",
      "Aww, man! You're seriously good!",
      "Next time I'm gonna win. Right after I find a malasada. Maybe two malasadas."),
    T("AlolaFestival_HalaAfterHau",
      ("HALA", "Hoo-ha! What a fine first battle! The spirit of Alola is strong in you two."),
      ("HALA", "I am Hala, Kahuna of Melemele Island, and this rascal's grandfather."),
      ("HALA", "When you have cleared the Trials of Ilima and Kiawe, come find me here. I will be waiting!")),
]),

Scene("Kahuna Hala", "One Island, 9,13", [
    N("Hala only battles once the player has beaten Ilima and Kiawe."),
    T("AlolaHala_NotYet",
      ("HALA", "My grandson tells me you're quite the Trainer. Good! But a Kahuna's challenge comes after the "
               "Trials."),
      ("HALA", "Ilima waits on Kindle Road, and Kiawe on Mt. Ember. Show them your strength first.")),
    T("AlolaHala_Ready",
      ("HALA", "Ho! You cleared both Trials! I could hear the cheering all the way from here."),
      ("HALA", "In Alola, the Kahuna's battle is called the grand trial. It is a test of everything you learned on "
               "the island."),
      ("HALA", "I will not hold back, and neither should you. Your Pokémon deserve your very best!")),
    B("AlolaHala", "TRAINER_PW_ALOLA_HALA",
      "I am Hala, Kahuna of Melemele! Show me the strength you have gathered on your challenge!",
      "Hoo-ha! You and your Pokémon fight as one!",
      "Train hard, eat well, laugh often. That is the way of the Kahuna!"),
    T("AlolaHala_Reward",
      ("HALA", "You have passed the grand trial! Take this Fightinium Z, and use it with a fighting spirit."),
      ("HALA", "The next Captain waits on Two Island, in that noisy game corner. Sophocles, the boy who loves "
               "machines.")),
]),

Scene("Captain Ilima", "Kindle Road, 12,16", [
    N("Ilima stands on the north beach below the Mt. Ember entrance, watching the waves."),
    T("AlolaIlima_Meet",
      ("ILIMA", "Ah, you must be the challenger everyone is whispering about. Welcome!"),
      ("ILIMA", "I am Ilima, a Captain of Melemele Island. In Alola, my Trial takes place in a cave full of "
                "Pokémon who love to hide."),
      ("ILIMA", "Here, I am afraid the only thing hiding is me. So my Trial will be simple: a battle, with my very "
                "best."),
      ("ILIMA", "I have been looking forward to this since the moment I heard a Champion had joined. Shall we "
                "begin?")),
    B("AlolaIlima", "TRAINER_PW_ALOLA_ILIMA",
      "Then let us show these islands a battle worth remembering!",
      "Splendid! Truly splendid!",
      "Captain Kiawe is waiting up the mountain. Do take care; he burns hot."),
    N("After the Z-Crystal: the captain's Trial Symbol (it shows in the Badge Case)."),
    T("AlolaIlima_Symbol",
      (None, "{PLAYER} received the NORMAL TRIAL SYMBOL!")),
    T("AlolaIlima_Reward",
      ("ILIMA", "You have cleared my Trial! As proof, please accept this Normalium Z."),
      ("ILIMA", "A Normal-type Z-Move may look plain. Do not be fooled. Plain things hit very hard.")),
]),

Scene("Captain Kiawe", "Mt. Ember Exterior, 26,46", [
    N("Kiawe is practicing a fire dance with his Marowak as the player arrives. Flames ripple around them."),
    T("AlolaKiawe_Meet",
      ("KIAWE", "...!"),
      ("KIAWE", "Forgive me. When the mountain is this warm, I can't help dancing. It's my family's tradition."),
      ("KIAWE", "I'm Kiawe, Captain of Akala Island. Back home, my Trial is a dance where you spot what changed."),
      ("KIAWE", "But I can see it in your eyes. You came here to battle. So we'll battle, with all the fire we "
                "have!")),
    B("AlolaKiawe", "TRAINER_PW_ALOLA_KIAWE",
      "The heat of this mountain feels like home! Show me your fire!",
      "Your blaze burned brighter than mine. Well done!",
      "Go see Kahuna Hala. Tell him I said you burn like a volcano."),
    N("After the Z-Crystal: the captain's Trial Symbol (it shows in the Badge Case)."),
    T("AlolaKiawe_Symbol",
      (None, "{PLAYER} received the FIRE TRIAL SYMBOL!")),
    T("AlolaKiawe_Reward",
      ("KIAWE", "This is the Firium Z. Put everything into one blazing attack, and don't hold back a single spark.")),
]),

Scene("Team Skull on Kindle Road", "Kindle Road, 9,72 and 16,71", [
    N("Both Grunts battle on sight. This is Guzma's twist on the challenge: he decided the islands' Trainers weren't "
      "enough of a test for a Champion, so Team Skull is helping. Their way."),
    B("AlolaGruntKindle1", "TRAINER_PW_ALOLA_GRUNT_KINDLE_1",
      "Yo yo yo! Big Boss Guzma says nobody walks Kindle Road without goin' through Team Skull!",
      "Ugh, man, that wasn't even fair.",
      "It's like a test, y'know? Guzma's test. We're on the good side now. Mostly."),
    B("AlolaGruntKindle2", "TRAINER_PW_ALOLA_GRUNT_KINDLE_2",
      "Hold up! You gotta beat a Skull Grunt to get to the hot springs. New rule. I just made it up.",
      "Aww, my rule didn't work!",
      "Fine. Go soak or whatever. Tell 'em Skull sent you."),
]),

Scene("Tapu Koko", "Treasure Beach, 23,32", [
    N("A one-tile ledge in the far corner of Treasure Beach, reached only by Surf. Tapu Koko is only there once "
      "the player has the Z-Ring."),
    T("AlolaTapuKoko",
      (None, "Something is watching from the rocks..."),
      (None, "The air crackles. The hair on {PLAYER}'s arms stands on end!"),
      (None, "Koko! Kokooo!")),
    N("Battle: Tapu Koko, level 70, with the Tapu battle music. If this is the first Tapu the player has found, "
      "Tapunium Z is left in the sand afterwards."),
    T("AlolaTapu_Crystal",
      (None, "Something is glittering where the Tapu stood...")),
]),

Scene("Captain Sophocles", "Two Island, Joyful Game Corner, 10,6", [
    N("Sophocles is hunched over a game machine with its cover off, wires everywhere. His Togedemaru is rolling "
      "around his feet."),
    T("AlolaSophocles_Meet",
      ("SOPHOCLES", "Hm? Oh! A challenger! Hi! Don't mind the wires."),
      ("SOPHOCLES", "I'm Sophocles, Captain from Ula'ula Island. I was just, um... improving this machine."),
      ("SOPHOCLES", "It was paying out way too little. Now it pays out way too much. I'm working on it."),
      ("SOPHOCLES", "Anyway! My Trial back home is a concert with Pokémon. Here, it's a battle. My Pokémon are "
                    "fully charged!")),
    B("AlolaSophocles", "TRAINER_PW_ALOLA_SOPHOCLES",
      "Let's see if my calculations were right!",
      "Bzzt... My calculations were off.",
      "Molayne's going to laugh at me. He's my cousin. He's on the Elite Four. It's a whole thing."),
    N("After the Z-Crystal: the captain's Trial Symbol (it shows in the Badge Case)."),
    T("AlolaSophocles_Symbol",
      (None, "{PLAYER} received the ELECTRIC TRIAL SYMBOL!")),
    T("AlolaSophocles_Reward",
      ("SOPHOCLES", "You cleared my Trial! Here's the Electrium Z."),
      ("SOPHOCLES", "And, um, please don't tell the owner about the machine.")),
]),

Scene("Team Skull at Cape Brink", "Two Island Cape Brink, 7,36", [
    B("AlolaGruntCape", "TRAINER_PW_ALOLA_GRUNT_CAPE",
      "This view's way too nice for regular folks. Skull's guardin' it now!",
      "Okay, okay! Enjoy the view!",
      "Me and my partner wanna be Trainers for real someday. Guzma says this is practice."),
]),

Scene("Captain Lana", "Three Island Bond Bridge, 45,11", [
    N("Lana is sitting on the edge of the bridge with a fishing rod, feet dangling over the water."),
    T("AlolaLana_Meet",
      ("LANA", "...Shh. Something's biting."),
      ("LANA", "..."),
      ("LANA", "Oh. It's a challenger. A big one."),
      ("LANA", "I'm Lana, Captain of Akala Island. My Trial back home is all about the sea and what hides under "
               "it."),
      ("LANA", "Here, the sea is a little too cold for my liking. So I'll just reel you in with a battle instead.")),
    B("AlolaLana", "TRAINER_PW_ALOLA_LANA",
      "You'll be my catch of the day.",
      "I let you get away. That never happens.",
      "Mallow's cooking something in Berry Forest. If you smell it, it's already too late."),
    N("After the Z-Crystal: the captain's Trial Symbol (it shows in the Badge Case)."),
    T("AlolaLana_Symbol",
      (None, "{PLAYER} received the WATER TRIAL SYMBOL!")),
    T("AlolaLana_Reward",
      ("LANA", "Here. The Waterium Z."),
      ("LANA", "And here's a secret: I once caught a Wailord with this rod. Maybe. It was very far away.")),
]),

Scene("Team Skull on Bond Bridge", "Three Island Bond Bridge, 40,9", [
    B("AlolaGruntBridge", "TRAINER_PW_ALOLA_GRUNT_BRIDGE",
      "Toll bridge! The toll is... a battle! Yeah!",
      "Man, you paid in full.",
      "Mallow's cookin' something in the forest. Smells amazing. She won't share."),
]),

Scene("Captain Mallow", "Three Island Berry Forest, 48,25", [
    N("Mallow is kneeling beside an overflowing basket of Berries, sniffing each one before sorting it."),
    T("AlolaMallow_Meet",
      ("MALLOW", "Perfect timing! I need a taste-tester. ...Oh, you're a challenger! Even better!"),
      ("MALLOW", "I'm Mallow, Captain of Akala Island. My Trial back home is a cooking challenge. You gather "
                 "ingredients for a very special dish."),
      ("MALLOW", "This forest is amazing. I've already picked way too many Berries. I can't stop."),
      ("MALLOW", "So here's my Trial: a battle with a side of flavor. Ready to cook?")),
    B("AlolaMallow", "TRAINER_PW_ALOLA_MALLOW",
      "Let's see what this battle tastes like!",
      "Mmm! That battle had real spice!",
      "Lana keeps saying she caught a Wailord. I keep saying she didn't."),
    N("After the Z-Crystal: the captain's Trial Symbol (it shows in the Badge Case)."),
    T("AlolaMallow_Symbol",
      (None, "{PLAYER} received the GRASS TRIAL SYMBOL!")),
    T("AlolaMallow_Reward",
      ("MALLOW", "The Grassium Z is yours! And take some Berries for the road. Several. Please. My basket is "
                 "breaking.")),
]),

Scene("Tapu Lele", "Three Island Berry Forest, 15,5", [
    N("The top nook of Berry Forest, past the Cut trees."),
    T("AlolaTapuLele",
      (None, "Glittering scales are drifting through the air..."),
      (None, "Somewhere nearby, something is giggling!")),
    N("Battle: Tapu Lele, level 70."),
]),

Scene("Hau — battle 2", "Three Island, 12,29", [
    N("Triggers on the path up from the port once both Lana and Mallow are beaten. Hau runs down to the player, "
      "out of breath."),
    T("AlolaHau2_Before",
      ("HAU", "{PLAYER}! There you are! You beat Lana AND Mallow already?"),
      ("HAU", "I only beat Lana! Every time I go to battle Mallow, she just feeds me instead. I've eaten so many "
              "Berries."),
      ("HAU", "Okay. No more snacks. I've been training like crazy. Battle time!")),
    B("AlolaHau2", "TRAINER_PW_ALOLA_HAU_2",
      "Let's go, {HAU_STARTER}! Show 'em how much we've grown!",
      "Huh. You're really strong, you know that?",
      "I'm heading to Four Island next. See ya there! Or not, if you're faster."),
]),

Scene("Team Skull on Four Island", "Four Island, 39,13", [
    N("Stands in front of the Icefall Cave door."),
    B("AlolaGruntFour", "TRAINER_PW_ALOLA_GRUNT_FOUR",
      "Brrr! You wanna go in THERE? Beat me first. I need to warm up.",
      "Okay, that warmed me up. Thanks, I guess.",
      "There's a big scary Kahuna lady in the back. She's real nice, though."),
]),

Scene("Kahuna Olivia", "Icefall Cave, back room, 12,17", [
    N("Olivia is staring out over the frozen lake, arms crossed, her Lycanroc beside her."),
    T("AlolaOlivia_Meet",
      ("OLIVIA", "Took you long enough! I was starting to turn into an icicle back here."),
      ("OLIVIA", "I'm Olivia, Kahuna of Akala Island. Normally I'd be at my jewelry shop, but Kukui begged."),
      ("OLIVIA", "Akala's Captains have all tested you now. Kiawe, Lana, Mallow. That means it's time for "
                 "Akala's grand trial."),
      ("OLIVIA", "Rocks don't melt, and neither do I. Let's do this!")),
    B("AlolaOlivia", "TRAINER_PW_ALOLA_OLIVIA",
      "Show me you're as solid as everyone says!",
      "Well! That rocked my world.",
      "Now, does anyone know a good jewelry shop on these islands? Asking for me."),
    T("AlolaOlivia_Reward",
      ("OLIVIA", "You've passed Akala's grand trial! The Rockium Z is yours."),
      ("OLIVIA", "Next up is Five Island. Mina and Acerola are both out there, and they're both a little odd. "
                 "You'll love them.")),
    N("Olivia only battles once Kiawe, Lana and Mallow are beaten; before that she says the Akala Captains come "
      "first."),
    T("AlolaOlivia_NotYet",
      ("OLIVIA", "Hold on. Akala's grand trial comes after Akala's Trials. Kiawe, Lana and Mallow first, "
                 "challenger!")),
]),

Scene("Hau — battle 3", "Five Island, 12,10", [
    N("Triggers as the player leaves the harbor, once Olivia is beaten."),
    T("AlolaHau3_Before",
      ("HAU", "{PLAYER}! I beat Olivia! It took me three tries, but I did it!"),
      ("HAU", "Her Lycanroc is SO scary up close. I think I lost a year of my life."),
      ("HAU", "But my team's way stronger now. I can feel it. Let's battle!")),
    B("AlolaHau3", "TRAINER_PW_ALOLA_HAU_3",
      "This time for sure! {HAU_STARTER}, let's go!",
      "Ahh, still not enough! How do you keep getting stronger?",
      "Acerola's in that spooky cave by the resort. I'm... gonna let you go first."),
]),

Scene("Team Skull in Five Island Meadow", "Five Island Meadow, 19,20", [
    B("AlolaGruntMeadow", "TRAINER_PW_ALOLA_GRUNT_MEADOW",
      "This meadow belongs to Skull now! Mudbray said it was okay!",
      "Mudbray, you lied to me!",
      "I'm gonna go lie in the grass and think about my choices."),
]),

Scene("Captain Mina", "Five Island Resort Gorgeous, 28,4", [
    N("Mina is painting the mansion on a canvas the size of a door. She has paint on her face, her clothes, and her "
      "Granbull."),
    T("AlolaMina_Meet",
      ("MINA", "Oh. Hi. Don't move. You're in my painting now."),
      ("MINA", "..."),
      ("MINA", "Okay, you can move. I'm Mina. I'm a Captain from Poni Island. I travel around and paint stuff."),
      ("MINA", "My Trial back home is finding things for me. Paint, mostly. Here, I'd rather see what colors you "
               "make in a battle.")),
    B("AlolaMina", "TRAINER_PW_ALOLA_MINA",
      "Let's add some color to this place.",
      "Ooh, that was a pretty one. I'll paint it later.",
      "The cave by the house is spooky. Acerola loves it. Of course she does."),
    N("After the Z-Crystal: the captain's Trial Symbol (it shows in the Badge Case)."),
    T("AlolaMina_Symbol",
      (None, "{PLAYER} received the FAIRY TRIAL SYMBOL!")),
    T("AlolaMina_Reward",
      ("MINA", "Here, the Fairium Z. It goes nicely with your outfit.")),
]),

Scene("Team Skull at the Lost Cave", "Five Island Resort Gorgeous, 66,14", [
    N("Guards the ledge below the Lost Cave door."),
    B("AlolaGruntLostCave", "TRAINER_PW_ALOLA_GRUNT_LOST_CAVE",
      "N-nobody goes in the haunted cave! For your own good! And mine!",
      "Okay, go, but I'm not comin' in after you.",
      "Something in there giggled at me. I'm stayin' right here."),
]),

Scene("Captain Acerola", "Five Island Lost Cave, Room 14, 5,3", [
    N("Deep in the maze, in the last room. The room is empty when the player walks in. A moment later, Acerola "
      "pops up right behind them."),
    T("AlolaAcerola_Meet",
      ("ACEROLA", "BOO!"),
      ("ACEROLA", "Hee hee! Gotcha! You should have seen your face!"),
      ("ACEROLA", "I'm Acerola, Captain of Ula'ula Island. My ghost friends and I have been playing hide-and-seek "
                  "in here all week. They're SO good at it."),
      ("ACEROLA", "My Trial is a battle! My friends promised to behave. Mostly. Let's play!")),
    B("AlolaAcerola", "TRAINER_PW_ALOLA_ACEROLA",
      "Ready or not, here we come!",
      "Aww, you won! The ghosts say you're no fun. I say you're great!",
      "Don't mind the Mimikyu following you out. It's friendly. Probably."),
    N("After the Z-Crystal: the captain's Trial Symbol (it shows in the Badge Case)."),
    T("AlolaAcerola_Symbol",
      (None, "{PLAYER} received the GHOST TRIAL SYMBOL!")),
    T("AlolaAcerola_Reward",
      ("ACEROLA", "Here's the Ghostium Z! Use it to give someone a really good scare.")),
]),

Scene("Tapu Fini", "Five Island Water Labyrinth, 67,9", [
    N("Floating on the water at the maze's far east end."),
    T("AlolaTapuFini",
      (None, "A thick mist is rolling across the water..."),
      (None, "Something is waiting inside it!")),
    N("Battle: Tapu Fini, level 70."),
]),

Scene("Team Skull on the Water Path", "Six Island Water Path, 17,70", [
    B("AlolaGruntWaterPath", "TRAINER_PW_ALOLA_GRUNT_WATER_PATH",
      "Plumeria's up ahead and she's in a MOOD. Battle me so I look busy!",
      "She's gonna see I lost. Great.",
      "Don't tell her I let you through."),
]),

Scene("Plumeria", "Six Island Water Path, 8,86", [
    N("When the player reaches row 84, Plumeria steps out of the shadows and blocks the narrow path. The Team Skull "
      "music cuts in."),
    T("AlolaPlumeria_Before",
      ("PLUMERIA", "Hold it right there."),
      ("PLUMERIA", "So you're the one who's been knocking my Grunts around from one end of these islands to the "
                   "other."),
      ("PLUMERIA", "Do you have any idea how much whining I've had to listen to? Every boat back to One Island is "
                   "full of crying Grunts."),
      ("PLUMERIA", "Guzma says the Island Challenge needs some real teeth. Well, here I am. Big Sis Plumeria."),
      ("PLUMERIA", "Nanu's in the valley past me. You want him, you go through me.")),
    B("AlolaPlumeria", "TRAINER_PW_ALOLA_PLUMERIA",
      "Let's see if you're as tough as they keep crying about.",
      "...Fine. You're the real deal.",
      "Get going. Nanu's probably asleep. He's always asleep."),
    T("AlolaPlumeria_Reward",
      ("PLUMERIA", "Here. The Poisonium Z. You earned it."),
      ("PLUMERIA", "And tell Guzma his test is working. ...Don't tell him I said that.")),
]),

Scene("Kahuna Nanu", "Six Island Ruin Valley, 28,27", [
    N("Nanu is slumped against a rock, feeding a Meowth by hand. He doesn't get up."),
    T("AlolaNanu_Meet",
      ("NANU", "Huh. A challenger. Kukui really dragged me all the way out here for this."),
      ("NANU", "I'm Nanu. Kahuna of Ula'ula. I'm also a police officer, technically. Mostly I feed cats."),
      ("NANU", "You got past Plumeria, huh? Then I guess I've gotta take this seriously."),
      ("NANU", "...Fine. Let's get it over with.")),
    B("AlolaNanu", "TRAINER_PW_ALOLA_NANU",
      "Don't expect me to go easy just because I'm tired.",
      "Yeah. Figured. You've got the look of someone who doesn't quit.",
      "Let an old man and his cat get back to their nap."),
    T("AlolaNanu_Reward",
      ("NANU", "Here. The Darkinium Z. That's Ula'ula's grand trial cleared."),
      ("NANU", "Last stop is Seven Island. Hapu's down in that canyon. Don't let her Mudsdale step on you.")),
    N("Nanu only battles once Sophocles and Acerola are beaten and Plumeria is past; before that:"),
    T("AlolaNanu_NotYet",
      ("NANU", "Ula'ula's Captains first. Sophocles and Acerola. Then come bother me.")),
    N("If the Captains are beaten but Plumeria isn't:"),
    T("AlolaNanu_NotYetPlumeria",
      ("NANU", "You didn't run into Plumeria? She's waiting on the Water Path, where it narrows on the way down "
               "here. Beat her, then come bother me.")),
]),

Scene("Tapu Bulu", "Six Island Ruin Valley, 5,34", [
    N("The pocket behind the two Strength boulders, bottom left."),
    T("AlolaTapuBulu",
      (None, "The ground is rumbling..."),
      (None, "A huge Pokémon is resting among the ruins!")),
    N("Battle: Tapu Bulu, level 70."),
]),

Scene("Skull Grunts on Six Island's side paths", "Six Island", [
    B("AlolaGruntGreenPath", "TRAINER_PW_ALOLA_GRUNT_GREEN_PATH",
      "Bugs in there are BIG. Battle me so I don't have to go in.",
      "Fine, YOU go in.",
      "If you see a blond kid with a scary Pokémon in there, he's cool. I think."),
    B("AlolaGruntOutcast", "TRAINER_PW_ALOLA_GRUNT_OUTCAST",
      "This cave keeps changing! It's freakin' me out! Battle!",
      "I'm leavin'. This island is weird.",
      "Something in there glowed. Like, a weird glow."),
]),

Scene("Team Skull at Sevault Canyon", "Seven Island", [
    B("AlolaGruntCanyonEntrance", "TRAINER_PW_ALOLA_GRUNT_CANYON_ENTRANCE",
      "Last island, last stop! Big Boss is waiting at the tower. You gotta get past us first!",
      "Okay, you get past us.",
      "Hapu's somewhere down the canyon. She's got a Mudsdale the size of a house."),
    B("AlolaGruntCanyon", "TRAINER_PW_ALOLA_GRUNT_CANYON",
      "Rocks, rocks, rocks. Battle me so I can stop lookin' at rocks!",
      "Back to the rocks, I guess.",
      "I'm thinkin' about becomin' a hiker."),
]),

Scene("Kahuna Hapu", "Seven Island Sevault Canyon, 14,65", [
    N("Hapu is sitting on her Mudsdale's back at the bottom of the canyon, eating a sweet potato."),
    T("AlolaHapu_Meet",
      ("HAPU", "Hmph. You took your time. I've eaten two sweet potatoes waiting for you."),
      ("HAPU", "I am Hapu, Kahuna of Poni Island. Mina says you are very colorful. I do not know what that means."),
      ("HAPU", "These canyons remind me of home. Wide, quiet, and hard. A good place for a grand trial."),
      ("HAPU", "This is the last one, challenger. Show me your strength!")),
    B("AlolaHapu", "TRAINER_PW_ALOLA_HAPU",
      "Mudsdale and I will not give an inch!",
      "Hmph! The earth itself would be proud of that battle.",
      "Go. The Professor is waiting. And try a sweet potato sometime."),
    T("AlolaHapu_Reward",
      ("HAPU", "The Groundium Z is yours. Every Trial is cleared, and every Kahuna has fallen."),
      ("HAPU", "Kukui waits at the top of the tower on the north side of this island. Whatever is in your way "
               "there, push through it.")),
    N("Hapu only battles once Mina is beaten and Nanu has fallen; before that:"),
    T("AlolaHapu_NotYet",
      ("HAPU", "Poni's grand trial comes after Poni's Trial. Find Mina first. She is the one covered in paint.")),
    N("If Mina is beaten but Nanu isn't:"),
    T("AlolaHapu_NotYetNanu",
      ("HAPU", "Ula'ula's grand trial is not done. Kahuna Nanu waits in Six Island's Ruin Valley. Come back after.")),
]),

Scene("Team Skull on the Trainer Tower grounds", "Seven Island Trainer Tower, 59,37", [
    B("AlolaGruntTower", "TRAINER_PW_ALOLA_GRUNT_TOWER",
      "Big Boss Guzma is right up there! You gotta beat me to even LOOK at him!",
      "Okay, you can look at him.",
      "He's not as scary as he acts. He's still pretty scary."),
]),

Scene("Guzma", "Seven Island Trainer Tower grounds, 57,30", [
    N("When the player reaches row 34, the music stops. Guzma's theme starts, and he walks slowly down toward them, "
      "hands in his pockets."),
    T("AlolaGuzma_Before",
      ("GUZMA", "Well, well, well. Look who finally showed up."),
      ("GUZMA", "So YOU'RE the one who's been bulldozing my boys from one end of these islands to the other."),
      ("GUZMA", "You know why they were out there? Kukui puts on a nice little festival. A nice little Island "
                "Challenge. All smiles."),
      ("GUZMA", "And then a CHAMPION signs up. From {HOME}! You think Captains and Kahunas are gonna slow down a "
                "Champion?"),
      ("GUZMA", "Nah. So I made it harder. Grunts on every island. Plumeria in your way. And me, right here, at "
                "the end."),
      ("GUZMA", "You're welcome."),
      ("GUZMA", "I'm Guzma! The bad guy who's a good guy now, and still the guy you DON'T wanna mess with!"),
      ("GUZMA", "Before you go see the Professor, you gotta get past me. Let's go!")),
    B("AlolaGuzma", "TRAINER_PW_ALOLA_GUZMA",
      "Destruction in human form, comin' at ya!",
      "...Yeah. Yeah, okay. You're the real thing.",
      "Go on up. Don't make me look bad up there."),
    T("AlolaGuzma_Reward",
      ("GUZMA", "Here. Buginium Z. Bug-types are the toughest there is, and don't let anybody tell you different."),
      ("GUZMA", "Kukui's on the roof. The Elite Four are stacked up in the tower between you and him."),
      ("GUZMA", "...Go win. My boys are gonna want to hear about it.")),
]),

Scene("Trainer Tower — the Elite Four", "Trainer Tower, 2F to 8F", [
    N("The tower's own challenge is closed during the festival, and the lobby receptionist says so. Each Elite Four "
      "member stands in the middle room of their floor and steps forward when the player crosses (9,13)."),
    T("AlolaTower_Receptionist",
      ("RECEPTIONIST", "Welcome to the Trainer Tower! During the festival, the tower belongs to the Elite Four of "
                       "Alola."),
      ("RECEPTIONIST", "They're waiting on the second, fourth, sixth and eighth floors. The Professor is on the "
                       "roof. Good luck!")),
    T("AlolaMolayne_Meet",
      ("MOLAYNE", "Welcome to the tower! I'm Molayne of the Elite Four."),
      ("MOLAYNE", "Sophocles is my cousin, so I've heard a LOT about you. Most of it was about how you broke his "
                  "calculations.")),
    B("AlolaMolayne", "TRAINER_PW_ALOLA_MOLAYNE",
      "Let's test it properly, then!",
      "Impressive! Your team runs like a well-built machine.",
      "Three more floors. Olivia's next. She's been practicing."),
    T("AlolaMolayne_Reward",
      ("MOLAYNE", "Take the Steelium Z. A Steel-type Z-Move is a good thing to have when things get tough.")),
    T("AlolaOliviaE4_Meet",
      ("OLIVIA", "Back again! Last time you saw my Kahuna team. This time you're facing my real team, the Elite "
                 "Four one."),
      ("OLIVIA", "I haven't forgotten that loss. Not even a little.")),
    B("AlolaOliviaE4", "TRAINER_PW_ALOLA_OLIVIA_E4",
      "Let's see you crack this!",
      "Okay, you've officially crushed me twice. I'm keeping score.",
      "Two more. Don't let Acerola scare you this time."),
    T("AlolaAcerolaE4_Meet",
      ("ACEROLA", "Hi again! I'm on the Elite Four too, did you know? Bet you didn't!"),
      ("ACEROLA", "I brought my scariest ghosts this time. The REAL ones.")),
    B("AlolaAcerolaE4", "TRAINER_PW_ALOLA_ACEROLA_E4",
      "Ready? This time, no tricks. Okay, a few tricks.",
      "Aww. You're really good at this whole Trainer thing.",
      "Kahili's on the top floor. She's always talking about golf. Always."),
    T("AlolaKahili_Meet",
      ("KAHILI", "So you're the challenger. I'm Kahili, the last of the Elite Four."),
      ("KAHILI", "Like a good golf swing, a battle comes down to form. Stance, follow-through, focus."),
      ("KAHILI", "Everyone below me says your form is perfect. Let me see for myself.")),
    B("AlolaKahili", "TRAINER_PW_ALOLA_KAHILI",
      "Tee off whenever you're ready.",
      "A hole in one. Well played.",
      "The Professor is on the roof. He's been pacing for an hour."),
    T("AlolaKahili_Reward",
      ("KAHILI", "Take the Flyinium Z. Now go. The Professor has been waiting a long time for this.")),
]),

Scene("Kukui", "Trainer Tower roof, 13,8", [
    N("Kukui is standing at the edge of the roof with his back to the stairs, looking out over the islands. He turns "
      "around when the player steps onto the roof."),
    T("AlolaKukui_Before",
      ("KUKUI", "...There you are."),
      ("KUKUI", "You know, I've been standing up here watching the islands. I could see the Grunts running home. "
                "I could hear Hala laughing from three islands away."),
      ("KUKUI", "Every Captain. Every Kahuna. Guzma's whole crew. Plumeria. The Elite Four."),
      ("KUKUI", "All in one festival. Woo! {PLAYER}, you're incredible!"),
      ("KUKUI", "When I started the Pokémon League back in Alola, I did it for moments like this one."),
      ("KUKUI", "A Trainer, their Pokémon, and someone across the field who wants nothing more than to see what "
                "they can do."),
      ("KUKUI", "I've been dreaming about this battle since the moment we met in the plaza."),
      ("KUKUI", "So let's give these islands something to remember! No holding back, cousin!")),
    B("AlolaKukui", "TRAINER_PW_ALOLA_KUKUI",
      "Pokémon battles are the best lesson there is! Here comes mine!",
      "Yeah! Now THAT is what I call a Pokémon battle!",
      "I'm gonna be grinning about this one for a month."),
    T("AlolaKukui_Ribbon",
      ("KUKUI", "Woo... I gave it everything I had, and you still came out on top."),
      ("KUKUI", "{PLAYER}, as the one who set this challenge, I'm proud to name you Champion of the festival!"),
      ("KUKUI", "Here. The Champion Ribbon. Your Pokémon earned every bit of it."),
      (None, "{PLAYER}'s Pokémon received the Champion Ribbon!"),
      ("KUKUI", "And one more thing. A Z-Crystal for your partner's very own Z-Move. You two have earned that "
                "too.")),
]),

Scene("Hau — final battle", "Trainer Tower roof", [
    N("Right after Kukui's battle, the elevator dings. Hau bursts out, completely out of breath."),
    T("AlolaHau4_Before",
      ("HAU", "{PLAYER}! I ran up every single floor! Did you... did you win?"),
      ("KUKUI", "Ha! You're looking at the Champion of the festival, cousin."),
      ("HAU", "You did it! You beat the Professor! I knew it! I KNEW it!"),
      ("HAU", "Which means... you're the Champion. Which means... I get to be your very first challenger!"),
      ("HAU", "That's how it works in Alola. The new Champion has to defend the title right away."),
      ("HAU", "I've been thinking about this the whole trip. Every battle we had, I learned something."),
      ("HAU", "So this time, I'm gonna show you everything. Let's go, {HAU_STARTER}!")),
    B("AlolaHau4", "TRAINER_PW_ALOLA_HAU_4",
      "Everything I've got. Every single thing!",
      "...Man. That was the most fun I've ever had losing.",
      "Next festival, I'm coming for that title. For real this time!"),
    T("AlolaHau4_Ending",
      ("HAU", "Here. Gramps said to give you this if you won. And you won. A lot."),
      ("HAU", "It's the Aloraichium Z! Our Raichu's very own special move. Alola Raichu, I mean. The surfing "
              "one."),
      ("KUKUI", "Now THAT is how you end an Island Challenge!"),
      ("KUKUI", "Thanks for celebrating with us, {PLAYER}. The islands are better for having you on them.")),
]),
]
