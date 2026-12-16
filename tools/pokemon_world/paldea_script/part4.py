# Pokémon World: the Paldea story in later Unova - Part 4, Geeta's challenge (the Paldean Gyms and League).
# See part1.py for the beat types. Written from the owner's design (2026-12-15).

from .beats import N, T, B, Scene

PART = "Part 4 — Geeta's challenge"
INTRO = ("Unlocks once the Paldea story (Parts 1-3, FLAG_PW_PALDEA_DONE) is finished and the player is Unova's "
         "Champion (later Unova's League beaten, FLAG_PW_UNOVA2_CLEAR). Professor Juniper calls and asks the player "
         "to visit her lab in Nuvema Town, where Paldea's Champion, Geeta, is waiting. She has brought Paldea's "
         "eight Gym Leaders to help keep Unova steady after the Paldean Pokémon got loose, and spread them through "
         "the towns of Unova from Striaton to Opelucid. Each one gives the player a Paldean badge for a win, in any "
         "order; none of them is thrilled to be here. With all eight, Geeta sends the player to Unova's Pokémon "
         "League, where Rika runs a Champion Assessment, Paldea's Elite Four wait in Unova's four rooms, and Geeta "
         "waits in the Champion's room. Finishing Part 4 (FLAG_PW_PALDEA_LEAGUE_DONE) is needed before the Unova "
         "Shadow story unlocks.")

LEVELS = ("Levels: the Gym Leaders can be battled in any order, so all eight use one band, Lv 72-75 with the ace at "
          "Lv 76. The Elite Four use Lv 78-81, Geeta Lv 82-85. Every Paldean Gym Leader, Elite Four member and "
          "Geeta Terastallizes their ace, as in Scarlet and Violet. Other gimmicks for them are open (see the "
          "Black 2 gimmick plan).")

