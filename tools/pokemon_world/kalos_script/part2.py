# Pokémon World: the Kalos update - Part 2, the Goldenrod Royale. Format: see part1.py.

from .beats import N, T, B, Scene

PART = "Part 2 — The Goldenrod Royale"
INTRO = ("Fifty one-time Royale Trainers, two per rank from Z to B, levels 45 to 60 (spots: kalos/plan.py ROYALE). "
         "Beating both Trainers of a rank ranks the player up; the Royale Card buzzes and the rank-up message "
         "shows. Each win pays BP. The Royale needs the Radio Tower freed, so its Trainers never meet Team "
         "Rocket's takeover; several of them remember it. Team MZ calls at about Rank P (Lida), Rank H (Naveen) "
         "and on reaching Rank A ({FRIEND}). Trainer classes are suggestions; teams mix Johto and Kalos "
         "Pokémon, and from Rank J up each Trainer has one Mega Evolution.")

RANKUP = [
    N("After the second Trainer of a rank: the Royale Card buzzes [ShakeScreen, 1 frame, tiny] and a jingle "
      "plays [music: Z-A's rank-up jingle (MUS_STREAM_ZA_RANK_UP), then the map's music again]. {RANK} is the new rank."),
    N("The player pulls out the Card and looks at it [walk in place, facing down]."),
    T("KalosRoyale_RankUp",
      (None, "The Royale Card is buzzing!"),
      (None, "Congratulations! {PLAYER} is now Rank {RANK}!")),
    T("KalosRoyale_RankUpMega",
      (None, "The Royale Card is buzzing!"),
      (None, "Congratulations! {PLAYER} is now Rank {RANK}!"),
      (None, "From here on, Royale Trainers may Mega Evolve. A note in the Card says: Watch their Pokémon, not "
             "their stone. -K")),
    T("KalosRoyale_CardCheck",
      (None, "ROYALE CARD. Rank {RANK}. Royale Trainers are waiting all over Goldenrod.")),
]

