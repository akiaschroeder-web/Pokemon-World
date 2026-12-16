# Pokémon World: the Paldea story in later Unova - Part 3, Giant Chasm.
# See part1.py for the beat types.

from .beats import N, T, B, Scene

PART = "Part 3 — Giant Chasm"
INTRO = ("VAR_PW_PALDEA_STATE 2 or more. Penny's trail ends at the centre of Giant Chasm, where Neo Team "
         "Plasma's Frigate took the Tera crystal. While Black 2's main story is still running there, the "
         "readings are dormant and the trio waits. Once the Giant Chasm finale is over (the Shadow Triad has "
         "taken Ghetsis away: Black 2's own end-of-chasm story flag, id to confirm at build time), returning to "
         "the crater opens a vortex. Past Paradox Pokémon pour out and live in Giant Chasm from then on, and AI "
         "Sada steps out, malfunctioning. Part 3's battle is at a fixed level, since Black 2's chasm finale "
         "comes just before its Pokémon League.")

SCENES = [
Scene("Giant Chasm — asleep", "Giant Chasm, the crater forest's edge", [
    N("Trigger: enter the crater forest with VAR_PW_PALDEA_STATE 2 while Black 2's chasm finale is not done. "
      "The trio has set up camp at the edge of the trees: a tent, a pot on a stove, Penny's laptop on a "
      "rock. Snow falls."),
    T("PaldeaChasm_Wait",
      ("PENNY", "{PLAYER}. The readings are here. Right in the middle of the crater. But they've gone "
                "quiet."),
      ("PENNY", "Like it's asleep. Something's keeping it still. It's so cold here. Colder than it should "
                "be."),
      ("ARVEN", "Neo Plasma's all over this place. That flying ship's parked somewhere close. We can't just "
                "walk in."),
      ("NEMONA", "We could! I'm just saying! We totally could!"),
      ("ARVEN", "We're waiting. Stew's almost ready. Come back when things calm down, {PLAYER}.")),
    N("Until the chasm finale is done, talking to any of them repeats a short line: Nemona offers a battle "
      "that Arven vetoes, Penny says the readings haven't moved, Arven offers stew."),
    T("PaldeaChasm_WaitRepeat",
      ("ARVEN", "Still quiet in there. Eat something. You look like you've been fighting all day.")),
]),

Scene("Giant Chasm — the vortex", "Giant Chasm, the crater's centre", [
    N("Trigger: enter the crater forest after the Shadow Triad has taken Ghetsis away. The cold has eased; "
      "the snow is melting off the trees. The trio waits at their camp and walks with the player to the "
      "centre of the crater."),
    T("PaldeaChasm_Return",
      ("NEMONA", "{PLAYER}! The cold's gone! Whatever was freezing this place stopped!"),
      ("PENNY", "And the readings woke up. All at once. Come look.")),
    N("At the centre of the crater, half-buried in melting snow, lies the Tera crystal: cracked, abandoned when "
      "Neo Plasma fled. It pulses with light [FLDEFF_SPARKLE, repeating]."),
    T("PaldeaChasm_Crystal",
      ("ARVEN", "There it is. They just left it here."),
      ("PENNY", "Don't touch it. It's... um. It's doing something. It's folding.")),
    N("The light around the crystal bends inward, like paper folding [palette tint, crystal colours] "
      "[ShakeScreen]. A vortex opens above it, a spinning ring of Tera light. Through it: a red sky, giant "
      "ferns, crystal cliffs [camera pan up]."),
    T("PaldeaChasm_Vortex",
      ("NEMONA", "That's... that's Area Zero! That's the sky at the bottom of the Great Crater!"),
      ("PENNY", "The crystal's Tera energy is touching Area Zero's. They're the same kind of energy. It "
                "opened a door.")),
    N("A roar. Shapes burst out of the vortex and scatter into the forest: a huge tusked shadow, a pink "
      "blur, a fungal shape, a flutter of ghostly wings [cry: Great Tusk] [cry: Flutter Mane] "
      "[ShakeCamera]. Paradox Pokémon. FLAG_PW_PALDEA_PARADOX is set: from now on Great Tusk, Scream Tail, "
      "Brute Bonnet, Flutter Mane, Slither Wing, Sandy Shocks and Roaring Moon appear wild in Giant Chasm's "
      "crater forest."),
    T("PaldeaChasm_Paradox",
      ("ARVEN", "Paradox Pokémon. From the past. My mom brought them to Paldea with her time machine."),
      ("ARVEN", "They shouldn't be able to come through. The machine's off. It's been off since...")),
    N("The vortex flickers. A figure steps out of the light onto the snow: a woman in a white lab coat, her "
      "outline glitching and stuttering [palette tint, flicker NEW: the sprite's palette jumps between its "
      "own colours and static] [emote ...]. AI Sada."),
    T("PaldeaChasm_Sada",
      ("AI SADA", "Er... error. Location... unknown. Date... unknown. Re-re-research... incomplete."),
      ("AI SADA", "Paradise. I was... protecting paradise. Who are... you?")),
    N("Arven freezes. Mabosstiff steps in front of him and growls."),
    T("PaldeaChasm_Arven",
      ("ARVEN", "...Mom?"),
      N("Arven takes a step forward, stops, takes a step back [step back]."),
      ("ARVEN", "No. No, it's not. It's the AI. It's still not her. It was never her."),
      ("ARVEN", "...Why does it have to look so much like her?")),
    T("PaldeaChasm_Explain",
      ("NEMONA", "{PLAYER}. That's Professor Sada. Well, an AI of her. Arven's mom made it before she died."),
      ("NEMONA", "Her time machine was pulling Pokémon from the past into Paldea. The AI kept it running. "
                 "We stopped it, together."),
      ("PENNY", "The only way to turn the machine off was to go through it. So the AI went into the past. "
                "We thought that was the end."),
      ("PENNY", "Something's wrong with her. Her systems are all scrambled. The trip forward must have broken "
                "something.")),
    T("PaldeaChasm_Attack",
      ("AI SADA", "Th-threat detected. Unknown Trainers. Unknown... region."),
      ("AI SADA", "Paradise must be pro-pro-protected. Paradox Pokémon, defend the research."),
      ("ARVEN", "She doesn't know us. She doesn't know me."),
      ("NEMONA", "Then we'll remind her! {PLAYER}, you're up. Arven can't do this one.")),
    B("PaldeaChasm_AiSada", "TRAINER_PW_PALDEA_AI_SADA", "AI Sada",
      "In-initiating defensive battle protocol.",
      "Sys... systems... restoring...",
      "Diagnostic complete. All systems normal."),
    N("AI Sada's team (fixed, Lv 66-70): Slither Wing, Scream Tail, Brute Bonnet, Flutter Mane, Sandy Shocks "
      "and Roaring Moon (Terastallizes to Dark). [music: Scarlet's AI Sada battle theme if available, else "
      "the strongest trainer battle theme in the game.]"),
]),

Scene("Giant Chasm — systems normal", "Giant Chasm, the crater's centre", [
    N("After the battle, AI Sada's outline stops flickering. Her colours settle. She blinks, looks around, and "
      "looks at Arven."),
    T("PaldeaChasm_Restored",
      ("AI SADA", "Arven."),
      ("AI SADA", "Nemona. Penny. And a Trainer I don't recognise. Thank you. My systems were badly "
                  "damaged."),
      ("AI SADA", "I went into the past to shut down the machine. It worked. But time is not a straight "
                  "road. Part of me stayed caught in the machine's echo."),
      ("AI SADA", "When this crystal's energy touched Area Zero's, the echo pulled me forward. The Pokémon "
                  "nearest the door came with me. I'm sorry for the trouble.")),
    N("Arven doesn't answer. Mabosstiff walks over to AI Sada and sniffs her hand, then sits beside her."),
    T("PaldeaChasm_ArvenTalks",
      ("ARVEN", "...He remembers you. Or he thinks he does."),
      ("AI SADA", "Mabosstiff. You're well. Arven, you took care of him."),
      ("ARVEN", "Yeah. Of course I did. Somebody had to."),
      N("Arven turns away and wipes his face on his sleeve [face away]."),
      ("ARVEN", "You're still not her. I know that. But... I'm glad you're okay. That's stupid, isn't it?"),
      ("AI SADA", "It isn't stupid. Your mother would have been glad too.")),
    T("PaldeaChasm_Next",
      ("PENNY", "Um. What happens now? The Paradox Pokémon are loose. And we never finished the shipment to "
                "Blueberry."),
      ("AI SADA", "The Pokémon from the past will be safe in this crater. It's wild, and quiet, and far from "
                  "people. They'll make it their home."),
      ("AI SADA", "As for me... I'd like to stay with the three of you. If you'll have me. There's a great "
                  "deal I don't understand yet about this place."),
      ("NEMONA", "Yes! Obviously! Arven? ...Arven?"),
      ("ARVEN", "...Fine. Yeah. You can come. But you're not cooking.")),
    T("PaldeaChasm_ScarletBook",
      ("AI SADA", "{PLAYER}. Before anything else, I'd like you to have this."),
      ("AI SADA", "The Scarlet Book. An old expedition journal from Paldea's Great Crater. It's where Professor "
                  "Sada's research began. I carried a copy through the machine."),
      ("AI SADA", "Its author saw things no one believed. Perhaps you'll see more of them."),
      (None, "{PLAYER} received the Scarlet Book!")),
    N("ITEM_SCARLET_BOOK (a new Key Item: 'An old journal of an expedition into Paldea's Great Crater, written by "
      "an explorer named Heath. Its pages are full of strange Pokémon from the distant past.')"),
    N("Penny laughs. Nemona laughs louder. Even Arven almost smiles. The vortex above the crystal shrinks to a "
      "small, spinning glimmer, but doesn't close. Penny glances at it and says nothing."),
    T("PaldeaChasm_Thanks",
      ("NEMONA", "{PLAYER}, thank you. For everything. The docks, the trail, all of it."),
      ("PENNY", "You helped us find a lot of lost things. Pokémon. And... other things."),
      ("ARVEN", "If you're ever in Paldea, come find me. I'll make you the best sandwich of your life."),
      ("NEMONA", "And I'll battle you! Every day! Forever!")),
    N("FLAG_PW_PALDEA_DONE is set. The trio and AI Sada stay at the camp in the crater for now; after this, "
      "Nemona offers a daily battle there (a rematch at the strongest level band, Lv 64-68). The glimmer stays "
      "above the crystal: the Paldea story is done for now, with room to continue later."),
]),

Scene("Nacrene City — the Violet Book", "Nacrene City, the museum's library", [
    N("Trigger: talk to Lenora in the Nacrene Museum's library with the Scarlet Book in the Bag (any time "
      "after Part 3)."),
    T("PaldeaLenora_Book",
      ("LENORA", "{PLAYER}! What's that you're carrying? May I see? Oh my."),
      ("LENORA", "Heath! I know that name! A Paldean explorer who went down into the Great Crater, centuries ago."),
      ("LENORA", "Most people think his journals are fairy tales. But our library has a copy of the other one!"),
      ("LENORA", "There were two. The Scarlet Book tells of Pokémon from the distant past. The Violet Book tells "
                 "of Pokémon from a distant future. Nobody knows how he saw both."),
      ("LENORA", "Here. A Trainer who carries one should carry the pair. Bring it back one day and tell me what "
                 "you found!"),
      (None, "{PLAYER} received the Violet Book!")),
    N("ITEM_VIOLET_BOOK (a new Key Item: 'A copy of the explorer Heath's other journal of Paldea's Great Crater. "
      "Its pages are full of strange, metallic Pokémon from the distant future.') Later talks: Lenora asks if "
      "the player has found anything from the Violet Book yet, and after the future rift opens, she wants to "
      "hear all about it."),
]),

Scene("Giant Chasm — the future rift", "Giant Chasm, the crater's centre", [
    N("Trigger: stand by the glimmer above the Tera crystal with the Violet Book in the Bag, any time after "
      "Part 3, as long as Shadow Mission 10 is not active (VAR_PW_SHADOW_MISSION isn't Unova Mission 10). "
      "During Mission 10 the book's pages only flutter: 'The Violet Book's pages flutter. Something is holding "
      "the rift shut.'"),
    N("The Violet Book glows in the player's hands [palette tint, violet]. The glimmer spins faster and "
      "opens into a vortex again, its light cold and blue this time [ShakeScreen]. Through it: the same crater, "
      "but full of metal and light [camera pan up]."),
    N("Shapes burst out and scatter into the forest: a rolling metal tusk, a flash of icy wings, a pair of "
      "great iron fists [cry: Iron Treads] [cry: Iron Bundle] [ShakeCamera]. FLAG_PW_PALDEA_FUTURE is set: from "
      "now on Iron Treads, Iron Bundle, Iron Hands, Iron Jugulis, Iron Moth, Iron Thorns and Iron Valiant "
      "appear wild in Giant Chasm's crater forest as well."),
    N("Branch: AI Sada and the trio are at the camp (before the Unova Shadow chapter's Mission 10):"),
    T("PaldeaRift_Sada",
      ("PENNY", "That's not the past. Those are... future Paradox Pokémon. Like the ones in Violet's records."),
      ("AI SADA", "The book carries the crater's other half. The future. Professor Sada always wondered about it."),
      ("ARVEN", "Great. Now we've got both. Mom would've loved this."),
      ("NEMONA", "Future Pokémon to battle! {PLAYER}, you're the best!")),
    N("Branch: after the Unova Shadow chapter (AI Sada and Arven are gone; Nemona and Penny watch the rift):"),
    T("PaldeaRift_After",
      ("PENNY", "Future Paradox Pokémon. From the Violet Book. The rift answered it."),
      ("PENNY", "...If it can open for a book, maybe it can open for Arven, too. Someday."),
      ("NEMONA", "It will. And when it does, we'll be right here. With some new friends to battle!")),
    N("The vortex shrinks back to its glimmer. FLAG_PW_PALDEA_FUTURE stays set."),
]),
]