SCENES = [
Scene("Nuvema Town — a call from Juniper", "Anywhere in later Unova", [
    N(LEVELS),
    N("Trigger: the first time the player enters any town or route with FLAG_PW_PALDEA_DONE and FLAG_PW_UNOVA2_CLEAR "
      "set. The Xtransceiver rings [sound: phone]."),
    T("PaldeaLeague_Call",
      ("JUNIPER", "{PLAYER}! It's Professor Juniper! Congratulations on becoming Champion!"),
      ("JUNIPER", "Listen, could you come to my lab in Nuvema Town? There's someone here who'd very much like "
                  "to meet you. She came a long way!")),
    N("VAR_PW_PALDEA_LEAGUE becomes 1."),
]),

Scene("Nuvema Town — Juniper's lab", "Nuvema Town, Professor Juniper's lab", [
    N("Trigger: enter the lab with VAR_PW_PALDEA_LEAGUE 1. Juniper stands by her desk beside a tall woman in a "
      "dark suit with a long coat over her shoulders: Geeta."),
    T("PaldeaLeague_Juniper",
      ("JUNIPER", "{PLAYER}! You made it! Thank you for coming."),
      ("JUNIPER", "This is Geeta. She's the Champion of the Paldea region, and the head of its Pokémon League.")),
    T("PaldeaLeague_Geeta",
      ("GEETA", "A pleasure, {PLAYER}. I'm Geeta, Top Champion of Paldea and chairwoman of its League."),
      ("GEETA", "I came because of the shipment to Blueberry Academy. Paldean Pokémon loose in another region is a "
                "Paldean responsibility. I intend to see that Unova stays stable."),
      ("GEETA", "I've also heard a great deal about you. Nemona speaks of very little else. A Trainer who can stand "
                "firm against Nemona is a Trainer I want to see for myself.")),
    T("PaldeaLeague_Plan",
      ("GEETA", "So. Paldea's eight Gym Leaders came with me. They're spread out across Unova, from Striaton City "
                "to Opelucid City, helping wherever they're needed."),
      ("GEETA", "I'll tell each of them to give you a badge if you can beat them. Any order you like."),
      ("GEETA", "And if you collect all eight, I'll have a special surprise waiting for you."),
      ("JUNIPER", "She won't tell me what it is either. I tried!"),
      ("GEETA", "Then it will be a surprise for both of you. I look forward to hearing about your progress.")),
    N("Geeta leaves the lab. VAR_PW_PALDEA_LEAGUE becomes 2; the eight Gym Leaders appear in their towns. The "
      "Badge Case gains a Paldea page (graphics/badge_case/paldea.png), filled in badge by badge like every other "
      "region's."),
]),

Scene("Striaton City — Katy", "Striaton City, the Striaton Restaurant", [
    N("Katy (Bug) helps in the Striaton Restaurant's kitchen, an apron over her clothes, a tray of pastries in "
      "her hands. Cilan, Chili and Cress hover nearby, tasting."),
    T("PaldeaKaty_Hello",
      ("KATY", "Oh, hello there, sweetie! You must be {PLAYER}. Geeta said you'd come by."),
      ("KATY", "I run a bakery back home, you know. So when Geeta said Unova needed help, here I am, baking for "
               "a restaurant in a town I'd never heard of."),
      ("KATY", "Not that I mind the baking. I mind that my own shop's been closed all week. Geeta doesn't "
               "really ask, does she? She just sort of... decides."),
      ("KATY", "Well! A battle will cheer me up. Let's see what you've got!")),
    B("PaldeaKaty", "TRAINER_PW_PALDEA_KATY", "Gym Leader Katy (Bug)",
      "Don't let my Bug Pokémon's sweet looks fool you, now!",
      "Oh my! Well, you're a sweet treat of a Trainer!",
      "Here's your Bug Badge. And a pastry, for the road."),
    N("Katy's team: Lokix, Spidops, Forretress, Heracross, Galvantula and Ursaring (ace, Tera Bug)."),
    T("PaldeaKaty_Badge",
      (None, "{PLAYER} received the Bug Badge from Katy!"),
      ("KATY", "Now, if you see Geeta, tell her my oven back home misses me.")),
]),

Scene("Nacrene City — Brassius", "Nacrene City, the warehouse studios", [
    N("Brassius (Grass) stands in one of Nacrene's old warehouse studios, in front of a sculpture of vines and "
      "scrap metal that reaches the ceiling."),
    T("PaldeaBrassius_Hello",
      ("BRASSIUS", "Ah! A visitor! Behold, my newest work: Displacement! Paldea's Pokémon, carried across a sea, "
                   "taking root in a new land!"),
      ("BRASSIUS", "Unova's artists have been very kind. This city understands art, which is more than I can say "
                   "for the woman who dragged me here."),
      ("BRASSIUS", "She said, and I quote, “Bring something useful.” Useful! I am an artist!"),
      ("BRASSIUS", "...Forgive me. You came for a battle. Then let us make art of it!")),
    B("PaldeaBrassius", "TRAINER_PW_PALDEA_BRASSIUS", "Gym Leader Brassius (Grass)",
      "Now! Let us paint this battlefield green!",
      "Magnificent! A masterpiece, even in defeat!",
      "Take the Grass Badge. You've earned it, artist."),
    N("Brassius's team: Arboliva, Breloom, Lilligant, Scovillain, Tsareena and Sudowoodo (ace, Tera Grass)."),
    T("PaldeaBrassius_Badge",
      (None, "{PLAYER} received the Grass Badge from Brassius!"),
      ("BRASSIUS", "I shall stay a while longer. Lenora has offered me a wall in her museum. Geeta can wait.")),
]),

Scene("Castelia City — Larry", "Castelia City, an office building on the main street", [
    N("Larry (Normal) sits on a bench outside an office building, tie loosened, eating a bowl of noodles."),
    T("PaldeaLarry_Hello",
      ("LARRY", "Hm? Oh. You're {PLAYER}. The boss told me about you."),
      ("LARRY", "I'm Larry. Gym Leader. Also Elite Four. Also the League's office worker. Now also Unova's "
                "paperwork department, apparently."),
      ("LARRY", "Three days of forms about escaped Pokémon. In a city full of skyscrapers. I don't even get my "
                "favourite restaurant here."),
      ("LARRY", "But the boss says battle you, so I'll battle you. Let's keep it simple.")),
    B("PaldeaLarry", "TRAINER_PW_PALDEA_LARRY_GYM", "Gym Leader Larry (Normal)",
      "Nothing fancy. Just a normal battle.",
      "Well. That was a lot of work.",
      "Here's the Normal Badge. Paperwork's done. You're welcome."),
    N("Larry's team: Komala, Dudunsparce, Oinkologne, Indeedee, Lopunny and Staraptor (ace, Tera Normal)."),
    T("PaldeaLarry_Badge",
      (None, "{PLAYER} received the Normal Badge from Larry!"),
      ("LARRY", "Overtime, in another region. No extra pay. Classic boss.")),
]),

Scene("Nimbasa City — Iono", "Nimbasa City, in front of the Musical Theater", [
    N("Iono (Electric) streams in front of the Musical Theater, a phone drone hovering by her head, a small crowd "
      "watching."),
    T("PaldeaIono_Hello",
      ("IONO", "Heeey, chat! Look who just walked into frame! It's {PLAYER}! Say hi to the stream!"),
      ("IONO", "So Geeta's got me here filming “safety tips about Paldean Pokémon” for Unova. Very educational. "
               "Very sponsored. Very much not my idea."),
      ("IONO", "Okay, okay, chat's getting bored. You know what fixes that? A battle! Live! Ready?")),
    B("PaldeaIono", "TRAINER_PW_PALDEA_IONO", "Gym Leader Iono (Electric)",
      "Your eyeballs are MINE! Let's get this stream going!",
      "Nooo! Chat, did you see that?! Okay, that was good content.",
      "The Electric Badge, live on stream! Smile for the camera!"),
    N("Iono's team: Kilowattrel, Bellibolt, Luxray, Electrode (Hisuian), Rotom and Mismagius (ace, Tera Electric)."),
    T("PaldeaIono_Badge",
      (None, "{PLAYER} received the Electric Badge from Iono!"),
      ("IONO", "Views are through the roof! Maybe Unova's not so bad. Don't tell Geeta I said that.")),
]),

Scene("Driftveil City — Kofu", "Driftveil City, the market", [
    N("Kofu (Water) argues happily with a Driftveil market seller over a crate of fish."),
    T("PaldeaKofu_Hello",
      ("KOFU", "Look at this! Unova's fish! Different seas, different flavours! Magnificent, magnificent!"),
      ("KOFU", "Hm? You're {PLAYER}! Geeta's newest favourite! I'm Kofu, Cascarrafa's Gym Leader!"),
      ("KOFU", "Geeta sent me to check that the Paldean Water Pokémon weren't eating all of Unova's fish. And they "
               "aren't! So now I'm buying fish. Lots of fish. With my own money, mind you!"),
      ("KOFU", "Enough! A battle, fresh off the boat!")),
    B("PaldeaKofu", "TRAINER_PW_PALDEA_KOFU", "Gym Leader Kofu (Water)",
      "Fresh, fresh, fresh! Let's make waves!",
      "Ohhh! Washed right off the cutting board!",
      "The Water Badge! Fresh, like today's catch!"),
    N("Kofu's team: Veluza, Wugtrio, Clawitzer, Dondozo, Palafin and Crabominable (ace, Tera Water)."),
    T("PaldeaKofu_Badge",
      (None, "{PLAYER} received the Water Badge from Kofu!"),
      ("KOFU", "Now I need a bigger boat home. Geeta is NOT paying for it. Magnificent!")),
]),

Scene("Mistralton City — Ryme", "Mistralton City, by the road to Celestial Tower", [
    N("Ryme (Ghost) leans against the wall by the road to Celestial Tower, headphones on, nodding to a beat only "
      "she can hear. Ghostly lights drift up from the tower behind her."),
    T("PaldeaRyme_Hello",
      ("RYME", "Yo. {PLAYER}. Heard you're coming through. Name's Ryme."),
      ("RYME", "Geeta sent me to that tower. Said the ghosts might be restless with Paldean Pokémon around."),
      ("RYME", "They aren't restless. They're vibing. Best crowd I've had all year. Still didn't want to fly "
               "halfway across the world to find that out."),
      ("RYME", "This is a double battle, baby. Two on two. Keep up with the beat!")),
    B("PaldeaRyme", "TRAINER_PW_PALDEA_RYME", "Gym Leader Ryme (Ghost)",
      "Drop the beat! Let's go!",
      "Yo, that flow was FIRE. Respect.",
      "The Ghost Badge. Wear it loud."),
    N("Double battle. Ryme's team: Banette, Mimikyu, Houndstone, Spiritomb, Ceruledge and Toxtricity (ace, Tera "
      "Ghost)."),
    T("PaldeaRyme_Badge",
      (None, "{PLAYER} received the Ghost Badge from Ryme!"),
      ("RYME", "Tell Geeta I'm writing a track about this trip. She's not gonna like the lyrics.")),
]),

Scene("Icirrus City — Grusha", "Icirrus City, by the frozen marsh", [
    N("Grusha (Ice) stands at the edge of the frozen marsh, scarf pulled up over his mouth, watching a group of "
      "Paldean Cetoddle slide across the ice."),
    T("PaldeaGrusha_Hello",
      ("GRUSHA", "...You're {PLAYER}. Geeta's guest. I'm Grusha."),
      ("GRUSHA", "Some Paldean Ice Pokémon ended up here. They liked the cold, so I'm keeping an eye on them."),
      ("GRUSHA", "Honestly, it's the only part of this trip that makes sense. Geeta could've sent anyone. She "
                 "sent everyone."),
      ("GRUSHA", "Let's battle. I'll keep it cool. Try to keep up.")),
    B("PaldeaGrusha", "TRAINER_PW_PALDEA_GRUSHA", "Gym Leader Grusha (Ice)",
      "Don't freeze up on me.",
      "...That was cool. Really.",
      "The Ice Badge. Take care of it."),
    N("Grusha's team: Frosmoth, Beartic, Cetitan, Weavile, Glaceon and Altaria (ace, Tera Ice)."),
    T("PaldeaGrusha_Badge",
      (None, "{PLAYER} received the Ice Badge from Grusha!"),
      ("GRUSHA", "...Unova's snow is good. Don't tell Geeta. She'll make me come back.")),
]),

Scene("Opelucid City — Tulip", "Opelucid City, the plaza", [
    N("Tulip (Psychic) sits at a folding table in the plaza with a mirror and a makeup case, touching up a "
      "nervous Trainer's face before a battle."),
    T("PaldeaTulip_Hello",
      ("TULIP", "There. Beautiful. Your Pokémon will see the confidence in your face."),
      ("TULIP", "Oh, {PLAYER}. Geeta's described you. She was right about your eyes, at least."),
      ("TULIP", "I'm here to keep the Trainers of Unova calm, she said. Calm, while their region fills with "
                "strange Pokémon. So I've been doing makeup. People feel braver with a good face on."),
      ("TULIP", "It's not what I'd call a holiday. Shall we battle? I'd like to see your true colours.")),
    B("PaldeaTulip", "TRAINER_PW_PALDEA_TULIP", "Gym Leader Tulip (Psychic)",
      "Let me show you how beautiful my Pokémon can be.",
      "Gorgeous. Truly. Not a smudge on you.",
      "The Psychic Badge. It suits you."),
    N("Tulip's team: Farigiraf, Gardevoir, Espathra, Gallade, Hatterene and Florges (ace, Tera Psychic)."),
    T("PaldeaTulip_Badge",
      (None, "{PLAYER} received the Psychic Badge from Tulip!"),
      ("TULIP", "Do tell Geeta I said hello. Or don't. She'll see it on my face anyway.")),
]),

Scene("All eight badges — Geeta calls", "Anywhere in Unova", [
    N("Trigger: right after the eighth Paldean badge. The Xtransceiver rings."),
    T("PaldeaLeague_GeetaCall",
      ("GEETA", "{PLAYER}. Geeta here. My Gym Leaders tell me you've beaten every one of them."),
      ("GEETA", "Some of them even sounded impressed. That's rarer than you'd think."),
      ("GEETA", "Come to Unova's Pokémon League. Your surprise is ready.")),
    N("VAR_PW_PALDEA_LEAGUE becomes 3. The Paldean Gym Leaders go home, except where a later scene still needs them."),
]),

Scene("Pokémon League — Iris at the gate", "Unova's Pokémon League, outside the entrance", [
    N("Trigger: arrive at the Pokémon League with VAR_PW_PALDEA_LEAGUE 3. Iris bounces on her heels by the door."),
    T("PaldeaLeague_Iris",
      ("IRIS", "{PLAYER}! You're here! Hee hee hee!"),
      ("IRIS", "I'm not supposed to tell you anything. But there's something really, REALLY special set up inside "
               "today. Just for you!"),
      ("IRIS", "Go on! Go in! I can't stand waiting!")),
]),

Scene("Pokémon League — the Champion Assessment", "Unova's Pokémon League, the centre chamber", [
    N("Inside, the centre chamber has a desk in the middle. Behind it sits Rika, of Paldea's Elite Four, a "
      "clipboard in front of her."),
    T("PaldeaExam_Hello",
      ("RIKA", "Well, look who it is. {PLAYER}! I'm Rika, of Paldea's Elite Four."),
      ("RIKA", "Geeta set all of this up specially for you. Your very own Paldean Champion Assessment."),
      ("RIKA", "First, an interview. Answer honestly and you'll do just fine. Have a seat!")),
    N("Each question is a choice menu. A wrong answer to questions 1-4 fails the interview; question 5 has no "
      "wrong answer."),
    T("PaldeaExam_Q1",
      ("RIKA", "Let's start easy. What's your name?")),
    N("Choices: {PLAYER} / two other names (the Paldea rival names Florian or Juliana, whichever doesn't match the "
      "player)."),
    T("PaldeaExam_Q2",
      ("RIKA", "And where are you from?")),
    N("Choices: four regions, one of them the player's start region (PW_GetStartRegion). Correct: the start region."),
    T("PaldeaExam_Q3",
      ("RIKA", "Which Paldean Gym Leader gave you your last badge?")),
    N("Choices: four of the eight leaders, including the one beaten last (VAR_PW_PALDEA_LAST_GYM). Correct: that one."),
    T("PaldeaExam_Q4",
      ("RIKA", "Which Pokémon did Nemona give you, on the Castelia piers?")),
    N("Choices: Sprigatito, Fuecoco, Quaxly. Correct: the one in VAR_PW_PALDEA_STARTER."),
    T("PaldeaExam_Q5",
      ("RIKA", "Last one. What matters most to you, as a Trainer?")),
    N("Choices: My Pokémon / Winning / My friends / Getting stronger. Any answer passes; Rika's reply changes "
      "with it (one line each, below)."),
    T("PaldeaExam_A5Pokemon",
      ("RIKA", "Your Pokémon. Good answer. That's what the best Champions all say.")),
    T("PaldeaExam_A5Winning",
      ("RIKA", "Winning! Honest, at least. Nemona would approve.")),
    T("PaldeaExam_A5Friends",
      ("RIKA", "Your friends. That's sweet. They clearly think the world of you.")),
    T("PaldeaExam_A5Stronger",
      ("RIKA", "Getting stronger. That never stops, does it? Good.")),
    N("Fail (a wrong answer to questions 1-4):"),
    T("PaldeaExam_Fail",
      ("RIKA", "Hmm. That's not quite what I have written down here."),
      ("RIKA", "Sorry, sweetie, that's a fail. Take a breather outside and come back when you're ready. The "
               "interview will be right here.")),
    N("Fade out; the player is standing outside the League entrance. Entering again starts the interview over."),
    N("Pass:"),
    T("PaldeaExam_Pass",
      ("RIKA", "And... that's a pass! Congratulations, {PLAYER}!"),
      ("RIKA", "You may now challenge Paldea's Elite Four. Four rooms, four of us. Then Geeta herself."),
      ("RIKA", "And one of those rooms is mine. So I'll see you again very soon. Good luck!")),
    N("Fade out and in. Rika is gone from the desk. Each of the four Elite Four rooms now holds a member of "
      "Paldea's Elite Four in place of Unova's: Shauntal's room, Poppy; Grimsley's room, Rika; Caitlin's room, "
      "Hassel; Marshal's room, Larry. They can be faced in any order, as in Unova. VAR_PW_PALDEA_LEAGUE becomes 4."),
]),

Scene("Pokémon League — Paldea's Elite Four", "Unova's Pokémon League, the four rooms", [
    T("PaldeaE4_Rika",
      ("RIKA", "Told you I'd see you soon! Interviews are my day job. Battling is the fun part."),
      ("RIKA", "Let's see how you dig yourself out of this one!")),
    B("PaldeaE4Rika", "TRAINER_PW_PALDEA_RIKA", "Elite Four Rika (Ground)",
      "Let's get our hands dirty!",
      "Ha! You really dug deep there.",
      "Go on. The others are waiting."),
    N("Rika's team (the owner's): Donphan, Hippowdon, Camerupt, Toedscruel, Gastrodon and Clodsire (ace, Tera Ground)."),
    T("PaldeaE4_Poppy",
      ("POPPY", "Hiii! I'm Poppy! I'm the youngest Elite Four in all of Paldea!"),
      ("POPPY", "Geeta said I could come on a trip if I was good. So now I get to battle you! Yay!")),
    B("PaldeaE4Poppy", "TRAINER_PW_PALDEA_POPPY", "Elite Four Poppy (Steel)",
      "I'm gonna win! You'll see!",
      "Waaah! You're so strong! That's so cool!",
      "Next time I'll win for sure!"),
    N("Poppy's team (the owner's): Magnezone, Copperajah, Corviknight, Bronzong, Orthworm and Tinkaton (ace, Tera Steel)."),
    T("PaldeaE4_Larry",
      ("LARRY", "...Yeah. It's me again."),
      ("LARRY", "Gym Leader in Castelia. Elite Four here. Same guy, different Pokémon. Don't ask how many jobs "
                "the boss gives me.")),
    B("PaldeaE4Larry", "TRAINER_PW_PALDEA_LARRY_E4", "Elite Four Larry (Flying)",
      "Let's get this over with. Normally.",
      "Twice in one week. That's a lot of losing.",
      "Go see the boss. I'm going to get noodles."),
    N("Larry's team (the owner's): Staraptor, Drifblim, Tropius, Talonflame, Gyarados and Flamigo (ace, Tera Flying)."),
    T("PaldeaE4_Hassel",
      ("HASSEL", "Ah, the young Trainer everyone speaks of. I am Hassel. I teach art at the academy."),
      ("HASSEL", "Each battle is a painting, and each Pokémon a stroke of the brush. Show me yours. I'll try "
                 "not to weep.")),
    B("PaldeaE4Hassel", "TRAINER_PW_PALDEA_HASSEL", "Elite Four Hassel (Dragon)",
      "Let us create something unforgettable!",
      "Oh... Oh, it's beautiful. I'm weeping. Forgive me.",
      "Go. The Champion awaits you."),
    N("Hassel's team (the owner's): Noivern, Dragalge, Dragonite, Haxorus, one more to confirm (dark green, in the owner's chart) and Baxcalibur (ace, Tera Dragon)."),
    N("After all four: the Champion's room opens, as it does in Unova."),
]),

Scene("Pokémon League — Geeta", "Unova's Pokémon League, the Champion's room", [
    N("Geeta stands where Iris would, her coat over her shoulders."),
    T("PaldeaChamp_Speech",
      ("GEETA", "{PLAYER}. Welcome. You've come a long way, and through a great many of my people."),
      ("GEETA", "I've run Paldea's League for years. I've watched hundreds of Trainers walk through doors like "
                "that one. Most are strong. Very few are ready."),
      ("GEETA", "Strength isn't the whole test. A Champion has to carry a region. Its people. Its Pokémon. Its "
                "trouble, when trouble comes."),
      ("GEETA", "You've already carried some of Unova's. Now show me you can carry a Champion's weight."),
      ("GEETA", "I am Geeta, Top Champion of Paldea. Let's begin.")),
    B("PaldeaChampGeeta", "TRAINER_PW_PALDEA_GEETA", "Top Champion Geeta",
      "Show me everything you have.",
      "...Splendid. Truly splendid.",
      "You are everything they said. More, even."),
    N("Geeta's team (the owner's): Salamence, Gallade, Dondozo, two more to confirm (a blue-and-white and a yellow Pokémon in the owner's chart) and Kingambit (ace, Tera Dark). [music: Scarlet and "
      "Violet's Top Champion theme if available, else the strongest Champion theme in the game.]"),
    T("PaldeaChamp_After",
      ("GEETA", "Well. I set out to test you, and you've tested me instead."),
      ("GEETA", "Normally this is where I'd add your name to Paldea's records. But this is Unova's League, and "
                "Unova's Hall of Fame. I won't write over it with my little game."),
      ("GEETA", "Still, I won't send you home with nothing. Your Pokémon have earned this.")),
    N("Every Pokémon in the party gets the Paldea Champion Ribbon (a new ribbon; its icon is "
      "graphics/modern/ribbons/gen8_9/Paldea_Champion_Ribbon_IX.png)."),
    T("PaldeaChamp_Ribbon",
      (None, "{PLAYER}'s Pokémon received the Paldea Champion Ribbon!"),
      ("GEETA", "As far as Paldea is concerned, you're a Champion. Should you ever visit, my door is open."),
      ("GEETA", "And if you'd like a rematch, I've asked Unova's League to keep our rooms ready. Talk to the "
                "attendant by the entrance.")),
    N("FLAG_PW_PALDEA_LEAGUE_DONE is set; no Hall of Fame entry is recorded. Fade out: the player is outside the "
      "League entrance. Iris is there again, asking how it went."),
    T("PaldeaChamp_Iris",
      ("IRIS", "Well? Well?! You beat her, didn't you? I knew it! Hee hee!"),
      ("IRIS", "Now you've got to battle me next. Don't forget about Unova's Champion!")),
]),

Scene("Pokémon League — choosing a League", "Unova's Pokémon League, by the entrance", [
    N("From now on, the attendant by the League entrance asks which League to take on. The choice holds until "
      "changed (VAR_PW_LEAGUE_MODE: 0 Unova, 1 Paldea). With Paldea chosen, the four rooms hold Paldea's Elite Four "
      "and the Champion's room holds Geeta; no interview the second time."),
    T("PaldeaLeague_Attendant",
      ("ATTENDANT", "Welcome to the Pokémon League! Which League would you like to challenge today?")),
    N("Choices: Unova's League / Paldea's League / Never mind."),
    T("PaldeaLeague_AttendantUnova",
      ("ATTENDANT", "Unova's League it is. Iris and the Elite Four are waiting for you!")),
    T("PaldeaLeague_AttendantPaldea",
      ("ATTENDANT", "Paldea's League it is. Geeta and her Elite Four are waiting for you!")),
]),

Scene("Notes — sprites, items and flags", "-", [
    N("Sprites needed: Geeta, Rika, Poppy, Hassel, and the eight Gym Leaders (Katy, Brassius, Iono, Kofu, Larry, "
      "Ryme, Tulip, Grusha): front sprites and overworlds. Larry's one set covers both of his roles."),
    N("Badges and ribbon: the eight Paldean badges go in the one Badge Case, on its new Paldea page "
      "(graphics/badge_case/paldea.png, the owner's art); the Paldea Champion Ribbon."),
    N("Flags and variables: VAR_PW_PALDEA_LEAGUE (0 locked, 1 called, 2 badges open, 3 all eight, 4 exam passed); "
      "FLAG_PW_PALDEA_BADGE_KATY ... _GRUSHA (one per badge); VAR_PW_PALDEA_LAST_GYM (for the interview); "
      "FLAG_PW_PALDEA_LEAGUE_DONE (Geeta beaten: needed for the Unova Shadow story); VAR_PW_LEAGUE_MODE."),
]),
]
