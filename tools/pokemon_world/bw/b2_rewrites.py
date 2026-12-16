"""Pokémon World: later Unova's rewrites (docs/unova/later_unova_rewrites.md) -> src/data/b2_rewrites.h.

Black 2's scenes are written for a new Trainer from Aspertia; ours is a visitor who may have met the cast
(in Black, or in other regions) or be Black's own hero. A rewrite replaces one line of a zone's text file
when its condition holds (src/pw_met.c, PW_B2TextOverride): the first matching entry for a line wins, so
the hero's versions come before the known ones, and those before the stranger's.

Each entry names a few words of Black 2's own line (`expect`), so a wrong line number stops this script
instead of replacing the wrong line. Pages are separated by '|'; {PLAYER} is the player's name.

Run: GAME=b2 python3 tools/pokemon_world/bw/b2_rewrites.py (reads the Black 2 ROM in ~/roms/b2).
"""
import glob
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
os.environ['GAME'] = 'b2'
import import_bw as I  # noqa: E402

ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
OUT = os.path.join(ROOT, 'src', 'data', 'b2_rewrites.h')

# conditions (src/pw_met.c)
ALL, STRANGER, KNOWN, HERO, HERO_HOME, HERO_AWAY, NOT_HERO, ALL_REGION, N_KEPT = (
    'B2RW_ALL', 'B2RW_STRANGER', 'B2RW_KNOWN', 'B2RW_HERO', 'B2RW_HERO_HOME', 'B2RW_HERO_AWAY', 'B2RW_NOT_HERO',
    'B2RW_ALL_REGION', 'B2RW_N_KEPT')   # ALL_REGION: anyone, with the player's start region's name in {STR_VAR_3};
                                  # N_KEPT: the player let N keep Zekrom (FLAG_PW_N_KEPT_DRAGON)
NONE = 'CHAR_NONE'

