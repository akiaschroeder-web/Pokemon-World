# Pokémon World: the Paldea story in later Unova - Part 2, the Tera trail.
# See part1.py for the beat types and level bands.

from .beats import N, T, B, Scene

PART = "Part 2 — The Tera trail"
INTRO = ("VAR_PW_PALDEA_STATE 1 or more. Penny's readings lead from Castelia along the route Neo Team Plasma's "
         "Frigate flew. Each stop is a scene with one of the trio and one unique wild Terastallized Pokémon: a "
         "static encounter that glows on the overworld, is Terastallized from its first turn, and can be caught "
         "once. Stops can be done in any order once the player can reach the town; each sets its own flag "
         "(FLAG_PW_PALDEA_STOP_VIRBANK ... _LACUNOSA). They run alongside the main story or after it. The last "
         "stop, Lacunosa, opens only when the other six are done, and points the trail at Giant Chasm. Battles "
         "use the level band for the player's badge count (part1.py LEVELS).")

SCENES = [
Scene("Virbank City — the complex", "Virbank Complex, by the pipes", [
    N("Trigger: enter Virbank Complex with the trail open. Penny crouches by a pipe, laptop open, a glowing "
      "patch of mud at her feet."),
    T("PaldeaVirbank_Penny",
      ("PENNY", "Oh. Um. Hi, {PLAYER}. You found me. I was hoping you would. I don't really like being alone "
                "in big metal places."),
      ("PENNY", "The readings are strong here. Something soaked up a lot of Tera energy and then crawled into "
                "the mud.")),
    N("The mud bubbles. A Paldean Wooper climbs out, glowing, a crystal crown flickering on its head "
      "[FLDEFF_SPARKLE] [cry: Wooper]."),
    T("PaldeaVirbank_Wooper",
      ("PENNY", "That's a Paldean Wooper. They're usually Poison type. That crown means it's Terastallized. "
                "Electric type, by the colour."),
      ("PENNY", "It must have chewed on the pipes. Um. Please catch it before it chews on more pipes.")),
    N("Wild battle: Paldean Wooper, Tera Electric, Terastallized from its first turn. Level: the band's top."),
    T("PaldeaVirbank_After",
      ("PENNY", "Okay. One down. Lots to go."),
      ("PENNY", "...Thanks for coming. I used to hide in my room a lot. Back home. I'm trying not to do that "
                "anymore."),
      ("PENNY", "The trail goes on toward Nimbasa. Nemona's there. She's probably already fighting "
                "something.")),
    N("FLAG_PW_PALDEA_STOP_VIRBANK is set."),
]),

Scene("Nimbasa City — the amusement park", "Nimbasa City, by the Ferris wheel", [
    N("Trigger: walk past the Ferris wheel with the trail open. Nemona is battling a wild Pawmot that zips "
      "through the air above the crowd, glowing [FLDEFF_SPARKLE]. It escapes up the Ferris wheel."),
    T("PaldeaNimbasa_Nemona",
      ("NEMONA", "{PLAYER}! Perfect timing! That Pawmot just beat me! Me! I'm so happy!"),
      ("NEMONA", "It's Tera Flying. It's been riding the Ferris wheel all morning. The staff are kind of mad "
                 "about it."),
      ("NEMONA", "Go get it! And then battle me! Deal? Deal!")),
    N("Wild battle at the top of the Ferris wheel's platform: Pawmot, Tera Flying, Terastallized from its first "
      "turn."),
    T("PaldeaNimbasa_Ready",
      ("NEMONA", "You got it! Okay, okay, okay. My turn. Show me everything!")),
    B("PaldeaNimbasa_Nemona", "TRAINER_PW_PALDEA_NEMONA_1", "Champion Nemona",
      "I've been waiting for this since the docks! Let's go!",
      "Ahh! That was amazing! You're amazing!",
      "Everybody back home is always so busy. It's nice to find someone who just wants to battle."),
    N("Nemona's team: Pawmot, Lycanroc, Goodra and her starter's final form, at the top of the band plus two."),
    T("PaldeaNimbasa_After",
      ("NEMONA", "The trail heads west from here. Driftveil. Arven said he'd go. He likes ports. Fish "
                 "markets. Food stuff."),
      ("NEMONA", "Next time I'm winning. Probably not. But I'll have FUN.")),
    N("FLAG_PW_PALDEA_STOP_NIMBASA is set."),
]),

Scene("Driftveil City — cold storage", "Driftveil City, outside the Cold Storage", [
    N("Trigger: reach the Cold Storage with the trail open. Arven stands at the door with Mabosstiff, holding a "
      "bag of salt."),
    T("PaldeaDriftveil_Arven",
      ("ARVEN", "{PLAYER}. Good. There's a Garganacl in there. It's been eating the warehouse's salt "
                "supply."),
      ("ARVEN", "And it's Terastallized. Ice type. Which makes no sense, but here we are."),
      ("ARVEN", "I tried to bribe it with salt. It ate the salt and kept the warehouse. Your turn.")),
    N("Inside: frost covers the crates. A Garganacl sits in the middle of the room, glowing ice-blue "
      "[FLDEFF_SPARKLE] [cry: Garganacl]. Wild battle: Garganacl, Tera Ice."),
    T("PaldeaDriftveil_After",
      ("ARVEN", "Nice work. Mabosstiff liked watching that."),
      N("Arven kneels and scratches Mabosstiff's ears [walk in place, slow]."),
      ("ARVEN", "He's old. He got sick, a while back. My friends helped me find the herbs that fixed him."),
      ("ARVEN", "That's why I'm doing this. Those Pokémon from the ship had somebody looking after them. "
                "Now they don't."),
      ("ARVEN", "Trail goes north. Mistralton. Penny's meeting you there.")),
    N("FLAG_PW_PALDEA_STOP_DRIFTVEIL is set."),
]),

Scene("Mistralton City — the runway", "Mistralton City, the airport runway", [
    N("Trigger: walk onto the runway with the trail open. Planes are grounded. Penny sits under a wing; above "
      "the hangar, a Bombirdier circles, gleaming like metal."),
    T("PaldeaMistralton_Penny",
      ("PENNY", "The planes can't take off. It keeps dropping rocks on the runway."),
      ("PENNY", "It's Tera Steel. Its feathers are like knives. Um. Please be careful."),
      ("PENNY", "I could hack the runway lights to scare it down. That's a joke. Mostly.")),
    N("The Bombirdier dives and lands on the runway [ShakeCamera, small]. Wild battle: Bombirdier, Tera Steel."),
    T("PaldeaMistralton_After",
      ("PENNY", "The Frigate's trail is getting stronger. We're catching up to where it went."),
      ("PENNY", "Next is Opelucid. And... um. I'd like to battle you there. If that's okay. I want to see if "
                "my Eevee team is good enough.")),
    N("FLAG_PW_PALDEA_STOP_MISTRALTON is set."),
]),

Scene("Opelucid City — the dragon's town", "Opelucid City, the plaza", [
    N("Trigger: reach the plaza with the trail open. Penny stands by the fountain. A Tinkaton is sitting on "
      "the Gym's roof, its hammer glowing dragon-purple."),
    T("PaldeaOpelucid_Penny",
      ("PENNY", "That Tinkaton is Tera Dragon. In a city full of Dragon Trainers. It's been challenging all "
                "of them."),
      ("PENNY", "It's winning.")),
    N("The Tinkaton jumps down from the roof [jump in place] and lands in front of the player. Wild battle: "
      "Tinkaton, Tera Dragon."),
    T("PaldeaOpelucid_Ready",
      ("PENNY", "Okay. My turn. I'm nervous. Don't go easy on me. Please.")),
    B("PaldeaOpelucid_Penny", "TRAINER_PW_PALDEA_PENNY_1", "Penny",
      "Back home, I used to lead a whole group. I'm still learning how to battle in front of people.",
      "...That was fun. I think. Yes. Fun.",
      "Eevee can be anything it wants. I like that about it."),
    N("Penny's team: Jolteon, Flareon, Vaporeon, Umbreon, Leafeon and Sylveon (Terastallizes to Fairy), at the "
      "top of the band plus two."),
    T("PaldeaOpelucid_After",
      ("PENNY", "Arven's at Humilau. He sounded weird on the phone. Quiet. Quieter than normal.")),
    N("FLAG_PW_PALDEA_STOP_OPELUCID is set."),
]),

Scene("Humilau City — the bay", "Humilau City, the pier", [
    N("Trigger: walk onto the pier with the trail open. Arven sits on the edge with his feet over the water. "
      "Mabosstiff lies beside him. Out in the bay, a huge shape glows under the surface."),
    T("PaldeaHumilau_Arven",
      ("ARVEN", "Hey. That's a Dondozo out there. Tera Ice. The sea's freezing around it."),
      ("ARVEN", "There was a Tatsugiri with it earlier. They stick together. Always."),
      N("Arven is quiet for a moment, looking at the water."),
      ("ARVEN", "...My mom studied Pokémon like that. Pokémon from the distant past. She was a professor."),
      ("ARVEN", "She built a time machine. It's a long story. She's gone now. There was an AI of her, after. "
                "It went too."),
      ("ARVEN", "Sorry. Water makes me think. Go get that Dondozo before it freezes the whole bay.")),
    N("The Dondozo rises out of the water with a Tatsugiri riding on its head [ShakeCamera]. Wild battle: "
      "Dondozo, Tera Ice (the Tatsugiri swims away; it can be caught normally in Humilau afterwards)."),
    T("PaldeaHumilau_Ready",
      ("ARVEN", "Okay. I need to hit something. In a healthy way. Battle me.")),
    B("PaldeaHumilau_Arven", "TRAINER_PW_PALDEA_ARVEN_1", "Arven",
      "Don't hold back. Mabosstiff doesn't.",
      "...Ha. Yeah. You're good.",
      "Thanks. I feel better. Don't tell Nemona I said that."),
    N("Arven's team: Greedent, Cloyster, Scovillain, Toedscruel, Garganacl and Mabosstiff (Terastallizes to "
      "Dark), at the top of the band plus two."),
    T("PaldeaHumilau_After",
      ("ARVEN", "Penny says the trail ends past Lacunosa. Last stop. We'll all be there.")),
    N("FLAG_PW_PALDEA_STOP_HUMILAU is set."),
]),

Scene("Lacunosa Town — the wall", "Lacunosa Town, by the east gate", [
    N("Trigger: enter Lacunosa with the six other stops done. Dusk. The trio waits by the gate to Route 13. A "
      "Kingambit stands on the town wall, glowing ghostly violet, and the townspeople have locked their "
      "doors."),
    T("PaldeaLacunosa_Trio",
      ("NEMONA", "{PLAYER}! Everybody's here! The whole team!"),
      ("PENNY", "That Kingambit's Tera Ghost. The people here say a monster comes over the wall at night. "
                "They're really scared."),
      ("ARVEN", "It's just a lost Pokémon. A big, scary, lost Pokémon. Go show it the way.")),
    N("The Kingambit steps down from the wall [walk, slow]. Wild battle: Kingambit, Tera Ghost, at the top of "
      "the band plus three."),
    T("PaldeaLacunosa_After",
      ("NEMONA", "That's all of them! All the Tera Pokémon on the trail!"),
      ("PENNY", "And the trail ends... there."),
      N("Penny turns her laptop around. The light on the map runs north and stops in a huge ring of cliffs."),
      ("PENNY", "Giant Chasm. Right in the middle. That's where the Frigate took the crystal."),
      ("ARVEN", "Then that's where we're going.")),
    N("FLAG_PW_PALDEA_STOP_LACUNOSA is set; VAR_PW_PALDEA_STATE becomes 2 (Part 3)."),
]),
]
