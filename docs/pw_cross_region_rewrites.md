# Characters met in more than one region: rewritten lines

Pokémon World's player is one person across every region, so a character can be met in two regions, or met again in a later version of the same region (FireRed's Kanto, then the later Kanto three years on; Black's Unova, then Black 2's). Their introductions and some other scenes assumed a first meeting, or a past only their own game's hero had. This doc lists every such scene that is rewritten, with the new lines.

All of it is built. The lines come from `tools/pokemon_world/cross_region_lines.py`, which writes `src/data/pw_cross_region_lines.h` and this doc; `src/pw_met.c` picks the version. Black 2's rewrites (Cynthia among them) are in `docs/unova/later_unova_rewrites.md`. Edit the script and re-run it to change a line.

## How a version is picked

- **Met before** uses the met flags (`include/constants/pw_met.h`): a character counts as met once a scene that introduces them has played, or once the story shows it (their badge, their region's League, the opening of the region the player started in).
- **No Johto badges**: the later Kanto's scenes assume the player came from Johto. Someone who went straight from FireRed's Kanto to the later Kanto (the time skip) hasn't.
- **Not met yet**: the first meeting keeps its line (or gets a fixed one) and marks the character met, so the next region knows.
- Where a character can be met in several places, the reunion line doesn't say where.

Conditions are checked top to bottom; the first that holds wins. "Original" means the line is unchanged.

## Later Kanto: Brock, Pewter Gym

Heart & Soul's Brock meets a stranger "from Johto". A FireRed veteran beat him three years ago; a player who never went to Johto isn't from there.

- **Met before (`CHAR_BROCK`)** — `PewterCity_Gym_Hns_Text_Brock_Intro`

  > BROCK: Well, well! {PLAYER}! It's been three years, hasn't it?
  > You were the first TRAINER to really shake my GYM.
  > I'm still BROCK, the PEWTER GYM LEADER. And my ROCK-type POKéMON have only grown tougher.
  > Come on! Show me how much you've grown!

- **No Johto badges (didn't come through Johto)** — `PewterCity_Gym_Hns_Text_Brock_Intro`

  > BROCK: Wow, it's not often that we get a challenger from so far away.
  > I'm BROCK, the PEWTER GYM LEADER.
  > I'm an expert on ROCK-type POKéMON.
  > My POKéMON are impervious to most physical attacks. You'll have a hard time inflicting any damage.
  > Come on!


## Later Kanto: Misty, Route 25 and Cerulean Gym

Misty spots "Johto Gym badges" and meets the player as a stranger.

- **Met before (`CHAR_MISTY`)** — `Route25_Hns_Text_MistyDate`

  > MISTY: Aww! Why did you have to show up and bug us now?
  > …Wait. {PLAYER}? It's you!
  > You're the pest who beat me at CERULEAN GYM three years ago!
  > Well, I've gotten a lot stronger since then.
  > Come to CERULEAN GYM. I'll be happy to take you on again!

- **No Johto badges (didn't come through Johto)** — `Route25_Hns_Text_MistyDate`

  > MISTY: Aww! Why did you have to show up and bug us now?
  > Do you know what they call people like you?
  > Pests! You heard me right, pest!
  > …
  > …Oh? Those BADGES you have… You've beaten a lot of GYMS, haven't you?
  > If you have that many, you must be good.
  > OK, then. Come to CERULEAN GYM.
  > I'll be happy to take you on.
  > I'm MISTY, the GYM LEADER in CERULEAN.

- **Met before (`CHAR_MISTY`)** — `CeruleanGym_Text_MistyIntro_Hns`

  > MISTY: I was expecting you, you pest!
  > You beat me once, but don't think it'll happen twice!
  > My WATER-type POKéMON are tougher than ever!

- **No Johto badges (didn't come through Johto)** — `CeruleanGym_Text_MistyIntro_Hns`

  > MISTY: I was expecting you, you pest!
  > You may have a lot of GYM BADGES, but you'd better not take me too lightly.
  > My WATER-type POKéMON are tough!

- **No Johto badges (didn't come through Johto)** — `CeruleanGym_Text_MistyFightDone_Hns`

  > MISTY: Are there many strong trainers where you come from? Like you, I mean.
  > I'm going to travel one day, so I can battle some skilled trainers.


## Later Kanto: Lt. Surge, Vermilion Gym

Surge doesn't remember the FireRed veteran.

- **Met before (`CHAR_SURGE`)** — `VermilionGym_Text_LtSurgeIntro_Hns`

  > SURGE: Hey! I know you!
  > You're the little tyke who shocked me three years ago!
  > I haven't forgotten that battle, kid. Not for a second!
  > My electric POKéMON and I have been training for a rematch.
  > This time, I'll zap you just like I did my enemies in war!


## Later Kanto: Erika, Celadon Gym

Erika introduces herself, and assumes the player came "all the way from Johto".

- **Met before (`CHAR_ERIKA`)** — `CeladonCity_Gym_Hns_Text_ErikaBeforeBattle`

  > ERIKA: Hello… Lovely weather, isn't it? It's so pleasant…
  > …Oh? Why, it's {PLAYER}! What a delightful surprise.
  > It has been three years since our match, hasn't it?
  > My grass POKéMON have blossomed since then.
  > Very well. Let us see how we have both grown.

- **No Johto badges (didn't come through Johto)** — `CeladonCity_Gym_Hns_Text_ErikaBeforeBattle`

  > ERIKA: Hello… Lovely weather, isn't it? It's so pleasant…
  > …I'm afraid I may doze off…
  > My name is ERIKA. I am the LEADER of CELADON GYM.
  > …Oh? You've come a long way, you say? How nice…
  > Oh. I'm sorry, I didn't realize that you wished to challenge me.
  > Very well, but I shall not lose.


## Later Kanto: Sabrina, Saffron Gym

Sabrina "had a vision of your arrival" three years ago, when the FireRed veteran was standing in front of her.

- **Met before (`CHAR_SABRINA`)** — `SaffronCity_Gym_Hns_Text_SabrinaIntro`

  > SABRINA: I knew you were coming…
  > Three years ago, you defeated me. That very day, I had a vision of your return.
  > You're after my BADGE once more.
  > I don't enjoy battling, but you have earned the right to face me again.
  > Since you wish it, I will show you how my psychic powers have grown!


## Later Kanto: Janine, Fuchsia Gym

Janine is new, but her father Koga was beaten by a FireRed veteran at this same Gym.

- **Met before (`CHAR_KOGA`)** — `FuchsiaCity_Gym_Hns_Text_Janine_DisappointYou`

  > Fufufufu…
  > I'm sorry to disappoint you…
  > I'm only joking!
  > I'm the real deal!
  > JANINE of FUCHSIA GYM, that's me!
  > Father told me all about you, {PLAYER}! The TRAINER who beat him in this very GYM!
  > Now it's my turn!


## Later Kanto: Blaine, Seafoam Gym

Blaine doesn't remember the FireRed veteran who solved his quizzes.

- **Met before (`CHAR_BLAINE`)** — `SeafoamIslands_Gym_Hns_Text_BlaineIntro`

  > BLAINE: Waaah!
  > My GYM in CINNABAR burned down…
  > …Hm? Hey, I remember you! You solved my quizzes and beat me, three years ago!
  > My fire-breathing POKéMON and I may be homeless, but we're back in business here in this cave.
  > Let's see if you can still take the heat!
  > Ha! You'd better have BURN HEAL!


## Later Kanto: Blue, Cinnabar Island

Blue asks "Who are you?" and says Red did him in. The player has met him (a Kanto start, or FireRed); if they beat FireRed's League, they are the one who did him in.

- **Met before, and beat FireRed's League (`CHAR_BLUE`)** — `CinnabarIsland_Hns_Text_BlueBefore`

  > …Well, well. Look who it is.
  > {PLAYER}. It's been a while.
  > You remember, right? I was the CHAMPION once, for about five minutes…
  > …until you showed up and did me in.
  > Anyway, what do you want? A rematch?
  > …I hate to say it, but I'm not in the mood for a battle now.
  > Take a good look around you…
  > A volcano erupts, and just like that, a whole town disappears.
  > We can go on winning and losing in POKéMON. But if nature so much as twitches, we can lose in a second.
  > …
  > That's the way it is…
  > But, anyway, I'm still a trainer.
  > If I see a strong opponent, it makes me want to battle.
  > If you want to battle me, you'll need 15 badges first.
  > I'll take you on then.

- **Met before, and beat FireRed's League (`CHAR_BLUE`)** — `CinnabarIsland_Hns_Text_Blue`

  > …Well, well. Look who it is.
  > {PLAYER}. It's been a while.
  > You remember, right? I was the CHAMPION once, for about five minutes…
  > …until you showed up and did me in.
  > Anyway, what do you want? A rematch?
  > …I hate to say it, but I'm not in the mood for a battle now.
  > Take a good look around you…
  > A volcano erupts, and just like that, a whole town disappears.
  > We can go on winning and losing in POKéMON. But if nature so much as twitches, we can lose in a second.
  > …
  > That's the way it is…
  > But, anyway, I'm still a trainer.
  > If I see a strong opponent, it makes me want to battle.
  > If you want to battle me, come to the VIRIDIAN GYM.
  > I'll take you on then.

- **Met before (`CHAR_BLUE`)** — `CinnabarIsland_Hns_Text_BlueBefore`

  > Well, well. Look who it is. {PLAYER}, right?
  > It's me, BLUE. Don't tell me you forgot.
  > I was once the CHAMPION, although it was for only a short time…
  > That meddling RED did me in…
  > Anyway, what do you want? You want to challenge me or something?
  > …I hate to say it, but I'm not in the mood for a battle now.
  > Take a good look around you…
  > A volcano erupts, and just like that, a whole town disappears.
  > We can go on winning and losing in POKéMON. But if nature so much as twitches, we can lose in a second.
  > …
  > That's the way it is…
  > But, anyway, I'm still a trainer.
  > If I see a strong opponent, it makes me want to battle.
  > If you want to battle me, you'll need 15 badges first.
  > I'll take you on then.

- **Met before (`CHAR_BLUE`)** — `CinnabarIsland_Hns_Text_Blue`

  > Well, well. Look who it is. {PLAYER}, right?
  > It's me, BLUE. Don't tell me you forgot.
  > I was once the CHAMPION, although it was for only a short time…
  > That meddling RED did me in…
  > Anyway, what do you want? You want to challenge me or something?
  > …I hate to say it, but I'm not in the mood for a battle now.
  > Take a good look around you…
  > A volcano erupts, and just like that, a whole town disappears.
  > We can go on winning and losing in POKéMON. But if nature so much as twitches, we can lose in a second.
  > …
  > That's the way it is…
  > But, anyway, I'm still a trainer.
  > If I see a strong opponent, it makes me want to battle.
  > If you want to battle me, come to the VIRIDIAN GYM.
  > I'll take you on then.


## Later Kanto: Blue, Viridian Gym

Blue mocks "Johto's Gyms" and calls the player "Johto Champ". The reunion version (already in the game) kept that; now both versions have a Johto-free variant.

- **Met before, and has Johto badges (`CHAR_BLUE`)** — `ViridianCity_Gym_Hns_Text_LeaderBlue_Before`

  > BLUE: Yo! Finally got here, huh?
  > Three years, {PLAYER}. Three years since our battles in KANTO.
  > And now you've conquered all the GYMS in JOHTO, too?
  > Heh! I've gotten a whole lot stronger since then. This time's different.
  > Ready, JOHTO CHAMP?

- **Met before, no Johto badges (`CHAR_BLUE`)** — `ViridianCity_Gym_Hns_Text_LeaderBlue_Before`

  > BLUE: Yo! Finally got here, huh?
  > Three years, {PLAYER}. Three years since our battles in KANTO.
  > Heh! I've gotten a whole lot stronger since then. This time's different.
  > I'll know if you've still got it by battling you right now.
  > Ready, {PLAYER}?

- **No Johto badges (didn't come through Johto)** — `ViridianCity_Gym_Hns_Text_LeaderBlue_Before`

  > BLUE: Yo! Finally got here, huh?
  > I wasn't in the mood at CINNABAR, but now I'm ready to battle you.
  > …
  > You're telling me you collected all those BADGES?
  > Heh! Those GYMS must be pretty pathetic then.
  > Hey, don't worry about it.
  > I'll know if you are good or not by battling you right now.
  > Ready, CHAMP?


## Later Kanto: Giovanni, Tohjo Falls (the Celebi event)

Giovanni says the player "reminds me of the kid who stood in front of me three years ago". For someone who beat FireRed's League, that kid was the player.

- **Beat FireRed's League** — `TohjoFalls_GiovanniRoom_Hns_Text_GiovanniIntro`

  > GIOVANNI: …
  > You… I know those eyes.
  > You're the kid who stood in front of me three years ago. The one who brought TEAM ROCKET down.
  > So, you've come to stand in my way again.
  > I'm on my way to GOLDENROD CITY to answer the call and join my team.
  > This time, I won't lose.

- **Beat FireRed's League** — `TohjoFalls_GiovanniRoom_Hns_Text_GiovanniAfter`

  > GIOVANNI: How is this possible…? Beaten by you, twice…?
  > The past three years have been a waste…
  > The precious dream of TEAM ROCKET has become little more than an illusion…


## Later Kanto: Professor Oak

Oak assumes the player came through Johto, that they know him, and that Elm sent them out.

- **No Johto badges (didn't come through Johto)** — `PalletTown_Lab_Hns_Text_OakNoKantoBadges`

  > OAK: Hmm? You're not collecting KANTO GYM BADGES?
  > The GYM LEADERS in KANTO are as tough as any you'll find anywhere.
  > I recommend that you challenge them.

- **Not met yet (shows the line, marks them met) (`CHAR_OAK`)** — `PokemonLeague_ChampionsRoom_Hns_Text_OakCongratulations`

  > PROF.OAK: Ah, so you're {PLAYER}!
  > I'm OAK, a POKéMON researcher. I've heard a great deal about you.
  > Your conquest of the JOHTO LEAGUE is just fantastic!
  > Your dedication, trust and love for your POKéMON made this happen.
  > Your POKéMON were outstanding too.
  > Because they believed in you as a trainer, they persevered.
  > Congratulations, {PLAYER}!

- **Didn't start in Johto** — `PokemonLeague_ChampionsRoom_Hns_Text_RematchOakCongratulations`

  > PROF.OAK: Ah, {PLAYER}!
  > I've been following your progress for some time now.
  > You've certainly become more impressive.
  > Conquering both the JOHTO and now the KANTO LEAGUE is no small feat.
  > You've truly outdone yourself!
  > It's clear that your POKéMON trust you immensely,
  > and that trust has been the foundation of your success.
  > But remember, a trainer's journey is never truly over.
  > Congratulations on your victory, {PLAYER}!

- **Not met yet (shows the line, marks them met) (`CHAR_OAK`)** — `MrPokemonHouse_Text_OakIntro_Hns`
  - Original line, and marks them met.

## Later Kanto: Daisy, Pallet Town

Daisy greets the FireRed veteran who got the Town Map from her as a stranger.

- **A story flag (below): `FLAG_HIDE_TOWN_MAP`** — `PalletTown_House2_Hns_Text_Hello`

  > DAISY: {PLAYER}! Is that really you? It's been ages!
  > My kid brother is the GYM LEADER in VIRIDIAN CITY now. Can you believe it?
  > But he goes out of town so often, it causes problems for the trainers.


## Later Kanto: Mr. Fuji, the Soul House

Mr. Fuji doesn't remember the player who rescued him from the Pokémon Tower.

- **A story flag (below): `FLAG_RESCUED_MR_FUJI`** — `MrFuji_Text_Main_Hns`

  > MR.FUJI: Welcome.
  > …Oh, it's you, {PLAYER}. It has been a long time.
  > You saved me from TEAM ROCKET in the POKéMON TOWER. I haven't forgotten.
  > I see you are still raising your POKéMON in a kind and loving manner.
  > POKéMON lovers come here to pay their respects to departed POKéMON.
  > Please offer condolences for the souls of the departed POKéMON.
  > I'm sure that will make them happy.


## Later Kanto: Steven, Silph Co. and the Safari Zone

At Silph Co. Steven says "I remember your eyes" to someone he may never have met; at the Safari Zone he introduces himself to someone he may know from Hoenn.

- **Not met yet (shows the line, marks them met) (`CHAR_STEVEN`)** — `SaffronCity_SilphCo_Hns_Text_Steven2`

  > STEVEN: Hello. My name is STEVEN.
  > When I see a trainer whose eyes twinkle, I always remember. Yours certainly do.
  > You have a POKéDEX! So you are also in search of POKéMON! Let me see…
  > I think I can help you with that.
  > Let's say that you have stones in front of you. Which color would you pick?

- **Met before (`CHAR_STEVEN`)** — `FuchsiaCity_SafariZoneEntrance_Hns_Text_StevenWelcome`

  > STEVEN: Oh! {PLAYER}! Fancy meeting you here.
  > My family's company recently purchased this SAFARI ZONE, and we've made many improvements.
  > You'll find very exotic POKéMON here. Especially if you increase your SAFARI LEVEL.
  > Just speak to the attendant here any time to increase your SAFARI LEVEL.

- **Not met yet (shows the line, marks them met) (`CHAR_STEVEN`)** — `FuchsiaCity_SafariZoneEntrance_Hns_Text_StevenWelcome`
  - Original line, and marks them met.

## Hoenn: Steven, Granite Cave

Steven introduces himself to a player who may know him from the later Kanto.

- **Met before (`CHAR_STEVEN`)** — `GraniteCave_StevensRoom_Text_ImStevenLetterForMe`

  > STEVEN: Oh! {PLAYER}! I didn't expect to run into you here in HOENN.
  > I'm interested in rare stones, so I travel here and there. You know how it is.
  > Oh? A LETTER for me?

- **Not met yet (shows the line, marks them met) (`CHAR_STEVEN`)** — `GraniteCave_StevensRoom_Text_ImStevenLetterForMe`
  - Original line, and marks them met.

## Sinnoh: Looker, Jubilife City

Looker introduces himself to a player who may know him from Unova.

- **Met before (`CHAR_LOOKER`)** — `JubilifeCity_Text_SNJIsSayingFamiliarToYou`

  > …Hm? Wait. You are… {PLAYER}! It is you!
  > We meet again! You know me, of course. Looker, of the International Police!
  > I am here in Sinnoh on a most important case.
  > Incidentally, is the saying, “Don’t be a thief!” familiar to you?

- **Not met yet (shows the line, marks them met) (`CHAR_LOOKER`)** — `JubilifeCity_Text_SNJIsSayingFamiliarToYou`
  - Original line, and marks them met.

## Sinnoh: Cynthia, Eterna City

Cynthia asks the name of a player who may know her from Unova.

- **Met before (`CHAR_CYNTHIA`)** — `EternaCity_Text_Cynthia`

  > Cynthia: Oh! {PLAYER}! What a wonderful surprise to see you here in Sinnoh!
  > Is that a Sinnoh POKéDEX? It brings back some memories.
  > This is my home region. I’ve been studying POKéMON mythology here lately.
  > Cynthia: Here in Eterna City, there is a statue of an ancient POKéMON.
  > Have you seen it already?
  > According to myth, it was an extremely powerful POKéMON.
  > Who knows? You may encounter something like it while you’re traveling with your POKéDEX.
  > Oh, I know! Try using this. It should be helpful.

- **Not met yet (shows the line, marks them met) (`CHAR_CYNTHIA`)** — `EternaCity_Text_Cynthia`
  - Original line, and marks them met.

## Sinnoh: Professor Oak, Sandgem Lab (the National Dex)

Rowan introduces his assistant and Oak says "very glad to meet you" to a player he may already know.

- **Met before (`CHAR_OAK`)** — `SandgemLab_EventScript_SNRowanDex_O3`

  > Professor Oak, let me introduce you to my young assistant…
  > Hm? You two already know each other?
  > This youngster has filled every page of the Sinnoh POKéDEX for me.

- **Met before (`CHAR_OAK`)** — `SandgemLab_EventScript_SNRowanDex_O4`

  > Oak: Why, {PLAYER}! So YOU'RE the fantastic young Trainer Professor Rowan has been praising!
  > I should have known! You've grown even more impressive since we last met.
  > You’ve also got an impeccable sense of timing.
  > You see, I had an errand to run for Professor Rowan on my visit here.
  > He’d asked me to bring the data for the National POKéDEX, you see.
  > So, since you’re here, let me upgrade your POKéDEX with the National Mode.
  > After all, there are many kinds of POKéMON in this world of ours!

- **Not met yet (shows the line, marks them met) (`CHAR_OAK`)** — `SandgemLab_EventScript_SNRowanDex_O4`
  - Original line, and marks them met.

## Sinnoh: Jasmine, Sunyshore City

Jasmine introduces herself to a player who may have her Mineral Badge.

- **Met before (`CHAR_JASMINE`)** — `SunyshoreCity_EventScript_SNJasmine_T1`

  > …Oh! {PLAYER}…? It’s me, Jasmine… From Olivine City, in Johto…
  > …Um… I didn’t expect to see you here in Sinnoh…
  > I came to see the lighthouse here… It’s much bigger than ours…

- **Not met yet (shows the line, marks them met) (`CHAR_JASMINE`)** — `SunyshoreCity_EventScript_SNJasmine_T1`
  - Original line, and marks them met.

## Galar: Bianca, Motostoke (the Mega Ring)

The hack's Bianca says she "came from Kalos". She's from Unova, and the player may know her.

- **Met before (`CHAR_BIANCA`)** — `Swsh_Text_88F4473`

  > Bianca: Heeey, {PLAYER}! It's me, Bianca!
  > I came all the way from Unova to Galar in search of new battles!
  > If you beat me, I'll give you a Mega Ring.
  > Wanna battle?

- **Not met yet (shows the line, marks them met) (`CHAR_BIANCA`)** — `Swsh_Text_88F4473`

  > Hi! My name is Bianca.
  > I came from Unova to Galar in search of new battles!
  > If you defeat me I’ll give you a Mega Ring.
  > Would you like to battle?


## Galar: the tournament's guests (Iris, Lance, Juan)

Guests from other regions who may know the player. Meeting them here doesn't count as meeting them for other regions' scenes.

- **Met before (`CHAR_IRIS`)** — `Swsh_Text_889DDE8`

  > Iris: Hey, {PLAYER}! Fancy seeing you here!
  > Let me show you the power of Dragons again!

- **Met before (`CHAR_LANCE`)** — `Swsh_Text_88A4B5B`

  > Lance: {PLAYER}! I didn't expect to find you in Galar.
  > Now you'll have to face Lance, the Dragon Master, once more!

- **Met before (`CHAR_JUAN`)** — `Swsh_Text_88D0B8D`

  > Juan: Ah, {PLAYER}! What a splendid reunion.
  > Get ready, another battle is coming!


## Galar: the hack's Elite Four (Lorelei, Bruno, Agatha, Lance)

The hack kept FireRed's Elite Four, and Agatha still says Oak took the player under his wing. A player who beat FireRed's League has met all four.

- **Met before (`CHAR_LORELEI`)** — `Swsh_Text_8177FA4`

  > Welcome to the Pokémon League.
  > …Oh? We meet again.
  > I am Lorelei of the Elite Four. I haven't forgotten our battle.
  > No one can best me when it comes to icy Pokémon.
  > Your Pokémon will be at my mercy when they are frozen solid.
  > Hahaha! Are you ready?

- **Met before (`CHAR_BRUNO`)** — `Swsh_Text_817820F`

  > I am Bruno of the Elite Four!
  > Hm? You! We have battled before!
  > Through rigorous training, we have grown stronger since then.
  > {PLAYER}!
  > We will grind you down with our superior power!
  > Hoo hah!

- **Met before (`CHAR_AGATHA`)** — `Swsh_Text_817844D`

  > I am Agatha of the Elite Four.
  > So, it's you again, child. I haven't forgotten you.
  > Most Trainers just want to fiddle with their Pokédex these days.
  > They're wrong. Pokémon are for battling!
  > {PLAYER}! I’ll show you how a real Trainer battles!

- **Everyone** — `Swsh_Text_817844D`

  > I am Agatha of the Elite Four.
  > I hear you've caused quite a stir in this League, child.
  > Most Trainers just want to fiddle with their Pokédex these days.
  > They're wrong. Pokémon are for battling!
  > {PLAYER}! I’ll show you how a real Trainer battles!

- **Everyone** — `Swsh_Text_817858D`

  > I am Agatha of the Elite Four.
  > You're the child who's been causing a stir in this League, aren't you?
  > Most Trainers just want to fiddle with their Pokédex these days.
  > They're wrong. Pokémon are for battling!
  > {PLAYER}! I’ll show you how a real Trainer battles!

- **Met before (`CHAR_LANCE`)** — `Swsh_Text_8178764`

  > Ah! {PLAYER}! So we meet again!
  > I lead the Elite Four here.
  > You remember me: Lance the dragon Trainer.
  > My dragons are as mighty as ever. There's no being clever with them.
  > Well, are you ready to lose?
  > Your League challenge ends with me, {PLAYER}!


## Unova (Black): Looker

Looker introduces himself to a player who may know him from Sinnoh.

- **Met before (`CHAR_LOOKER`)** — Black text file 429, line 27

  > It is me! Looker, of the International Police!
  > …Hm? You are… {PLAYER}!
  > We meet again, my friend! To think that it is you I find here, in Unova!

- **Not met yet (shows the line, marks them met) (`CHAR_LOOKER`)** — Black text file 429, line 27
  - Original line, and marks them met.

## Unova (Black): Cynthia, Undella Town

Cynthia meets the player as a stranger who resembles "that Trainer who faced Giratina". The player may know her, or be that Trainer.

- **Beat Sinnoh's League (faced Giratina with Cynthia) (`CHAR_CYNTHIA`)** — Black text file 456, line 1

  > …It's you! {PLAYER}!
  > I'd know those intense eyes anywhere. The Trainer who faced Giratina!
  > What a wonderful surprise, meeting you here in Unova.
  > I'm still researching Pokémon myths, as always.

- **Met before (`CHAR_CYNTHIA`)** — Black text file 456, line 1

  > Oh! {PLAYER}! What a surprise to see you here in Unova!
  > I'm still a Pokémon Trainer with an insatiable curiosity for researching Pokémon myths.

- **Not met yet (shows the line, marks them met) (`CHAR_CYNTHIA`)** — Black text file 456, line 1
  - Original line, and marks them met.
- **Met before (`CHAR_CYNTHIA`)** — Black text file 456, line 3

  > We've battled before, haven't we?
  > Let's see how far we've both come.
  > Would you care to be my opponent?

- **Beat Sinnoh's League (faced Giratina with Cynthia) (`CHAR_CYNTHIA`)** — Black text file 456, line 7

  > Cynthia: That was beyond my expectation! What an exceptional battle!
  > It reminds me of when we faced Giratina together…
  > I love being here in spring and summer.
  > I can't stay all year, because there's so much to investigate in Sinnoh, as well.
  > You're a great Trainer, and it would make me happy to see you again sometime.


## Unova (Black): Bianca, Castelia Gate

For a visitor who already met Bianca, her battle line said "From Castelia, remember?". She may have been met in Galar instead, so it no longer says where (the line itself is in src/pw_met.c's Black table).


## Checked and left as they are

- **Alola (on the Sevii Islands), the Shadow Pokémon story and the Kalos update** were written with these checks from the start (Oak and Mr. Pokémon at the egg, Emma's Looker line, Kukui's letters).
- **Black 2's cast who were in Black** are covered by `docs/unova/later_unova_rewrites.md`.
- **The Pokémon World Tournament** (Black 2) introduces every region's leaders as an announcer would; nothing there assumes a first meeting.
- **Galar's FireRed leftovers** (Brock's Gym in Motostoke, Oak's parcel and aides, Oak handing out starters): no warp or script reaches those maps, or they are the hack's skipped opening.
- **Bill and Celio on the Isle of Armor** (a FireRed One Island scene the Galar hack kept): its map can be reached, but it wasn't checked whether anything shows them; not changed.
- **Iris in Black** may have been met first in Galar's tournament, which doesn't mark her met, so her Black scenes stay as they are.
- **Gym statues** in the later Kanto still list "Blue, Red" until the player wins there.