# (zone, line, condition, character, expect, text)
R = [
    # ---- Aspertia City (zone 427) ----
    # script 7: Bianca at the outlook
    (427, 22, HERO, 'CHAR_BIANCA', 'My name is Bianca',
     "Oh! {PLAYER}! I can't believe you came back! It's me, Bianca!|"
     "I'm Professor Juniper's assistant now. Everyone's going to be so happy you're here!"),
    (427, 22, KNOWN, 'CHAR_BIANCA', 'My name is Bianca',
     "Oh! {PLAYER}! It really is you! It's been so long!|"
     "I'm Professor Juniper's assistant now, you know!"),
    (427, 22, STRANGER, 'CHAR_BIANCA', 'My name is Bianca',
     "Oh! My name is Bianca! I'm the assistant of Professor Juniper. I'm the one who called you!|"
     "By the way, I'm looking for a Trainer from far away. Are you {PLAYER}?"),
    (427, 23, KNOWN, 'CHAR_BIANCA', 'Oh, wait!', "Hee hee! You haven't changed a bit!"),
    (427, 24, KNOWN, 'CHAR_BIANCA', 'Oh, wait!', "Hee hee! You haven't changed a bit!"),
    (427, 26, HERO, 'CHAR_BIANCA', 'Will you help us complete the Pok',
     "Bianca: Professor Juniper says Pokémon have moved all over Unova in two years.|"
     "Will you help her with the Pokédex again?"),
    (427, 26, KNOWN, 'CHAR_BIANCA', 'Will you help us complete the Pok',
     "Bianca: I have a really important request! Pokémon have moved around so much in two years...|"
     "Will you help us complete the Pokédex again?"),
    (427, 26, STRANGER, 'CHAR_BIANCA', 'Will you help us complete the Pok',
     "Bianca: Nice to meet you! I have a really important request to ask you!|"
     "Will you help us complete the Unova Pokédex?"),
    (427, 31, HERO, NONE, 'Ta-daaa!',
     "Bianca: OK, then! Ta-daaa! Here! Someone new to travel with!"),
    (427, 31, ALL, NONE, 'Ta-daaa!',
     "Bianca: OK, then! Ta-daaa! A Pokémon from Unova, to welcome you! Pick your new partner!"),
    (427, 48, ALL, NONE, "so I'll give you this, too",
     "Bianca: Now, let me see your Pokédex... There! I put in everything we know about Unova's Pokémon now!"),
    (427, 50, ALL, NONE, 'You want to know what it does?',
     "Bianca: Professor Juniper wants you to visit a lot of places and meet all the Pokémon in the Unova region!"),
    # script 4: the neighbor, Hugh's sister and the Town Maps (the Running Shoes are skipped: bw_script.c)
    (427, 66, ALL, NONE, 'Mom: Oh! Nice to meet you!',
     "Neighbor: Oh! You must be Bianca, right? And this is the Trainer you were waiting for!|"
     "Welcome to Aspertia! Hee hee. Your new partner looks good with you!"),
    (427, 74, ALL, NONE, "Mom: That's a good idea!",
     "Neighbor: That's a good idea! Even if it is a single road to the ocean, having a Town Map is always nice!"),
    (427, 75, HERO, NONE, 'Just watching this makes me happy!',
     "Bianca: Aww, you guys! Just watching this makes me happy!|"
     "C'mon, we're headed for Route 19! I'll show you how Pokémon are caught these days... not that you need lessons!"),
    (427, 75, ALL, NONE, 'Just watching this makes me happy!',
     "Bianca: Aww, you guys! Just watching this makes me happy!|"
     "C'mon, we're headed for Route 19! I'll show you how Unova's Pokémon are caught these days!"),
    (427, 76, ALL, NONE, 'Bon voyage!',
     "Neighbor: Bon voyage! Take good care of your partner, and go see many different Pokémon and people!"),
    # script 28: the Pokémon Center
    (427, 122, ALL, NONE, "Your mom's really good",
     "The lady next door is really good at getting Pokémon to rest and making them feel better!"),
    # script 30: the neighbor on the phone with Juniper
    (427, 123, ALL, NONE, 'Why, Aurea Juniper!',
     "Oh, hi! Why, Aurea Juniper! It's been far too long! What can I do for you? ...|"
     "A Trainer from far away? Coming here, to Aspertia? Why, that's wonderful!"),
    (427, 124, ALL, NONE, "She's already here?",
     "What now? Bianca's already here? Oh, for Pete's sake. You never change!|"
     "OK! A big, green hat. Got it. I'll keep an eye out!"),
    # script 24: Cheren after the Gym
    (427, 94, HERO, 'CHAR_CHEREN', 'Bianca makes a good point.',
     "Cheren: Look who's back. Two years, {PLAYER}!|"
     "You don't need a lesson from me... but humor me. Bianca makes a good point. Let me tell you about Abilities and type matchups."),
    (427, 94, KNOWN, 'CHAR_CHEREN', 'Bianca makes a good point.',
     "Cheren: {PLAYER}... It's good to see you. I'm a Gym Leader now.|"
     "Bianca makes a good point, so let me tell you what I know about Abilities and type matchups."),
    # script 33: Hugh at the gate
    (427, 56, HERO, NONE, 'Um...who are you again?',
     "Bianca: Um...who are you again? {PLAYER} always introduces their friends!"),
    # script 25: after the League (Hugh never knew the player before Aspertia: no "again")
    (427, 113, HERO, NONE, 'Congrats on becoming the Champion!',
     "Oh! Almost forgot. Congrats on becoming the Champion!|"
     "...Bianca says it's not even your first time? Figures. I called it the day we met!"),

    # ---- Route 19 (zone 437) ----
    (437, 2, HERO, NONE, 'reminds me of that day on Route 1',
     "Bianca: This is just like that day on Route 1, isn't it? Except now I'm the one giving the Pokédex lecture! Ahem!"),
    (437, 2, KNOWN, 'CHAR_BIANCA', 'reminds me of that day on Route 1',
     "Bianca: This kinda reminds me of that day on Route 1... Oh! Not that you need a lesson!|"
     "But watch me, I've gotten really good!"),
    (437, 9, HERO, NONE, 'My name is Alder!',
     "{PLAYER}! The Trainer who stood up to N! Ha ha! Unova is lucky to have you back."),
    (437, 9, KNOWN, 'CHAR_ALDER', 'My name is Alder!',
     "Ha! {PLAYER}! I didn't expect to find you in this corner of Unova!"),
    (437, 10, HERO, NONE, 'And you are?', "It's me, Alder! You remember this old wanderer, don't you?"),
    (437, 10, KNOWN, 'CHAR_ALDER', 'And you are?', "Still traveling with your Pokémon, I see!"),
    (437, 10, STRANGER, 'CHAR_ALDER', 'And you are?', "And you are? ... ... Hmph! So you're {PLAYER}, from far away!"),
    (437, 11, HERO, NONE, 'fine-looking Pok',
     "Come, there are some youngsters who should see a real Trainer battle! Follow me!"),
    (437, 11, KNOWN, 'CHAR_ALDER', 'fine-looking Pok',
     "You don't need training from me. But there are some youngsters I'd like you to meet. Follow me!"),
    (437, 11, ALL, NONE, 'fine-looking Pok',
     "Your new partner is a fine-looking Pokémon! You've clearly walked a long road... but humor an old man. Follow me!"),
    # ---- Floccesy Town (zone 439) ----
    (439, 8, HERO, NONE, 'I could almost mistake you for someone else!',
     "Alder: Oh! It looks like you've delivered the Town Map to your friend! Hrm... I could almost mistake you for someone else!|"
     "...No, I know exactly who you are. Well then. Instead of training you, I would like you and your Pokémon to give me a hand!"),
    # ---- Route 20 (zone 446) ----
    (446, 12, HERO, NONE, 'Cheren sure knows a lot.',
     "Hugh: Cheren sure knows a lot. And he fought those Team Plasma thugs, too...|"
     "...Wait. Bianca said YOU fought Team Plasma too? Then you've definitely got my back!"),

    # ---- Castelia City ----
    (31, 4, HERO, NONE, 'Who are you?',
     "Hiya, {PLAYER}! Grandpa said you might come back! Looking for Team Plasma... again? OK! I'll help!"),
    (31, 4, KNOWN, 'CHAR_IRIS', 'Who are you?',
     "Hi there! Hey, I know you! You're {PLAYER}! Looking for Team Plasma? But they disbanded two years ago!|"
     "Whatever! You're having problems, so I'll help you out!"),
    (60, 8, ALL_REGION, NONE, "You're from Aspertia City?",
     "Where are you from? Really? You came all the way from {STR_VAR_3}? Welcome to Castelia!"),
    (495, 22, KNOWN, 'CHAR_BURGH', "I'm Burgh.",
     "Burgh: Yessir! One and the same! And there was no one suspicious beyond here!|"
     "Oh! And {PLAYER}! It's been an age. Still painting your own picture with Pokémon, I see."),
    (495, 25, HERO, NONE, 'other Gym Leaders fight Team Plasma',
     "Hugh: Huh... Didn't you all fight Team Plasma two years ago?|"
     "Burgh: We did. {PLAYER} did most of the fighting, though."),
    (488, 0, KNOWN, 'CHAR_BURGH', 'Good work back there in the sewers.',
     "Good work back there in the sewers. It's been a while since our last battle!|"
     "My Bug-type Pokémon remember you, and they've been scurrying with excitement! My ace is still Leavanny!|"
     "Well now... Let's get right to it!"),

    # ---- Nimbasa City, Route 5 ----
    (63, 0, KNOWN, 'CHAR_ELESA', 'Welcome to the main stage!',
     "Welcome back to the main stage! It's been two years, hasn't it? Let's see whose star shines brightest now!"),
    (63, 1, KNOWN, 'CHAR_ELESA', 'even more wonderful Trainer',
     "Well... Now, you... You're even more wonderful than I remembered. Your sweet fighting style swept me off my feet again! Take this!"),
    (62, 12, HERO, NONE, "it'll end up like it did two years ago",
     "Team Plasma: Wait, that's... It's THAT Trainer! It's going to be just like two years ago!"),
    (329, 63, HERO, NONE, 'You remind me of',
     "Battling you reminds me of when we left Nuvema together. That makes me excited about this Pokémon battle!"),
    (329, 65, HERO, NONE, 'I talked with',
     "We talked here before, remember? We all have our own brand of strength, people and Pokémon both.|"
     "The strength to make our dreams a reality, the strength to protect what we hold most dear..."),
    (329, 66, HERO, NONE, 'If I tell this story',
     "I was thinking about how I hope N can see the same thing... but during our battle, I came to understand something.|"
     "During his journey, N also saw what we saw. Thank you, {PLAYER}!"),

    # ---- Driftveil City ----
    (96, 18, HERO, NONE, 'Rood: My guest.',
     "Rood: My guest... no. You. You are the Trainer who stood before Lord N and Ghetsis two years ago.|"
     "Forgive me, but I must still see who you are now. In a Pokémon battle. Do you find this acceptable?"),
    (96, 21, HERO, NONE, 'Rood: If you',
     "Rood: You are the Trainer who stood before Lord N and Ghetsis two years ago.|"
     "Forgive me, but I must still see who you are now. In a Pokémon battle. Do you find this acceptable?"),
    (96, 23, HERO, NONE, 'I apologize for testing you.',
     "Rood: I apologize for testing you. Being former members of Team Plasma, we must deal with a lot... You, of all people, know why."),
    (104, 11, HERO, NONE, 'Could you please look after this',
     "As you can see, I can't do anything to thank you. Actually, I have a favor to ask of you.|"
     "Could you please look after this Zorua? It was my lord N's friend. I believe he would want it to travel with you."),
    (549, 0, ALL, NONE, 'was your mother working',
     "Oh? You're not from around here, are you? Welcome to Driftveil!"),
    (97, 0, KNOWN, 'CHAR_CLAY', 'Kept me waitin',
     "Harrumph! You again, kid? Two years and ya still got that look in yer eye! All right, let's see what ya can do!"),

    # ---- Mistralton City ----
    (107, 1, HERO, NONE, 'finally be able to talk to you in person',
     "{PLAYER}! My very first Pokédex holder, back in Unova! I'm so happy!"),
    (107, 1, KNOWN, 'CHAR_JUNIPER', 'finally be able to talk to you in person',
     "{PLAYER}! It's been ages! Thank you for helping with the Pokédex again!"),
    (107, 1, STRANGER, 'CHAR_JUNIPER', 'finally be able to talk to you in person',
     "It's nice to finally meet you in person! I'm Professor Juniper! Bianca told me all about the Trainer from far away!"),
    (107, 2, ALL, NONE, 'You accepted the Pok',
     "You took on the Pokédex and came all the way out here with your partners... Here, I'll evaluate your progress for you!"),
    (108, 1, KNOWN, 'CHAR_SKYLA', 'for the first time in quite a while',
     "You're an amazing Pokémon Trainer. For the first time since our battle two years ago, my Pokémon and I could fight with our full strength!|"
     "This is an official League Gym Badge. But this is just a stepping-stone."),

    # ---- Undella Town, Lacunosa Town ----
    (412, 7, ALL, NONE, "Aspertia's strongest", "OK, {PLAYER}! Let's see whose Pokémon are stronger!"),
    (412, 32, HERO, NONE, 'I take my leave',
     "Now that I've learned everything I wanted to know about the Abyssal Ruins, I take my leave.|"
     "You were my enemy two years ago, and you still are... but a worthwhile one. Adieu!"),
    (406, 37, HERO, NONE, 'remind me of that one from two years ago',
     "Zinzolin: You... You're THAT Trainer from two years ago! I should have known.|"
     "More important, we must continue our search. Like that scientist said, it might be in Opelucid City! We'll play with you again later!"),

    # ---- Opelucid City ----
    (121, 13, HERO, NONE, 'I am the Opelucid Pok',
     "Welcome back, {PLAYER}. Two years ago you showed me your strength here.|"
     "What I'm searching for now is a young Trainer who can show me a bright future, the way you and Iris have. Let me see how far you've come."),
    (121, 13, KNOWN, 'CHAR_DRAYDEN', 'I am the Opelucid Pok',
     "Welcome back, {PLAYER}. It's been a long time.|"
     "What I'm searching for now is a young Trainer who can show me a bright future. Perhaps you can show me that future, the way Iris has?"),
    (120, 52, HERO, NONE, "it's not your fault",
     "Drayden: Oh no! Ah! No! No, no, it's not your fault, {PLAYER}. Once again you've done more than anyone could ask. It's me who's let everybody down."),

    # ---- the Plasma Frigate, the Giant Chasm ----
    (552, 14, HERO, NONE, 'messed with us two years ago',
     "Team Plasma: Wait... It IS that Trainer from two years ago! Plasmaaaa!"),
    (552, 15, HERO, NONE, 'messed with us two years ago',
     "Team Plasma: Wait... It IS that Trainer from two years ago! Plasmaaaa!"),
    (604, 3, HERO, NONE, 'I have a memory that has continued to haunt me',
     "Ghetsis: YOU! The child who ruined everything two years ago! I have not forgotten that look in your eyes.|"
     "As a token of my... respect, I'll freeze you solid right here so you can watch my glorious ascent!"),
    (604, 43, HERO, NONE, 'not once, but TWICE',
     "Ghetsis: How can this be? I'm the creator of Team Plasma! I'm perfect!|"
     "And I've lost to YOU not once, but TWICE?!"),
    (604, 55, HERO, NONE, 'a certain Trainer and Alder',
     "On that day two years ago, you and Alder taught me something... By accepting different ideas, this world creates a chemical reaction...|"
     "So I met many different Pokémon and people and heard so much... And that's how my world quietly grew bigger..."),
    (604, 56, HERO, NONE, 'and Alder taught me something',
     "On that day two years ago, you and Alder taught me something... By accepting different ideas, this world creates a chemical reaction...|"
     "So I met many different Pokémon and people and heard so much... And that's how my world quietly grew bigger..."),

    # ---- the Pokémon League: the Elite Four (Black's hero battled them all) ----
    (140, 0, HERO, NONE, 'black dragon',
     "“There is one man who wanders the world with a black dragon Pokémon...” I'm writing about that day two years ago...|"
     "And you were there! Ah, it's you! I'm Shauntal. Shall we write the sequel?"),
    (140, 1, HERO, NONE, 'white dragon',
     "“There is one man who wanders the world with a white dragon Pokémon...” I'm writing about that day two years ago...|"
     "And you were there! Ah, it's you! I'm Shauntal. Shall we write the sequel?"),
    (141, 0, HERO, NONE, 'Grimsley of the Elite Four',
     "Ah, it's you. Two years ago my light was absorbed by yours. The odds are better this time, I hope.|"
     "I am Grimsley of the Elite Four, and I will fulfill my duty to be your opponent."),
    (142, 0, HERO, NONE, 'I am the No. 1 pupil',
     "We meet again, challenger. Two years ago you passed through this room. I have trained without rest since.|"
     "It is my intention to test you--to take you to the limits of your strength. Kiai!"),
    (143, 0, HERO, NONE, 'appeared when the flower opened up',
     "It's me who appeared when the flower opened up. Ah... You, again. I've been waiting two years for this.|"
     "What I look for in my opponent is superb strength... I'm counting on you!"),

    # ---- after the League: N ----
    (278, 18, HERO, NONE, 'reminded me of two years ago',
     "Battling you again... It's just like two years ago. But this time, I know you a little better."),
    (278, 32, HERO, NONE, "I'll search for that Trainer",
     "Go to Dragonspiral Tower. I was going to search for the Trainer I battled two years ago...|"
     "But I've found them. Thank you, {PLAYER}."),
    (278, 37, HERO, NONE, 'a Trainer I want to tell how I feel',
     "I will set off on another journey. There are still many Pokémon in the world I should talk to. And there was a Trainer I wanted to thank. Now I have."),
    (213, 10, HERO, NONE, 'Zekrom has recognized you',
     "N: Zekrom remembers you. It has recognized you as a hero once again! As a Trainer with a will strong enough to change the world!"),
    (213, 13, HERO, NONE, 'Reshiram has recognized you',
     "N: Reshiram remembers you. It has recognized you as a hero once again! As a Trainer with a will strong enough to change the world!"),
    # N's dragon left with him (src/bw_script.c, B2NDragon): no battle, so his first lines are skipped and this one
    # leads into his news of Kyurem
    (213, 16, N_KEPT, NONE, 'Go to the Giant Chasm',
     "N: You would leave my friend at my side? It came here to meet you, you know.|"
     "...Thank you, {PLAYER}. You let it choose its own path. That is the kind of Trainer you are.|"
     "I have something to tell you. Go to the Giant Chasm! Kyurem has returned. That's what my friend has told me."),

    # ---- Nuvema Town (family lines follow the start region) ----
    (390, 0, HERO_HOME, NONE, 'Welcome home, dear.', "Welcome home, dear! You're really home!"),
    (390, 1, HERO_HOME, NONE, 'Mistaking a visitor',
     "Look at you! Off to a far-away region, and back with a Champion's look in your eye!"),
    (390, 2, HERO_HOME, NONE, "You're", "You're staying for dinner, right?"),
    (390, 3, HERO_HOME, NONE, "You're", "You're staying for dinner, right?"),
    (390, 4, HERO_HOME, NONE, 'You look just like her!', "Of course you are!"),
    (390, 5, HERO_HOME, NONE, 'My eyes are actually quite sharp!', "Come now! Your room's just the way you left it!"),
    (390, 6, HERO_HOME, NONE, 'I know your mom!', "Rest your Pokémon here as long as you like!"),
    (390, 11, HERO_HOME, NONE, 'go on a journey to go find my child',
     "You'll go on another journey soon, won't you? Just remember to call your mother!"),
    (390, 4, ALL, NONE, 'You look just like her!', "Ah, no... My eyes must be playing tricks on me!"),
    (390, 5, ALL, NONE, 'My eyes are actually quite sharp!', "Ah, no... My eyes must be playing tricks on me!"),
    (390, 6, ALL, NONE, 'I know your mom!',
     "My child set off on a journey two years ago... It's nice to see young Trainers here. Your Pokémon are always welcome to rest!"),
    (392, 1, KNOWN, 'CHAR_BIANCA', "Bianca's Mom:",
     "Bianca's Mom: Oh, {PLAYER}! Bianca told me you were back! That daughter of mine looks at her Pokédex every chance she gets!"),
    (394, 2, HERO_HOME, NONE, "Cheren's Mom:",
     "Cheren's Mom: Oh my! {PLAYER}! Welcome back! Cheren's a Gym Leader now, did you hear?"),
    (394, 3, HERO_HOME, NONE, "Cheren's Mom:",
     "Cheren's Mom: Oh my! {PLAYER}! Welcome back! Cheren's a Gym Leader now, did you hear?"),
    (394, 2, HERO_AWAY, NONE, "Cheren's Mom:", "Cheren's Mom: Oh! {PLAYER}! Cheren told me you'd come back to Unova!"),
    (394, 3, HERO_AWAY, NONE, "Cheren's Mom:", "Cheren's Mom: Oh! {PLAYER}! Cheren told me you'd come back to Unova!"),
    (396, 0, HERO_HOME, NONE, 'Thanks for coming clear out here!',
     "Professor Juniper: Welcome home, {PLAYER}! How's my Pokédex holder? On that note..."),
    # ---- Accumula Town, Nacrene City ----
    (399, 2, HERO, NONE, 'Just like the Trainer from Nuvema',
     "Hey! It's you! The Trainer from Nuvema! I'm a Pokémon Trainer now, just like you!"),
    (17, 5, KNOWN, 'CHAR_LENORA', "Why, you're",
     "???: Why, it's {PLAYER}! It's been ages! You came all the way out here! Well now, which do you like better-- the Cover Fossil or the Plume Fossil?"),
    # ---- memory scenes that name Black's hero ----
    (317, 11, HERO, NONE, 'gathered right here',
     "One day... you, Cheren, and I all gathered right here and took the first step of our adventure. It's a very special spot."),
    (317, 14, HERO, NONE, 'put me in the mood',
     "Ha ha! That's what I said. Hey, while we're here, have a Pokémon battle with me! Talking about it put me in the mood for a Pokémon battle!"),
    (317, 15, HERO, NONE, "You're just like",
     "Tee-hee! You haven't changed a bit! Still so tough! OK! I just have to remember what I felt like back then and work hard, too! Thanks! See you!"),
    (77, 51, HERO, NONE, 'you seem a bit like', "Oh! You're the superstar from back then! I'm still your biggest fan!"),
    (77, 52, HERO, NONE, 'as wonderful an entertainer', "Oh! You're the superstar from back then! I'm still your biggest fan!"),
    # ---- Undella Bay, Cynthia's villa (zone 416): she may be met in Sinnoh or Black (docs/pw_cross_region_rewrites.md)
    (416, 1, KNOWN, 'CHAR_CYNTHIA', 'nice to meet you',
     "Oh! {PLAYER}! What a surprise to see you here in Unova!|"
     "I'm still a Pokémon Trainer with an insatiable curiosity for researching Pokémon myths."),
    (416, 1, STRANGER, 'CHAR_CYNTHIA', 'nice to meet you',
     "What's your name?|...|OK. I'll remember that!|{PLAYER}, nice to meet you.|I'm Cynthia.|"
     "I'm a Pokémon Trainer, too, like you. I have an insatiable curiosity for researching Pokémon myths."),
    (416, 3, KNOWN, 'CHAR_CYNTHIA', 'get to know each other',
     "We've battled before, haven't we?|Let's see how far we've both come.|Would you care to be my opponent?"),
]


