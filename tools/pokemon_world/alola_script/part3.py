# Pokémon World: the Alola story - Part 3, Darkness over One Island (see part1.py for the format).
from .beats import N, T, B, Scene

PART = "Part 3 — Darkness over One Island"
INTRO = ("This unlocks once the player is Champion of the festival and has closed all nine wormholes. It starts "
         "500 steps later, wherever the player is.")

SCENES = [
Scene("Gladion's call", "Anywhere", [
    T("AlolaDark_Call",
      (None, "Beep beep beep... The {DEVICE} is ringing!"),
      (None, "..."),
      ("GLADION", "{PLAYER}. It's Gladion. Can you hear me?"),
      ("GLADION", "Something's wrong on One Island. The sky went dark an hour ago. Not cloudy. Dark. Like "
                  "someone switched the sun off."),
      ("GLADION", "Lusamine's readings went off the charts. It's one wormhole. Bigger than all nine of the "
                  "others put together."),
      ("GLADION", "She's already there. Lillie and Hau too. I'm on my way."),
      ("GLADION", "...Hurry."),
      (None, "Click...")),
    N("If the player carries no device, Lillie runs up to them instead, wherever they are."),
    T("AlolaDark_CallLillie",
      ("LILLIE", "{PLAYER}! Oh, thank goodness, I found you!"),
      ("LILLIE", "Please, come to One Island right away! The sky... it's gone completely dark."),
      ("LILLIE", "Mother says there's a wormhole bigger than any we've seen. And it's getting bigger.")),
]),

Scene("One Island in darkness", "One Island", [
    N("The town is dark and tinted, with a heavy, still feeling in the air. The music is Altar of the Sunne / "
      "Moone. The festival decorations are still up, but the plaza is empty. Everyone is indoors."),
    T("AlolaDark_Arrive",
      (None, "The sky over One Island is black..."),
      (None, "There's no moon. No stars. Even the lanterns from the festival seem dimmer than they should be.")),
    N("Townspeople, each in a house or the Pokémon Center:"),
    T("AlolaDark_OldMan", ("OLD MAN", "I've lived here seventy years. I've never once seen the sun just... leave.")),
    T("AlolaDark_Woman", ("WOMAN", "My Pokémon won't stop shaking. Whatever's out there, it's huge.")),
    T("AlolaDark_Boy", ("BOY", "Mom says I can't go look. Is it true there's a giant hole in the sky?")),
    T("AlolaDark_Nurse", ("NURSE", "Please be careful out there. We'll keep everyone safe in here.")),
    T("AlolaDark_Celio",
      ("CELIO", "{PLAYER}! The ground behind my lab cracked open about an hour ago."),
      ("CELIO", "There's a light back there. It isn't any color I have a name for. Lusamine went in to look and "
                "hasn't come out.")),
    N("The cliff east of the Pokémon Center has cracked open at (16,6), and a path leads north into a new clearing."),
]),

Scene("The clearing", "One Island, the new clearing", [
    N("A wide clearing of broken rock. At the far end, the giant wormhole fills half the sky, slowly turning. The "
      "Ultra Space music plays. Lusamine, Lillie, Gladion and Hau stand in a line in front of it."),
    T("AlolaClearing_1",
      ("HAU", "{PLAYER}! You made it! Look at that thing! It's HUGE!"),
      ("LUSAMINE", "It opened behind Celio's lab just after sunset. It has not stopped growing since."),
      ("LUSAMINE", "Whatever is coming through, it is coming soon.")),
    T("AlolaClearing_2",
      ("LILLIE", "The Ultra Beasts on the other side... something is frightening them."),
      ("LILLIE", "I can feel it. They're running. All of them. And they're running toward us."),
      ("GLADION", "Then we hold the line. Right here. Nothing gets past this clearing."),
      ("GLADION", "Two at a time. Stay close, and don't let them reach the town.")),
    T("AlolaClearing_3",
      (None, "The wormhole is flaring!"),
      (None, "Shapes are pouring out of the light!")),
]),

Scene("The barrage (three waves)", "The clearing", [
    N("Each wave is the player and one partner against two Ultra Beasts, with the Ultra Beast battle music. "
      "Lusamine heals the team between waves."),
    T("AlolaWave1_Before",
      ("GLADION", "Here they come! Type: Null was made for exactly this. Let's go!")),
    T("AlolaWave1_After",
      ("GLADION", "Two down. More coming. Don't drop your guard for a second."),
      ("LUSAMINE", "Let me see your Pokémon. ...There. Good as new.")),
    T("AlolaWave2_Before",
      ("LILLIE", "I'm... I'm not scared. I'm not!"),
      ("LILLIE", "I promised myself I'd stop hiding behind other people. Let's do this together, {PLAYER}!")),
    T("AlolaWave2_After",
      ("LILLIE", "We did it! We actually... oh no. There's more!"),
      ("LUSAMINE", "Rest for just a moment. ...There. Lillie, I am proud of you.")),
    T("AlolaWave3_Before",
      ("HAU", "My turn! I've been waiting this whole time!"),
      ("HAU", "Let's show these Ultra Beasts what Alola's got!")),
    T("AlolaWave3_After",
      ("HAU", "Phew... They just keep coming, {PLAYER}!"),
      ("HAU", "I don't know how many more of these we can..."),
      (None, "The wormhole is pulsing! Something even bigger is pushing through the crowd of Ultra Beasts!")),
]),

Scene("Solgaleo and Lunala", "The clearing", [
    N("The music cuts to Battle! Solgaleo & Lunala."),
    T("AlolaLegends_Arrive",
      (None, "Two new portals tear open beside the giant wormhole!"),
      (None, "A blazing white lion and a shining violet bat soar out of them!"),
      (None, "They roar at the Ultra Beasts... and the Ultra Beasts scatter back into the dark!")),
    T("AlolaLegends_Talk",
      ("LILLIE", "Solgaleo... and Lunala! The legends of the sun and the moon!"),
      ("HAU", "Whoa... I thought those were just in Gramps's stories!"),
      ("LUSAMINE", "They came to help. They must have felt the light being stolen too."),
      ("LUSAMINE", "{PLAYER}... one of them is looking straight at you.")),
    N("The player can walk up to either one. Talking to it:"),
    T("AlolaLegends_Choose",
      (None, "{LEGEND} lowers its head toward {PLAYER}..."),
      (None, "It's waiting. Will you take {LEGEND} with you?")),
    T("AlolaLegends_Joined",
      (None, "{LEGEND} joined {PLAYER}'s team!"),
      (None, "It's holding a Z-Crystal that shines just like it does!")),
]),

Scene("Necrozma", "The clearing", [
    N("The moment the player claims one, the giant wormhole goes black. Battle! Necrozma begins."),
    T("AlolaNecrozma_Arrive",
      (None, "The giant wormhole is turning black..."),
      (None, "A jagged, prism-black Pokémon bursts out of it!"),
      ("LUSAMINE", "Necrozma! It feeds on light... That's why the sky went dark! It has been eating the sun!")),
    T("AlolaNecrozma_Fuse",
      (None, "Necrozma lunges at {OTHER}!"),
      (None, "Its body cracks apart and clamps around {OTHER} like armor!"),
      ("LILLIE", "No! It's taking {OTHER}'s light for itself!"),
      ("HAU", "{PLAYER}! I'm with you! Let's go!")),
    N("Battle: the player and Hau against the fused Necrozma (Dusk Mane if it took Solgaleo, Dawn Wings if Lunala), "
      "level 72. It can't be caught."),
    T("AlolaNecrozma_Flee",
      (None, "Necrozma staggers..."),
      (None, "...and dives back into the giant wormhole, dragging {OTHER} with it!"),
      ("LUSAMINE", "It's retreating into Ultra Space! If it gets away with {OTHER}, the light may never come "
                   "back!"),
      ("HAU", "Then we follow it! Come on!")),
    T("AlolaNecrozma_Choice",
      ("GLADION", "No. Look at it. The wormhole's tearing itself apart. It won't hold more than one."),
      ("GLADION", "...{PLAYER}. It has to be you."),
      ("HAU", "...Yeah. Yeah, he's right. You're the strongest one here. Go get 'em."),
      ("LILLIE", "{PLAYER}... please come back safe."),
      ("LUSAMINE", "We will hold the wormhole open from this side for as long as we can. Go!")),
]),

Scene("Ultra Necrozma", "The arena inside the portal", [
    N("A floating platform under a black sky, tinted and rippling, with Ultra Megalopolis playing. Necrozma is at "
      "the far edge."),
    T("AlolaArena_1",
      (None, "The ground here feels like glass. Below it, there is nothing at all..."),
      (None, "Necrozma is waiting at the edge of the platform, with {OTHER} still trapped inside its armor.")),
    T("AlolaArena_2",
      (None, "Necrozma is drinking in every last scrap of light around it!"),
      (None, "Its armor is cracking... {OTHER} is breaking free... no!"),
      (None, "Necrozma burst into a blinding new form!"),
      (None, "Ultra Necrozma!")),
    N("Battle! Ultra Necrozma. Ultra Necrozma, level 75, battled alone. It can't be caught. At the start, its aura "
      "raises all of its stats by one stage."),
    T("AlolaArena_Aura",
      (None, "Ultra Necrozma is surrounded by a blazing aura of light!")),
    T("AlolaArena_After",
      (None, "Ultra Necrozma lets out a shriek of light!"),
      (None, "{OTHER} tears itself free!"),
      (None, "{OTHER} soars away into Ultra Space and vanishes. Necrozma flees after it into the dark..."),
      (None, "Something glittering is left on the ground..."),
      (None, "{PLAYER} found Ultranecrozium Z!")),
]),

Scene("Back on One Island", "The clearing, then the plaza", [
    N("The player steps out and the giant wormhole snaps shut with a sound like thunder. Light floods back into "
      "the sky."),
    T("AlolaDarkEnd_1",
      ("HAU", "{PLAYER}! You're back! And the sun's back! That's two good things!"),
      ("LILLIE", "The light came back the moment you stepped out. You did it. You really did it."),
      ("GLADION", "...You actually pulled it off. Good.")),
    T("AlolaDarkEnd_2",
      ("LUSAMINE", "Necrozma is still out there somewhere. Wounded, and hungry for light."),
      ("LUSAMINE", "It may wander these islands for a while. If you meet it, be careful. But tonight, the Sevii "
                   "Islands are safe. Thanks to you."),
      ("LILLIE", "And {OTHER}... I hope it found its way home."),
      ("HAU", "Hey! We should celebrate! With malasadas!"),
      ("HAU", "...Do they even have malasadas here?"),
      ("GLADION", "No."),
      ("HAU", "Then we're gonna MAKE malasadas!")),
    N("One Island returns to normal and the townspeople come back outside. From now on, Necrozma roams the Sevii "
      "Islands at level 70."),
]),
]
