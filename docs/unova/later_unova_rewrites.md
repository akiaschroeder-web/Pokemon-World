# Later Unova: scene rewrites for review

Black 2's scenes are written for a new Trainer who grew up in Aspertia. In Pokémon World the player arrives as a visitor: off the boat in Virbank, after three Leagues. So the player has a team, a Pokédex and Running Shoes. This doc proposes what changes, scene by scene, **for review before any of it is built**. Nothing here is in the game yet, except what's marked *built*.

Each scene can have up to three versions, picked by checks layered as in the agreed design:

- **Stranger:** the player has never met this person (`checkmet CHAR_x` false).
- **Known:** the player has met them (in Black, or in another region).
- **Hero:** the player finished Black's story (`FLAG_PW_UNOVA_CLEAR`); they are "the Trainer from two years ago".

The family and hometown lines of Black 2's player (Mom, the house in Aspertia) never fit. Even a Unova start is from Nuvema, not Aspertia. See "Who is Mom?" below.

Script numbers are Black 2's zone 427 (Aspertia City) scripts. Text numbers are its message file's lines.

## Already built

- **The call in Virbank** (`PW_Unova2_EventScript_BiancaCall`): Bianca calls and asks the player to come to Aspertia. There are stranger and known versions.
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

[113] "Congrats on becoming the Champion!": if the player beat Black's League, Hugh says "Champion again! I called it!" instead.

## Still to write (later towns)

These scenes need the same treatment. Each will get a section here before anything is built:

- **Floccesy:** Alder's Ranch scenes. Alder knows the hero; Iris is Champion now.
- **Virbank:** Roxie's Gym. If the player already has the Toxic Badge's equivalent, she can still be battled.
- **Castelia:** Burgh; Iris at the Gym.
- **Driftveil:** Rood, Zorua and N's message (the "former Plasma" scenes). For the hero, Rood says "you are the one who stopped us".
- **The Plasma Frigate, Opelucid, the Giant Chasm:**
  - N, Ghetsis and Colress. N's lines to Black's hero.
  - If the player skipped Black, Hilbert or Hilda is the hero instead.
- **The Pokémon League:** Iris as Champion. Alder's and Cheren's reunions.
- **Hidden Grottoes, PWT, Join Avenue, Pokéstar:** these are the side features. Join Avenue's "{player}'s Avenue" name lines are already written as "Join Avenue" for now.