def c_string(text):
    if '"' in text:
        sys.exit('straight double quote in %r: use \u201c \u201d (the string tool has no escape for it)' % text)
    s = text.replace('|', '\\p')
    return 'COMPOUND_STRING("%s")' % s


def main():
    rom = I.Rom(glob.glob(os.path.expanduser('~/roms/b2/*.nds'))[0])
    I.apply_game_names()
    story = rom.narc('a/0/0/3')
    files, lines = {}, {}
    out = ['// Generated by tools/pokemon_world/bw/b2_rewrites.py: later Unova\'s rewritten lines',
           '// (docs/unova/later_unova_rewrites.md). Do not edit; edit the script and re-run it.',
           '// {file (Black 2 text file), line, condition, character, text}: the first match for a line wins.', '']
    out.append('static const struct B2Rewrite sB2Rewrites[] =')
    out.append('{')
    bad = []
    for zone, line, cond, char, expect, text in R:
        if zone not in files:
            files[zone] = I.Zone(rom, zone).text
            lines[zone] = [I.text_plain(s) for s in I.decode_text(story[files[zone]])]
        t = lines[zone]
        orig = t[line].replace('\n', ' ') if line < len(t) else ''
        if expect not in orig:
            bad.append('zone %d line %d: expected %r in %r' % (zone, line, expect, orig[:80]))
        out.append('    {%d, %d, %s, %s, %s},   // zone %d' % (files[zone], line, cond, char, c_string(text), zone))
    out.append('};')
    if bad:
        sys.exit('\n'.join(bad))
    with open(OUT, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(out) + '\n')
    print('wrote %s: %d rewrites' % (OUT, len(R)))


if __name__ == '__main__':
    main()
