# Later Unova: scene rewrites for review

Black 2's scenes are written for a new Trainer who grew up in Aspertia. In Pokémon World the player arrives as a visitor: off the boat in Virbank, after three Leagues. So the player has a team, a Pokédex and Running Shoes. This doc says what changes, scene by scene. **All of it is built**: the lines are in `tools/pokemon_world/bw/b2_rewrites.py` (which writes `src/data/b2_rewrites.h`; `src/pw_met.c` picks the version), and the two skipped gifts are `sB2Skips` in `src/bw_script.c`. Edit the script and re-run it to change a line.

Each scene can have up to three versions, picked by checks layered as in the agreed design:

- **Stranger:** the player has never met this person (`checkmet CHAR_x` false).
- **Known:** the player has met them (in Black, or in another region).
- **Hero:** the player finished Black's story (`FLAG_PW_UNOVA_CLEAR`); they are "the Trainer from two years ago".

The family and hometown lines of Black 2's player (Mom, the house in Aspertia) never fit. Even a Unova start is from Nuvema, not Aspertia. See "Who is Mom?" below.

Script numbers are Black 2's zone 427 (Aspertia City) scripts. Text numbers are its message file's lines.

## Built first

- **The call in Virbank** (`PW_Unova2_EventScript_BiancaCall`): Bianca calls and asks the player to come to Aspertia. There are stranger and known versions. The call doesn't count as meeting her: her Aspertia scene does.
- **Hugh at the town's entrance** (`PW_Unova2_EventScript_HughMeets`, which replaces script 18, Hugh at the player's front door). He asks "Are you the Trainer Bianca called?" and walks with you while you look for her (Black 2's scripts 19 to 22).

## Who is Mom?

Black 2's Mom lives in the player's house, next door to Hugh. Scenes 4, 9, 28 and 30 are hers. Options:

1. **(Recommended) She becomes the neighbour who looks after the Pokémon Center's patients.** Script 28 already says she's "really good at getting Pokémon to rest". She's called "Ms. Neighbour" or "Lady" instead of "Mom". Her house stays, with her lines rewritten (below).
2. She is Hugh's mom. But Black 2 already gives Hugh a family (his little sister), and the Town Map lines would clash.
3. She's left out: her house is empty, and scenes 4, 9 and 30 don't play.

The rest of this doc assumes option 1.

## Script 7: Bianca at the outlook, the starter and the Pokédex

**Black 2:** Bianca introduces herself and asks the player to help with the Pokédex. She gives a starter (three to choose from) and a Pokédex, then sees Hugh and suggests a battle.

**Proposed:**
- **Stranger:**
  - [22] "Oh! You must be {PLAYER}, the Trainer from far away! I'm Bianca, Professor Juniper's assistant."
  - [26] "I have a really important request! Will you help us complete the Unova Pokédex?"
  - After yes: [31] "Then this is for you! A Pokémon from Unova, to welcome you!" The three-way choice is kept.
- **Known:**
  - [22] "{PLAYER}! It really is you! It's been so long!"
  - [26] "Will you help us complete the Pokédex again? Pokémon have moved around so much in two years!"
  - Then the same gift.
- **Hero:**
  - [22] "{PLAYER}! I can't believe you came back! Everyone's going to be so happy!"
  - [26] "The Pokédex: Professor Juniper says Pokémon have moved all over in two years. Would you help her again?"
  - Then the gift: "Here! Someone new to travel with!"
- **Pokédex [48]–[50]:** the player already has one. New line: "Let me see your Pokédex... There! I put in everything we know about Unova now!" No item is given.
- **"No" to [26]:** Black 2 asks again [28]. Keep that.

## Script 8: the battle with Hugh

Kept as it is. Hugh's lines [60]–[62] fit a visitor: "Let's see how good a Trainer you are!"

Change: Hugh uses the Pokémon he "raised from an Egg" ([60]), and Black 2 picks it by the player's starter type. That works as it is.

## Script 4: Mom, the Running Shoes and the Town Maps

**Black 2:** Mom meets Bianca, gives the Running Shoes, and the player's little sister gives two Town Maps, one "for my big brother". She means the player.

**Proposed:** Hugh's sister ("Hugh's Sister" in Black 2) runs over with the Town Maps:
- [70] "Um... These are from me! One for you, and one for my big brother!" (Black 2 already calls her Hugh's sister in scripts 10 and 25.)
- [72] Bianca: "Aww, two Town Maps!"
- The neighbour (option 1) replaces Mom: [66] "Oh, you must be Bianca! And this is the Trainer you were waiting for? Welcome to Aspertia!"
- **Running Shoes [67]–[69]:** dropped (the player already has them). [74] is kept, said by the neighbour: "Even if it is a single road to the ocean, a Town Map is always nice!"
- [75] Bianca: "C'mon, we're headed for Route 19! I'll show you how Unova's Pokémon are caught these days!"
- **Hero:** Bianca changes [75]: "...not that you need lessons! But come along anyway!"

## Script 9: Mom's "Bon voyage!"

The neighbour says [76] "Take good care of {STR_VAR_1}!" (the starter's name) when you talk to her before leaving town.

## Script 30: Mom on the phone with Juniper

**Black 2:** Mom takes Professor Juniper's call about "a Pokédex for my child".

**Proposed:** play it only when the player enters the neighbour's house before scene 7, with these lines:
- [123] "Oh, hi! Why, Aurea Juniper! ... A Trainer from far away? Coming here, to Aspertia?"
- [124] "Bianca's already here? Oh, for Pete's sake, you never change! A big, green hat. Got it!"

Or drop it. It only explains Mom's side, and the visitor has no Mom here.

## Script 28: the Pokémon Center nurse's line

[122] "Your mom's really good at getting Pokémon to rest" becomes "The lady next door is really good at getting Pokémon to rest and making them feel better!"

## Script 32: "Hi, !"

This line names the player, and the buffer is blank in our port (Black 2 fills it with an area command). Fix: show the player's name. Since `StartScript` now starts buffer 0 as the player's name, this may already be fixed. *To check in play.*

## Script 24: Cheren after the Gym

**Black 2:** [94] "Cheren: Bianca makes a good point. I'll tell you what I know about Pokémon Abilities..."

**Proposed:**
- **Stranger:** kept.
- **Known:** "Cheren: {PLAYER}... It's good to see you. I'm a Gym Leader now. Bianca makes a good point, so let me tell you about Abilities and type matchups."
- **Hero:** "Cheren: Look who's back. Two years, {PLAYER}! You don't need a lesson from me... but humour me. Bianca makes a good point."

Cheren's Gym itself: if the player has the Basic Badge's equivalent, he isn't required but can still be battled. This is already agreed; the badge check is to build.

## Script 33: Hugh waits at the gate, and Bianca's spare Pokédex

Kept. Hugh's lines [52]–[57] fit. Bianca's [58] "two years ago" fits.

**Hero:** Bianca adds to [56]: "Um... who are you again? {PLAYER} always introduces their friends!"

## Script 25: Hugh's sister and Zoroark (after the League)

[111] "A Pokémon called Zoroark. It was calling your name, {PLAYER}!" is kept.

[113] "Congrats on becoming the Champion! I called it!" Hugh never knew the player before Aspertia, so he doesn't say "again" even for Black's hero. For the hero he says: "Congrats on becoming the Champion! ...Bianca says it's not even your first time? Figures. I called it the day we met!"

## How the rest of this doc reads

From here on, scenes are listed in story order. Each gives Black 2's zone and script (`z440 s4`) and text line numbers (`[17]`). Anything not listed is kept as it is: most of Black 2's lines already fit a strong visitor. Three rules cover many lines at once:

- **Black's hero by name.** Wherever Black 2 inserts the name of Black's hero (Cheren on Route 5, Bianca on Route 1, N at the Giant Chasm, the Musical's fan), it uses: the player if `FLAG_PW_UNOVA_CLEAR` is set, otherwise Hilbert, or Hilda if the player is Hilbert. When that name is the player, the line is reworded to say "you" (given per scene below).
- **"That Trainer from two years ago."** Plasma's lines that compare the player to Black's hero become recognition for the hero ("It's YOU!"). For everyone else they're kept.
- **"Aspertia" and "your mom".** Lines that take the player for an Aspertia kid, or talk about their mother, are reworded. Lines about Hugh being from Aspertia are kept: he is.

## Route 19 and Floccesy Town

**Bianca's catching lesson (Route 19, z437 s1).**
- Stranger: kept.
- Known: [2] "This kinda reminds me of that day on Route 1... Oh! Not that you need a lesson! But watch me, I've gotten really good!" [3]–[4] are kept as her demonstration.
- Hero: [2] "This is just like that day on Route 1, isn't it? Except now I'm the one with the Pokédex lecture! Ahem!"

**Alder meets you (Route 19, z437 s2).**
- Stranger: [10] "And you are? ... Hmph! So you're {PLAYER}, from far away!" [11] "Your {STR_VAR_1} is a fine-looking Pokémon! You've clearly walked a long road... but humour an old man. Follow me!"
- Known: [9]–[10] "Ha! {PLAYER}! I didn't expect to find you in this corner of Unova!" [11] "You don't need training from me. But there are some youngsters I'd like you to meet. Follow me!"
- Hero: [9]–[11] "{PLAYER}! The Trainer who stood up to N! Ha ha! Unova is lucky to have you back. Come, there are some youngsters who should see a real Trainer battle!"
- [29] "Aspertia's Gym Leader is a very strong Pokémon Trainer!" is kept; Known/Hero add: "...as you well know, it's Cheren!"

**Alder after the Town Map (Floccesy, z439 s6/s7).** [8] "I could almost mistake you for someone else!" is kept for everyone; for the hero Alder adds "...no, I know exactly who you are."

**Alder and Benga (Floccesy, z440 s4), after the League.** Kept: by then the player is Champion.

## Floccesy Ranch, Route 20

Hugh's lines all fit. One addition for the hero, after [12] (Route 20, z446 s3): Hugh: "...Wait. Bianca said YOU fought Team Plasma too? Then you've definitely got my back!"

## Virbank City

**Roxie's Gym** is covered by the badge rule (Black's Toxic Badge doesn't exist, so she's always required). The Plasma grunts' [9] "betrayed by the man we respected as our king and hero" is kept.

## Castelia City

**Iris at Burgh's Gym (z31 s2).** Iris met Black's hero.
- Stranger: kept ([4] "Hi there! Who are you?").
- Known: [4] "Hi there! Hey, I know you! You're {PLAYER}! Looking for Team Plasma? But they disbanded two years ago! ... Whatever! You're having problems, so I'll help you out!"
- Hero: [4] "Hiya, {PLAYER}! Grandpa said you might come back! Looking for Team Plasma... again? OK! I'll help!"

**"Where are you from?" (z60 s1 [8]).** "Where are you from? Really? You came all the way from {START_REGION}? Welcome to Castelia!" (`PW_GetStartRegion` gives the name.)

**Burgh in the sewers (z495 s3).**
- Known/Hero: after [22] Burgh adds: "Oh! And {PLAYER}! It's been an age. Still painting your own picture with Pokémon, I see."
- [25] Hugh: "Didn't you and the other Gym Leaders fight Team Plasma two years ago?" Hero version: "...Didn't you all fight Team Plasma two years ago?" Burgh: "We did. {PLAYER} did most of the fighting, though."

**Burgh's Gym (z488 s3).**
- Known: [0] "Good work in the sewers. It's been a while since our last battle! My Bug-type Pokémon remember you..."
- If the player has Black's Insect Badge, the badge is still given (Black 2's own Insect Badge).

## Route 4, Nimbasa City

**Colress** never met anyone from Black: kept.

**Elesa's Gym (z63 s1).**
- Known: [0] "Welcome back to the main stage! It's been two years, hasn't it? Let's see whose star shines brightest now!" [1] "...you're even more wonderful than I remembered."

**Plasma grunts with Hugh (z62 s15/s16).** [12] "If we keep going like this, it'll end up like it did two years ago!" Hero: "Wait, that's... It's THAT Trainer! It's going to be just like two years ago!"

**Route 5, Cheren's memory-link battle (z329 s16).** Black's hero by name:
- Hero: [63] "Battling you reminds me of when we left Nuvema together." [65] "We talked here before, remember? We all have our own brand of strength..." [66] "...N also saw what we saw. Thank you, {PLAYER}."
- Otherwise: kept, with Hilbert/Hilda as the name.

## Driftveil City

**Rood (z96 s8/s29, z104 s1).** Rood was one of the Seven Sages in Black.
- Stranger/Known: kept.
- Hero: [18]/[21] "My guest... no. You. You are the Trainer who stood before Lord N and Ghetsis two years ago. Forgive me, but I must still see who you are now. In a Pokémon battle." [23] "...Being former members of Team Plasma, we must deal with a lot. You, of all people, know why."
- Zorua [11] Hero: "Could you please look after this Zorua? It was my lord N's friend. I believe he would want it to travel with you."

**The woman who asks about your mother (z549 s1).** "Was your mother a Pokémon Center receptionist?" is replaced: "Oh? You're not from around here, are you? Welcome to Driftveil!"

**Clay's Gym (z97 s1).**
- Known: [0] "Harrumph! You again, kid? Two years and ya still got that look in yer eye! Let's see what ya can do!"

## Route 6, Chargestone Cave, Mistralton City

**Cheren at the weather station (z332 s3)** and **Bianca in Chargestone (z195, z196)**: kept.

**Professor Juniper (Mistralton, z107 s5).**
- Stranger: [1] "It's nice to finally meet you in person! I'm Professor Juniper! Bianca told me all about the Trainer from far away!" [2] "You took on the Pokédex and came all the way out here..."
- Known: [1] "{PLAYER}! It's been ages! Thank you for helping with the Pokédex again!"
- Hero: [1] "{PLAYER}! My very first Pokédex holder, back in Unova! I'm so happy!" [2] "Let's see how this Pokédex is coming along..."
- [3] the Master Ball gift is kept. ("Master Ball" is the expansion item.)

**Skyla's Gym (z108 s1).**
- Known: [1] "...for the first time since our battle two years ago, we could fight with our full strength!"

**Celestial Tower, Lentimas Town:** kept.

## Undella Town, Route 21, Route 22

**Hugh's battle (z412 s10).** [7] "Let's see who are Aspertia's strongest Pokémon!" becomes "Let's see whose Pokémon are stronger!"

**Zinzolin and the Abyssal Ruins (z412 s10/s11).** Kept. Hero adds to [32]: "You were my enemy two years ago, and you still are..."

**Marlon, Cheren, Colress:** kept. ([3] Colress "It's been a long time" refers to Route 4.)

## Lacunosa Town, Opelucid City

**Zinzolin with Hugh (z406 s5/s6/s16).** [37] "These Trainers remind me of that one from two years ago." Hero: "You... You're THAT Trainer from two years ago! I should have known."

**Iris in Opelucid (z120 s8).** Kept for everyone: she met you in Castelia.

**Drayden's Gym (z121 s12).**
- Known: [13] "Welcome back, {PLAYER}. Two years ago you showed me your strength here. Let me see how far you've come."
- If the player has Black's Legend Badge, Black 2's Legend Badge is still given (the equivalent only skips requirements).

**Drayden and the DNA Splicers (z120 s12–s14).** Kept. Hero adds to [52]: "...It's not your fault, {PLAYER}. Once again you've done more than anyone could ask."

## Humilau, the Plasma Frigate, the Giant Chasm

**Plasma grunts on the Frigate (z552 s9/s22).** [14]/[15] "This reminds me of that Trainer who messed with us two years ago..." Hero: "Wait... It IS that Trainer from two years ago! Plasmaaaa! Retreat!" (The battle still happens.)

**Ghetsis at the Giant Chasm (z604 s3).** Ghetsis is the main reunion for Black's hero.
- Hero: [3] "YOU! The child who ruined everything two years ago! I have not forgotten that look in your eyes. As a token of my... respect, I'll freeze you solid right here!"
- Hero: [43] "How can this be?! I've lost to YOU not once, but TWICE?!"
- Otherwise: kept.

**N at the Giant Chasm (z604 s6/s10).** Black 2 picks [56] ("{hero} and Alder taught me") or [55] ("a certain Trainer").
- Hero: [56] "On that day two years ago, you and Alder taught me something..."
- Otherwise: [56] with Hilbert/Hilda.

**Hugh after Kyurem (z604 s6 [74]).** "...now you're the strongest in Unova, right? Go prove it!" Kept.

## Victory Road, the Pokémon League

**The Elite Four.** Black's hero battled all four of them in Black.
- Hero, Marshal [0]: "We meet again, challenger. Two years ago you passed through this room. I have trained without rest since. Kiai!"
- Hero, Shauntal [9]/[12]: "...I wrote about you, you know! Two years ago. Shall we write the sequel?"
- Hero, Caitlin [0]: "It's me who appeared when the flower opened up. Ah... You, again. I've been waiting two years for this."
- Hero, Grimsley: "Ah, it's you. The odds are better this time, I hope."
- Known/Stranger: kept. (Marshal's [1] "I met you at Twist Mountain" stays, it's Black 2's.)

**Iris as Champion (z144 s2, z145 s1).** Kept. (She's Champion; the hero version of [1] "You've made it here again!" already fits a second visit.)

## After the League

**N's Castle (z273, z274, z278).**
- Hero: [18] "Battling you again... It's just like two years ago. But this time, I know you a little better."
- Hero: [32] "Go to Dragonspiral Tower. ...I was going to search for the Trainer I battled two years ago. But I've found them. Thank you, {PLAYER}." [37] "...And there was a Trainer I wanted to thank. Now I have."
- Otherwise: kept.

**N at Dragonspiral Tower (z213 s3).**
- Hero: [10]/[13] "Zekrom remembers you. It has recognized you as a hero once again!" (Reshiram for [13].)

**Nuvema Town.** These follow the start-region rule.
- Black's hero's mother (z390 s1/s4):
  - Hero who started in Unova: [0] "Welcome home, dear! You're really home!" [1]–[6] become: "Look at you! Off to a far-away region, and back with a Champion's look in your eye! Rest here as long as you like." [11] is dropped.
  - Otherwise: [0] "Welcome home, dear. Did you find... Oh! Excuse me! I mistook you for my child, {HERO}." [4]–[6] are replaced with: "{HERO} went on a journey two years ago... It's nice to see Trainers here again. Rest your Pokémon anytime!"
- Bianca's mom (z392 s2), Known/Hero: [1] "Oh, {PLAYER}! Bianca told me you were back! That daughter of mine looks at her Pokédex every chance she gets!"
- Cheren's mom (z394 s2): Black 2 picks [2] ("You resemble {hero}") or [3].
  - Hero who started in Unova: "Oh my! {PLAYER}! Welcome back! Cheren's a Gym Leader now, did you hear?"
  - Hero who didn't: "Oh! {PLAYER}! Cheren told me you'd come back to Unova!"
  - Otherwise: kept.
- Professor Juniper (z396 s6): [0] "It's surprising how far Nuvema Town is from Aspertia City" becomes "...from Aspertia City, isn't it?" for everyone. The hero who started in Unova gets: "Welcome home, {PLAYER}! How's my Pokédex holder?"

**Accumula Town (z399 s3).** [2] "Just like the Trainer from Nuvema I met two years ago!" Hero: "Hey! It's you! The Trainer from Nuvema! I'm a Pokémon Trainer now, just like you!"

**Nacrene City, Lenora (z17 s3).**
- Known: [5] "Why, it's {PLAYER}! It's been ages! You came all the way out here! Now, which do you like better..."

**Route 1, Bianca's memory-link battle (z317 s7).**
- Hero: [11] "One day... you, Cheren, and I all gathered right here and took the first step of our adventure." [14] "...Talking about it put me in the mood for a Pokémon battle!" [15] "Tee-hee! You haven't changed a bit! Still so tough!"
- Otherwise: kept with Hilbert/Hilda.

**The Musical's fan (z77 s16).**
- Hero: [51]/[52] "Oh! You're the superstar from back then! I'm still your biggest fan!"
- Otherwise: kept with Hilbert/Hilda.

**Icirrus, the Shadow Triad (z113 s13).** Kept.

**Undella Bay, Cynthia's villa (z416).** She may already know the player from Sinnoh or from Black (`docs/pw_cross_region_rewrites.md`).
- Known: [1] "Oh! {PLAYER}! What a surprise to see you here in Unova! I'm still a Pokémon Trainer with an insatiable curiosity for researching Pokémon myths." [3] "We've battled before, haven't we? Let's see how far we've both come. Would you care to be my opponent?"
- Stranger: [1] kept, with the player's name, and marks her met.

## Side features

PWT, Hidden Grottoes, Join Avenue and Pokéstar Studios have no lines that assume who the player is.
- **PWT:** Cheren's [2] "different from when we battled in Aspertia City" fits.
- **Join Avenue:** "{player}'s Avenue" stays written as "Join Avenue" until the avenue itself is built.
- **Pokéstar:** Stu Deeoh's "that kid sounds promising" fits.

## Not changed

These were checked and fit as they are:
- every Hugh line about his sister, Purrloin and Aspertia;
- Roxie, Marlon and Colress;
- the "two years ago" lines of townspeople;
- Striaton's triplets, Nacrene's Lenora and Burgh scene, and Floccesy's Alder, Marshal and Brycen scene;
- Opelucid's Iris and Drayden scene.
