# Pokémon World: the Alola story - Part 2, the Ultra Wormhole story (see part1.py for the format).
from .beats import N, T, B, Scene

PART = "Part 2 — The Ultra Wormhole story"
INTRO = ("This runs alongside the Island Challenge. It opens on Three Island after the player clears Mallow's Trial, "
         "and ends once all nine wormholes are closed.")

SCENES = [
Scene("Lusamine's reveal", "Three Island, 13,21", [
    N("When the player walks into the middle of Three Island after Mallow's Trial, the music fades and Lusamine's "
      "theme begins. Lusamine, Lillie and Gladion are waiting, with Aether Employees in white on either side. Hau "
      "runs in from the port halfway through."),
    T("AlolaReveal_1",
      ("LILLIE", "Oh! Excuse me... You must be {PLAYER}. Hau hasn't stopped talking about you since the festival "
                 "began."),
      ("LILLIE", "I'm Lillie. I'm Professor Kukui's assistant. Well, I was. Now I'm studying on my own."),
      ("GLADION", "...Gladion. Lillie's brother."),
      ("LILLIE", "He's happy to meet you. He's just bad at showing it.")),
    T("AlolaReveal_2",
      ("LUSAMINE", "Lillie, dear, let them breathe."),
      ("LUSAMINE", "I am Lusamine, president of the Aether Foundation. Forgive me for skipping the pleasantries, "
                   "{PLAYER}. There is no time for them."),
      ("LUSAMINE", "The festival is wonderful, truly. But it is not the only reason the Aether Foundation sailed "
                   "all this way to the Sevii Islands."),
      ("LUSAMINE", "Our instruments have been picking up Ultra Wormhole activity across these islands. Small "
                   "ones, flickering open and shut for weeks.")),
    T("AlolaReveal_3",
      ("HAU", "{PLAYER}! Lillie! Wait for me! ...What'd I miss?"),
      ("GLADION", "Ultra Wormholes. Here."),
      ("HAU", "Wait, here here? Like, on these islands?")),
    T("AlolaReveal_4",
      ("LILLIE", "Ultra Wormholes are doorways to other worlds. We call those worlds Ultra Space."),
      ("LILLIE", "Pokémon called Ultra Beasts live on the other side. They're powerful, and strange, and very, "
                 "very far from home."),
      ("LILLIE", "If a wormhole stays open long enough, an Ultra Beast can wander through. And when they do, "
                 "they're frightened and lost."),
      ("LILLIE", "A frightened Ultra Beast can hurt people without meaning to. I've seen it happen.")),
    T("AlolaReveal_5",
      ("LUSAMINE", "There are nine wormholes that have not closed on their own. Each has an Ultra Beast waiting "
                   "just inside."),
      ("LUSAMINE", "Someone must step through, calm what waits there, and let the wormhole close behind them."),
      ("LUSAMINE", "I have seen your battles on Kindle Road and in Berry Forest, {PLAYER}. I would like that "
                   "someone to be you."),
      ("GLADION", "I'll be watching the ones on Six Island. Don't get in my way."),
      ("LILLIE", "Brother! ...He means good luck."),
      ("HAU", "And I'll be cheering! From very far away! Those things sound scary!")),
    T("AlolaReveal_6",
      ("LUSAMINE", "Our scanners have found them all. Cape Brink, Berry Forest, Mt. Ember and Icefall Cave."),
      ("LUSAMINE", "Five Isle Meadow, Pattern Bush, Altering Cave, Sevault Canyon and the Tanoby Ruins."),
      ("LUSAMINE", "Be careful. Ultra Space is beautiful, but it is not kind to those who do not belong there.")),
]),

Scene("Entering a wormhole", "All nine wormholes", [
    N("Each wormhole is a glowing, swirling ring on the island. Talking to it asks first."),
    T("AlolaWormhole_Ask",
      (None, "The air around the light is humming..."),
      (None, "It feels like something is calling from the other side. Step through the Ultra Wormhole?")),
    N("Inside, the world is tinted toward Ultra Space's purples and teals, the screen ripples gently, and each "
      "world plays its own music. The Ultra Beast stands in the middle; walking up to it starts the battle."),
    T("AlolaWormhole_Beast",
      (None, "A strange Pokémon is waiting..."),
      (None, "It doesn't belong here. It's looking at {PLAYER} like it doesn't understand where it is!")),
    N("After the battle, whether the Ultra Beast was caught or not:"),
    T("AlolaWormhole_Calm",
      (None, "The world around {PLAYER} is growing quiet..."),
      (None, "The wormhole behind {PLAYER} is starting to fade. It's time to go back!")),
    N("Stepping back through returns the player to the island, and the wormhole there is gone."),
    T("AlolaWormhole_Closed",
      (None, "With a soft hiss, the Ultra Wormhole folded in on itself and vanished.")),
]),

Scene("One line per world", "Inside each wormhole", [
    N("This line shows the moment the player arrives in each world."),
    T("AlolaWorld_Nihilego", (None, "It's dark and cold, like the bottom of the sea... Something is drifting in "
                                    "the deep.")),
    T("AlolaWorld_Buzzwole", (None, "Huge plants tower overhead. Somewhere nearby, something is flexing...")),
    T("AlolaWorld_Pheromosa", (None, "White sand stretches on forever. Something graceful is watching from far "
                                     "away.")),
    T("AlolaWorld_Xurkitree", (None, "Machines hum and spark in every direction. The air smells like a storm.")),
    T("AlolaWorld_Celesteela", (None, "A crater lies under a starless sky. Something enormous is standing very, "
                                      "very still.")),
    T("AlolaWorld_Kartana", (None, "Giant trees and wooden walkways... Something sharp rustles like paper.")),
    T("AlolaWorld_Guzzlord", (None, "Ruined buildings everywhere. Something is chewing on the rubble.")),
    T("AlolaWorld_Stakataka", (None, "Stone walls stacked impossibly high... One of them just moved.")),
    T("AlolaWorld_Blacephalon", (None, "Fireworks are going off with no one to watch them. Someone is "
                                       "laughing.")),
]),

Scene("Gladion", "Six Island Pattern Bush, 4,8", [
    N("Gladion stands in front of Pheromosa's wormhole, arms folded, his Silvally beside him. Gladion's theme "
      "plays as he turns around."),
    T("AlolaGladion_Before",
      ("GLADION", "You came."),
      ("GLADION", "Lusamine thinks you can handle these on your own. Lillie thinks so too."),
      ("GLADION", "I've been inside an Ultra Wormhole before. It's not a place for people who aren't sure of "
                  "themselves."),
      ("GLADION", "So before you go in, I want to be sure. Prove it.")),
    B("AlolaGladion", "TRAINER_PW_ALOLA_GLADION",
      "Don't hold back. I won't.",
      "...Tch. You're strong. Stronger than I thought.",
      "Go on. The wormhole's yours."),
    T("AlolaGladion_Gift",
      ("GLADION", "...Wait."),
      ("GLADION", "Take this one with you. Its name is Type: Null."),
      ("GLADION", "It was made to fight Ultra Beasts. By people who didn't care what it wanted."),
      ("GLADION", "It deserves a Trainer who can keep up. And who'll treat it right."),
      (None, "{PLAYER} received Type: Null!"),
      ("GLADION", "...Don't make me regret it.")),
]),

Scene("All nine closed", "One Island plaza", [
    N("The scene plays the next time the player enters One Island after closing the last wormhole. The festival is "
      "still going, and Lusamine, Lillie and Gladion are waiting by the fountain."),
    T("AlolaWormholesDone_1",
      ("LILLIE", "{PLAYER}! You're safe!"),
      ("LUSAMINE", "The readings have gone silent. Every wormhole on the Sevii Islands has closed."),
      ("LUSAMINE", "Nine worlds, nine frightened Pokémon, and not one person hurt. Thank you, {PLAYER}. Truly.")),
    T("AlolaWormholesDone_2",
      ("LUSAMINE", "One of our researchers found this little one alone near a wormhole on Five Island."),
      ("LUSAMINE", "It has been watching you from the window of our ship every time you passed. It has taken "
                   "quite a liking to you."),
      (None, "{PLAYER} received Poipole!"),
      ("LILLIE", "And this is from me. It's the Psychium Z."),
      ("LILLIE", "I found it while studying the wormholes. I think you'll put it to better use than I would.")),
    T("AlolaWormholesDone_3",
      ("LILLIE", "I'm so glad nobody got hurt. Not the people... and not the Ultra Beasts."),
      ("GLADION", "...Not bad."),
      ("LILLIE", "That's his way of saying amazing.")),
]),
]