SCENES = [
Scene("Rank-ups", "everywhere in the Royale", RANKUP),

Scene("Ranks Z to S — Goldenrod's streets", "GoldenrodCity_Hns", [
    N("Sixteen Trainers on the streets. Each one turns to face the player with [emote !] on sight, like any "
      "Trainer, but the Royale Trainers also strike a short pose first: one step back, one step forward "
      "(NEW movement script, shared)."),
    N("Shared Royale staging: street Trainers stroll a 2-tile range between battles [wander]; "
      "Underground and warehouse Trainers stand still but look around [face changes]. After a battle "
      "each Trainer takes a step back and gives a short bow [step back, walk in place] before the After"
      " line."),
    B("RoyaleZ1", "TRAINER_PW_ROYALE_Z_1", "Youngster Tobin (Rank Z, 34,9)",
      "Rank Z! Day one! Me too! Everybody's Rank Z on day one, that's what the flyer said!",
      "Day one's over, I guess.",
      "My mom says I can stay in the Royale if I keep my grades up. I'm doing a lot of math in my head "
      "during battles now. It's not helping either thing."),
    B("RoyaleZ2", "TRAINER_PW_ROYALE_Z_2", "Lass Delphine (Rank Z, 21,14)",
      "I came from Lumiose on the same boat as Team MZ! I'm going to be the first Rank A in Johto. Sorry!",
      "Well, maybe the second Rank A.",
      "Back home, the Royale was at night, in fenced-off zones with floodlights. Here it's just... "
      "people on street corners. I think I like it better. It feels like everybody's invited."),
    B("RoyaleY1", "TRAINER_PW_ROYALE_Y_1", "Fisherman Hollis (Rank Y, 36,16)",
      "I fish off the Goldenrod pier every morning. The Royale said anybody could join. Didn't say I had to "
      "stop fishing first!",
      "Hooked, landed, and thrown back. That's me.",
      "Forty years on that pier. I've seen this city burn bright and go dark and burn bright again. "
      "Never seen it this excited about a card, though."),
    B("RoyaleY2", "TRAINER_PW_ROYALE_Y_2", "Beauty Anaïs (Rank Y, 42,15)",
      "In Lumiose there is a café on every corner. In Goldenrod there is a Royale Trainer on every corner. "
      "I prefer cafés. But here we are.",
      "Charming. In a rough sort of way.",
      "If you see a café in this city that serves a proper crème, you will tell me. Yes? "
      "That is the price of my defeat."),
    B("RoyaleX1", "TRAINER_PW_ROYALE_X_1", "Bug Catcher Ossie (Rank X, 10,23)",
      "I won the Bug-Catching Contest three times! Okay, I won it once! Okay, I was in it!",
      "Bugs are still the best. That's not changing.",
      "A lady from Kalos told me about a Pokémon called Vivillon. Its wings look different depending on "
      "where in the world it grew up. I want one from every place. All of them. I've started a list."),
    B("RoyaleX2", "TRAINER_PW_ROYALE_X_2", "Taxi Driver Remy (Rank X, 27,24)",
      "I drive a cab in Lumiose. Twenty years. The company sent me here to see if Goldenrod needs cabs.",
      "Pulled over. Fair enough.",
      "Goldenrod doesn't need cabs. Everybody here rides a bike or takes the Magnet Train. "
      "I'm going to write that in my report. Then I'm going to stay a few more weeks anyway."),
    B("RoyaleW1", "TRAINER_PW_ROYALE_W_1", "Gentleman Hargreave (Rank W, 36,22)",
      "Ah, a challenger. Shall we? I do so dislike rushing a good battle.",
      "Splendid. Absolutely splendid.",
      "I watched the Radio Tower from my window the week Team Rocket held it. A whole city holding its "
      "breath. It is very good to hear people shouting about battles again instead."),
    N("Mae and Bea step forward together and hop [walk 1, jump in place, both], one finishing the "
      "other's line."),
    B("RoyaleW2", "TRAINER_PW_ROYALE_W_2", "Twins Mae & Bea (Rank W, 46,23)",
      "We're Rank W! W for... We! We're a team! That's two of us!",
      "W is also for Whoops.",
      "Mae wants to be Rank A. Bea wants to open a bakery. We decided we can do both. Maybe a bakery "
      "for Rank A Trainers! Only Rank A can buy the cinnamon rolls!"),
    B("RoyaleV1", "TRAINER_PW_ROYALE_V_1", "Cooltrainer Saoirse (Rank V, 24,31)",
      "I've been watching you climb. Rank V already? Not bad. Let's see if it's real.",
      "It's real. Fine.",
      "Everybody wants to know if they're good. The Royale just tells you, two Trainers at a time. "
      "No speeches, no trophies. I like that it doesn't lie."),
    B("RoyaleV2", "TRAINER_PW_ROYALE_V_2", "Pokéfan Gertrude (Rank V, 19,34)",
      "My Pokémon are my grandchildren. My grandchildren are also my grandchildren, but they're at school.",
      "Oh! Oh, that was lovely. Well done, dear.",
      "My late husband used to take me to the Radio Tower for the Lucky Number Show every Friday. "
      "He never won once. Not once in thirty years. I play it every Friday still. For him."),
    B("RoyaleU1", "TRAINER_PW_ROYALE_U_1", "Rich Boy Lucien (Rank U, 44,27)",
      "My father owns three buildings in Lumiose. He sent me here to learn 'humility'. I'll learn it by "
      "winning.",
      "I... see. So that's humility. It's awful.",
      "Don't tell my father you beat me. Actually, do. He'd probably be pleased. That's even worse."),
    B("RoyaleU2", "TRAINER_PW_ROYALE_U_2", "Hiker Bruno-Jean (Rank U, 47,35)",
      "I walked from Ecruteak for this. Walked! The Royale's the only thing worth walking that far for, "
      "except mountains.",
      "Well. I'll walk home slower.",
      "I climbed with Grant once, the Rock-type Gym Leader from Cyllage. Real climber, that one. He said "
      "the wall always wins in the end, so you'd better enjoy the climb. Never forgot it."),
    B("RoyaleT1", "TRAINER_PW_ROYALE_T_1", "Picnicker Clementine (Rank T, 27,38)",
      "Have you eaten? You look like you haven't eaten. Battle first, then I'll feed you.",
      "Okay, you definitely ate.",
      "My picnic basket has a Kalos half and a Johto half. Rice balls on this side, galettes on that side. "
      "Nobody's allowed to say which is better. That's the rule of the basket."),
    B("RoyaleT2", "TRAINER_PW_ROYALE_T_2", "Musician Fennimore (Rank T, 37,39)",
      "I play guitar outside the Game Corner. The Royale gives me a crowd. Let's give 'em a show!",
      "Big finish. Not mine, though.",
      "There's a song they play on the radio here at night. Slow, sort of sad. Everybody in Goldenrod "
      "knows it. Nobody knows the name. I've been asking for a week. It's driving me up the wall."),
    B("RoyaleS1", "TRAINER_PW_ROYALE_S_1", "Ace Trainer Isolde (Rank S, 33,38)",
      "Rank S. From here on, people stop treating it like a festival. Ready?",
      "Mm. You're not treating it like a festival either.",
      "Down there, in the Underground, the Royale gets serious. Dark corners, tight tunnels, no room to "
      "back up. Be ready to fight where you stand."),
    B("RoyaleS2", "TRAINER_PW_ROYALE_S_2", "Veteran Augustin (Rank S, 34,43)",
      "Young people climb ranks. Old people remember when there weren't any ranks. Show me what's changed.",
      "Ha! Everything's changed. Good.",
      "I battled the Dragon's Den elder once, in Blackthorn, back when he still battled. He'd have loved this. "
      "He always said a Trainer who only fights for titles stops growing the day they get one."),
]),

Scene("Ranks R to O — the Underground", "GoldenrodCity_UndergroundEntrance_Hns, _UndergroundTunnel_Hns", [
    N("The tunnel is dim; the Royale Trainers here wait in the light of the old lamps. [darkness: none; "
      "the existing lighting.]"),
    B("RoyaleR1", "TRAINER_PW_ROYALE_R_1", "Supernerd Wendell (Rank R, Underground entrance 8,5)",
      "I've calculated your odds of winning. They're good. I'm battling you anyway. For science.",
      "Odds confirmed. Annoyingly.",
      "Did you know the Underground's lights run off the same circuit as the Radio Tower's? When the Rockets "
      "took the tower, the whole tunnel flickered for a week. I wrote a paper on it. Nobody read it."),
    B("RoyaleR2", "TRAINER_PW_ROYALE_R_2", "Skater Margaux (Rank R, Underground entrance 19,5)",
      "Lumiose has the best skating in the world. Goldenrod has these stairs. I've made it work.",
      "Wiped out. Okay. Okay. I'm good.",
      "Korrina skated past me in the station yesterday and said 'nice form!' I haven't stopped smiling. "
      "It's a problem. People think something's wrong with me."),
    B("RoyaleQ1", "TRAINER_PW_ROYALE_Q_1", "Psychic Ondine (Rank Q, tunnel 3,31)",
      "I knew you'd come down these stairs. I didn't know when. That part's always the hard part.",
      "I knew that, too. It still stings.",
      "There's a woman in Kalos who reads the stars over Anistar City. Olympia. She told my mother once that "
      "every road loops back eventually. I keep waiting to see where mine does."),
    B("RoyaleQ2", "TRAINER_PW_ROYALE_Q_2", "Burglar Sly (Rank Q, tunnel 2,28)",
      "Don't look at me like that. I'm reformed! I'm a Royale Trainer now! I have a card and everything!",
      "Robbed! Ha! ...Sorry. Old joke.",
      "When the Rockets were in charge, they ran half of this tunnel. I knew some of 'em. Not proud of it. "
      "Most of them just wanted somewhere to belong. Funny where that takes you."),
    B("RoyaleP1", "TRAINER_PW_ROYALE_P_1", "Black Belt Kenzo (Rank P, tunnel 3,22)",
      "In the dark, you can't watch your opponent's hands. You have to feel the fight. Let's feel it!",
      "Felt that. Deeply.",
      "The Mahogany Gym Leader trains under waterfalls in winter. I tried it. Once. My Machamp had to carry "
      "me home. All four arms. It wasn't my finest hour."),
    B("RoyaleP2", "TRAINER_PW_ROYALE_P_2", "Dancer Céleste (Rank P, tunnel 3,19)",
      "Lida from Team MZ and I went to the same dance school! She's better than me. Don't tell her I said so.",
      "Missed my cue. Again.",
      "Lida practised every night after class until the caretaker kicked her out. Then she practised on the "
      "street. Then the police kicked her out. Then she joined Team MZ. I think about that a lot."),
    B("RoyaleO1", "TRAINER_PW_ROYALE_O_1", "Ruin Maniac Ezra (Rank O, tunnel 2,14)",
      "I came to Johto for the Ruins of Alph. I stayed for the Royale. Don't tell the university.",
      "Unearthed. Me. I'm the artefact now.",
      "In Kalos there's a story about a weapon, three thousand years old, that ended a war in one flash. "
      "The professors say it's a myth. I've been to Geosenge Town. I've seen the stones. It isn't a myth."),
    B("RoyaleO2", "TRAINER_PW_ROYALE_O_2", "Ace Trainer Bastien (Rank O, tunnel 10,12)",
      "Two more ranks and you're in the Department Store. That's where the real money Trainers are. "
      "Let's see if you're ready.",
      "You're ready. Great. Wonderful. Go away.",
      "Upstairs, the Trainers have sponsors. Quasartico pays for their Mega Stones. Makes 'em proud. "
      "Makes 'em careless, too."),
]),

Scene("A call from Lida", "Pokégear, after the first Rank P win", [
    N("The Pokégear rings [Pokégear ring]. Lida, out of breath; footsteps and traffic in the background."),
    T("KalosCall_Lida",
      ("LIDA", "{PLAYER}! Hi! It's Lida! Are you busy? You're probably busy. This'll be quick!"),
      ("LIDA", "I found a better bakery. Near the Underground. The croissants are actually good. Like, REALLY "
               "good. I'm telling everyone. I'm telling you first, because you're my favourite."),
      ("LIDA", "Also, I heard you're Rank P already! The whole room cheered. Naveen sort of nodded, which for "
               "Naveen is cheering."),
      ("LIDA", "Hey... can I say something weird? When I watch you battle, you never hesitate. I always "
               "hesitate. Half a beat. I've been working on it for years."),
      ("LIDA", "My teacher says you can't learn to stop hesitating. You can only learn to keep dancing anyway. "
               "So that's what I'm doing!"),
      ("LIDA", "Okay, that's all! Go win! Bring me a croissant if you pass the bakery! Bye!")),
]),

Scene("Ranks N to L — the Department Store", "GoldenrodCity_DepartmentStore_1F/Basement/6F/7F_Hns", [
    B("RoyaleN1", "TRAINER_PW_ROYALE_N_1", "Socialite Ophélie (Rank N, Dept. Store 1F 19,8)",
      "Shopping and battling. The two great sports. Shall we?",
      "Returned, like a bad purchase.",
      "Naveen, from Team MZ, made my sister's wedding dress. He wouldn't take money. He asked to watch the "
      "first dance instead. Strange young man. Wonderful dress."),
    B("RoyaleN2", "TRAINER_PW_ROYALE_N_2", "Worker Drago (Rank N, basement 9,8)",
      "I stack boxes down here eight hours a day. Battling's my break. Don't waste it!",
      "Break's over. Back to boxes.",
      "The Rockets came through this basement when they took the tower. Hid stuff in the warehouse behind the "
      "Underground. We found some of it last month. Lab gear. Nobody's said what it was for."),
    B("RoyaleM1", "TRAINER_PW_ROYALE_M_1", "Scientist Hiroko (Rank M, basement 19,13)",
      "I work at Quasartico's Goldenrod office. I designed the Royale Card's chip. Let's test it.",
      "Test complete. Results: humbling.",
      "The old Quasartico built machines to control Mega Evolution. That went... badly. Very badly. "
      "{FRIEND} has us building things that help people instead. It's slower. It's better."),
    B("RoyaleM2", "TRAINER_PW_ROYALE_M_2", "Artist Ludovic (Rank M, 6F 8,10)",
      "I'm painting every Royale battle this week. Yours will be the centrepiece. Strike a pose!",
      "Oh, that's the painting. That moment. Don't move!",
      "In Lumiose they say Prism Tower is the heart of the city. Here it's the Radio Tower. I've painted it "
      "forty times. It looks different every time. Or I do."),
    B("RoyaleL1", "TRAINER_PW_ROYALE_L_1", "Ace Trainer Rosalind (Rank L, 6F 23,9)",
      "One more rank and the Royale goes underground again. Deep. Win here and you've earned it.",
      "Earned it. Ugh. Fine.",
      "The Trainers down in the warehouse are different. They don't do it for fun. "
      "Some of them used to be Rockets. Some of them are still deciding what they are now."),
    B("RoyaleL2", "TRAINER_PW_ROYALE_L_2", "Ace Trainer Corentin (Rank L, roof 10,7)",
      "Up here you can see the whole city. Good place for a battle. Good place to lose one, too.",
      "Good view, anyway.",
      "The best Royale Trainer in Lumiose was a quiet kid who never talked about it. {HERO}, Team MZ. "
      "Everyone's heard of them, nobody's beaten them. They say they're in Goldenrod now..."),
]),

Scene("Rank K — the Game Corner", "GoldenrodCity_GameCorner_Hns", [
    N("The Game Corner's noise drops to half volume during these battles [music: SE volume down]."),
    B("RoyaleK1", "TRAINER_PW_ROYALE_K_1", "Gambler Sauveterre (Rank K, 15,11)",
      "Everything's a game of chance. Except the Royale. I hate that about the Royale.",
      "Rigged! ...No, it wasn't. That's the problem.",
      "At the slots, you lose because the machine's built that way. In a battle, you lose because "
      "the other person was better. I don't know which one feels worse. I keep checking."),
    N("Bibi tumbles in: a fast spin on the spot [face left, up, right, down, fast] and a bow [walk in "
      "place]."),
    B("RoyaleK2", "TRAINER_PW_ROYALE_K_2", "Clown Bibi (Rank K, 8,11)",
      "Ta-da! Every battle is a performance! Today's performance: a terrible tragedy! For you!",
      "A tragedy! For me! The audience weeps!",
      "I used to perform in Lumiose's plazas. Then the Rogue Megas came and the crowds stopped coming. "
      "Team MZ fixed that. Now I'm here, making the same jokes to new people. Best job in the world."),
]),

Scene("Ranks J to F — the switch room and the warehouse", "GoldenrodCity_UndergroundSwitches_Hns, _UndergroundStorage_Hns", [
    N("The switch room is where Team Rocket's hideout was. The Royale Trainers here are quieter. "
      "From here on, each one Mega Evolves one Pokémon: [Mega Evolution, the battle's own animation]. "
      "The first time, the RankUpMega message has already warned the player."),
    B("RoyaleJ1", "TRAINER_PW_ROYALE_J_1", "Ace Trainer Valentin (Rank J, switches 6,3)",
      "Rank J. This is where the Mega Stones come out. Don't blink.",
      "Blinked. Lost. Lesson learned.",
      "My Mega Stone came from Shalour. Korrina's grandfather blessed it himself. I'm not sure I deserve it "
      "yet. I keep battling until I'm sure."),
    N("Pell is standing exactly where a Rocket guard used to stand. On seeing the player he snaps to "
      "attention out of habit [jump in place], then catches himself [emote ...]."),
    B("RoyaleJ2", "TRAINER_PW_ROYALE_J_2", "Ex-Grunt Pell (Rank J, switches 15,3)",
      "I used to guard this room. Team Rocket. Uniform and everything. Now I'm guarding it for the Royale.",
      "Lost here twice now. Different reasons.",
      "You came through this room during the takeover. You probably don't remember me. I was standing right "
      "where I'm standing now. I thought my life was over. It sort of was. The new one's better."),
    B("RoyaleI1", "TRAINER_PW_ROYALE_I_1", "Cooltrainer Aurélie (Rank I, switches 20,3)",
      "In Lumiose I saw a Rogue Mega Absol tear a street apart. I swore I'd learn to stand in front of one. "
      "Practise on me.",
      "Steady. You stayed steady.",
      "Rogue Megas aren't evil. They're Pokémon in too much pain to think. The first time I saw {HERO} calm "
      "one down, I cried. I don't know why I'm telling you this."),
    B("RoyaleI2", "TRAINER_PW_ROYALE_I_2", "Black Belt Tetsuo (Rank I, switches 31,5)",
      "This floor's metal. You hear everything. Every step, every breath. Let's make some noise!",
      "Loud! And over!",
      "Chuck, from Cianwood, says the sea teaches patience. I've been to his Gym. He shouted the whole time. "
      "I think the sea's still working on him."),
    B("RoyaleH1", "TRAINER_PW_ROYALE_H_1", "Ace Trainer Ysolde (Rank H, switches 28,13)",
      "Rank H. Halfway through the alphabet, more or less. How does it feel?",
      "It feels like you're winning.",
      "I asked {FRIEND} once why the Royale counts backwards, Z to A. The answer was: because everybody starts "
      "at the end of something. I've been thinking about that for a year."),
    B("RoyaleH2", "TRAINER_PW_ROYALE_H_2", "Engineer Brossard (Rank H, warehouse 6,4)",
      "I'm clearing out what the Rockets left in this warehouse. Taking a break to battle. Helps me think.",
      "Thought about it. Still lost.",
      "Most of what they left here was ordinary. Crates, radios. One crate had a Mega Stone in it, cracked "
      "right through. Korrina took it. She held it like it was hurt."),
]),

Scene("A call from Naveen", "Pokégear, after the first Rank H win", [
    N("The Pokégear rings. Naveen never calls; the number shows as the room's. A long silence first."),
    T("KalosCall_Naveen",
      ("NAVEEN", "...It's Naveen. {FRIEND} said I should call you. I said I don't call people. "
                 "{FRIEND} took my sketchbook until I did."),
      ("NAVEEN", "I'm making you a jacket. For when you reach Rank A. I'm not asking. It's happening."),
      ("NAVEEN", "I need to know something first. When you battle, which arm do you throw with?"),
      ("NAVEEN", "...Don't answer. I already know. I watched. I just wanted to hear you think about it."),
      ("NAVEEN", "I don't like battling. Too fast. Everything's over before you've understood it."),
      ("NAVEEN", "But you battle like someone who's paying attention. To your Pokémon. To the other Trainer. "
                 "I didn't know it could look like that. It's... worth drawing."),
      ("NAVEEN", "That's all. Don't tell Lida I called. She'll make it a whole thing.")),
]),

Scene("Ranks G to B — the warehouse and the Radio Tower", "GoldenrodCity_UndergroundStorage_Hns, _RadioTower_2F-5F_Hns", [
    B("RoyaleG1", "TRAINER_PW_ROYALE_G_1", "Veteran Marguerite (Rank G, warehouse 11,13)",
      "I fought Team Flare, back in Kalos. I fought the Rogue Megas. I can fight a Champion. Come on.",
      "...Good. You hit like you mean it.",
      "You know what Team Flare wanted? A world with only the right people in it. And they decided who was "
      "right. Every time someone tells you that, run."),
    B("RoyaleG2", "TRAINER_PW_ROYALE_G_2", "Ace Trainer Desmond (Rank G, warehouse 11,16)",
      "My family's run the warehouse for three generations. The Rockets took it from my father. "
      "I'm taking it back. One battle at a time.",
      "It's still mine. Even when I lose.",
      "My father won't come down here anymore. Says it smells like that year. I bring him photos of the "
      "Royale battles instead. He likes those. He says it smells like a different year in the photos."),
    B("RoyaleF1", "TRAINER_PW_ROYALE_F_1", "Ex-Executive Sabine (Rank F, warehouse 20,9)",
      "You beat the Rockets in the Radio Tower, didn't you? I was upstairs. I heard you coming.",
      "Same result as last time. I'm almost relieved.",
      "I don't ask anyone to forgive me. I ask to battle. That's all I'm good for. It's a start."),
    N("Rafferty hurries out from behind the booth [walk] with a microphone, turns to an imaginary "
      "audience [face down], then to the player."),
    B("RoyaleF2", "TRAINER_PW_ROYALE_F_2", "DJ Rafferty (Rank F, Radio Tower 2F 7,7)",
      "Live on air from the Radio Tower: the Goldenrod Royale! And the Champion's here! Folks, turn it up!",
      "And THAT'S the Champion, folks! Wow!",
      "We broadcast the Royale every evening now. The Lumiose stations carry it too. Somebody in Kalos is "
      "listening to us right now. Hi, Kalos!"),
    B("RoyaleE1", "TRAINER_PW_ROYALE_E_1", "Radio Producer Ines (Rank E, 2F 19,11)",
      "When the Rockets had this floor, I was locked in the supply closet for two days. Never again. "
      "Now nobody locks me anywhere. Battle!",
      "Out of time. Cut to commercial.",
      "You know what I did in the closet? I wrote a show. Two whole seasons. In my head. "
      "We're making it next year. It's about a girl who opens every locked door in a city."),
    B("RoyaleE2", "TRAINER_PW_ROYALE_E_2", "Ace Trainer Leonid (Rank E, 3F 16,5)",
      "Rank E. Four ranks to go. This is where most people stop. Let's see if you're most people.",
      "You're not most people.",
      "After Rank B there's no more Royale Trainers. Then it's Team MZ. That's how it worked in Lumiose, "
      "anyway. Everybody who got that far ended up battling {HERO}."),
    B("RoyaleD1", "TRAINER_PW_ROYALE_D_1", "Psychic Corvin (Rank D, 3F 23,10)",
      "Something's wrong with the air in Goldenrod tonight. Can't you feel it? Like a door, about to open.",
      "...The door's still closed. For now.",
      "I keep hearing laughter. High, like a child's. Coming from nowhere. Probably nothing. "
      "Probably. Keep your eyes open around the crossroads."),
    B("RoyaleD2", "TRAINER_PW_ROYALE_D_2", "Ace Trainer Fiora (Rank D, 4F 15,5)",
      "I made Rank D in Lumiose in a month. Took me three here. Johto Trainers fight different. You especially.",
      "Different, and better. Fine.",
      "In Lumiose, the Royale was born out of the Rogue Megas. Trainers had to get strong fast, or the city "
      "fell. Here, people battle because they want to. It's nicer. It's softer. Don't let it make you soft."),
    B("RoyaleC1", "TRAINER_PW_ROYALE_C_1", "Ace Trainer Gideon (Rank C, 4F 15,11)",
      "I've been Rank C for six months. Six months! Let's see if you get stuck here too.",
      "Not stuck. Noted.",
      "Every rank above C, people stop talking about their teams and start talking about their partners. "
      "Took me six months to work out why. I think I just did."),
    B("RoyaleC2", "TRAINER_PW_ROYALE_C_2", "Veteran Colette (Rank C, 4F 28,9)",
      "I knew AZ. In Lumiose. He used to sit in the hotel lobby and watch the street. Every day. Every year.",
      "He'd have liked watching that.",
      "He once told me the hardest thing isn't fighting. It's what you do afterwards with the rest of your "
      "life. I think about that every time I win. I think about it more when I lose."),
    B("RoyaleB1", "TRAINER_PW_ROYALE_B_1", "Ace Trainer Séverine (Rank B, 5F 28,10)",
      "Rank B. The last two Royale Trainers in Goldenrod. We drew lots for these spots. I won. Lucky me.",
      "...Lucky you.",
      "One more. And then they're coming for you. Team MZ. Every one of them. Enjoy it. It's an honour."),
    N("Maximilien walks out to the middle of the floor [walk 2] to meet the player halfway."),
    B("RoyaleB2", "TRAINER_PW_ROYALE_B_2", "Ace Trainer Maximilien (Rank B, 5F 25,12)",
      "Last Royale Trainer in Goldenrod. If you beat me, you're Rank A. If you don't, I am.",
      "...That's it, then. Rank A. Congratulations. Really.",
      "When I started, I wanted to be Rank A more than anything. Now I just want to see what you do with it. "
      "That's a strange feeling. I think it might be growing up."),
]),

Scene("Rank A", "Pokégear, then Team MZ's room", [
    N("After RoyaleB2 the Card buzzes a long time [ShakeScreen, longer] and gold confetti falls on the "
      "player [FLDEFF_SPARKLE, several, recoloured gold]. Then the Pokégear rings: {FRIEND}."),
    T("KalosRoyale_RankA",
      (None, "The Royale Card is buzzing!"),
      (None, "Congratulations! {PLAYER} is now Rank A! There are no more Royale Trainers in Goldenrod."),
      (None, "...The Card has one more line, in handwriting: Come home. -MZ")),
    T("KalosCall_Friend",
      ("{FRIEND}", "RANK A! {PLAYER}! I'm screaming! Lida is screaming! Naveen is... nodding very hard!"),
      ("{FRIEND}", "You did the whole Royale. Z to A. In Goldenrod! Our first Rank A outside Lumiose!"),
      ("{FRIEND}", "Come back to the room. Right now. Please. Everyone's here. And {HERO}..."),
      ("{FRIEND}", "...Just come back. {HERO} has something to say. I think. It's {HERO}. It might just be a "
                   "nod.")),
    N("The room. Everyone stands; Naveen holds a folded jacket. Lida claps the second the player appears "
      "[emote !!] [emote heart]."),
    T("KalosRankA_Room",
      N("Lida rushes the player [walk, fast] and spins them round (both [face left, up, right, down])."),
      ("LIDA", "Rank A! Rank A! I brought croissants! I ate two on the way! There are still four!"),
      N("Naveen steps up [walk], holds the jacket against the player's shoulders [walk in place], then "
        "pulls it back [step back]."),
      ("NAVEEN", "Here. Try it on. ...No. Don't. Not yet. Keep it for when it matters."),
      (None, "Naveen handed over a jacket in Lumiose gold and Goldenrod blue. The left sleeve is cut slightly "
             "looser than the right."),
      N("Naveen taps the left sleeve [walk in place, slow]."),
      ("NAVEEN", "Throwing arm."),
      N("Korrina skates a lap of the room [walk, fast, round the table] and stops by the player [emote "
        "!!]."),
      ("KORRINA", "Z to A without a single Mega of your own! That's insane! That's amazing! I'm so proud and I "
                  "didn't even do anything!"),
      N("{FRIEND} steps into the middle of the room [walk]; everyone turns to face {FRIEND} [face, "
        "all]."),
      ("{FRIEND}", "In Lumiose, the Royale ends one way. Every Rank A gets one more battle."),
      ("{FRIEND}", "{HERO}?")),
    N("{HERO} steps away from the wall. Floette rises from the windowsill and settles on {HERO}'s shoulder. "
      "The room goes quiet. [music: fade]"),
    T("KalosRankA_Hero",
      ("{HERO}", "I've been watching your battles. All fifty."),
      N("{HERO} walks slowly across the room [walk, slow, 3 tiles] and stops in front of the player."),
      ("{HERO}", "In Lumiose, I battled Rogue Megas because nobody else could. I never got to battle someone "
                 "just because I wanted to see who'd win."),
      ("{HERO}", "I want to. With you."),
      N("{HERO} turns to the window, towards the Department Store [face the window], then back to the "
        "player [face player]."),
      ("{HERO}", "The Department Store roof. Tonight. Bring everything."),
      N("{FRIEND} fans their face with the report [walk in place, fast]."),
      ("{FRIEND}", "That's the most words {HERO} has said in a month. You should be honoured. I'm honoured. "
                   "I'm emotional.")),
    N("{HERO} leaves first. When the player leaves the house, it's night in the scene's light "
      "[palette tint, night] whatever the clock says. The scene continues outside (Part 3)."),
]),

Scene("The room after Rank A", "Team MZ's room, idle lines once Rank P / H / A is reached", [
    N("Lida finishes a spin at the mirror before answering [face left, up, right, down]."),
    T("KalosRoom_LidaRankP",
      ("LIDA", "Croissant report: the bakery near the Underground is the one. Don't look at me. I'm a "
               "professional.")),
    N("Naveen gets up when spoken to and steers the player one tile into the window's light [player: "
      "walk 1], then sits again [walk]."),
    T("KalosRoom_NaveenRankH",
      ("NAVEEN", "Stand there. No, there. In the light. ...Thank you. That's the sleeve sorted.")),
    T("KalosRoom_KorrinaRankJ",
      ("KORRINA", "The warehouse Trainers with Mega Stones... some of them are good. Really good. "
                  "One of them cried when I said so. Mega Evolution's like that. It shows you who you are."),
      ("KORRINA", "Sometimes you don't like it. Sometimes it's the best day of your life.")),
    T("KalosRoom_FriendRankA",
      ("{FRIEND}", "The board wants a graph of your Royale. I'm going to give them a graph that's just a line "
                   "going up. Straight up. No notes.")),
]),
]
