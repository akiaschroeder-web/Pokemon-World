# Pokémon World: the Kalos update - Part 5, the roof. Format: see part1.py.

from .beats import N, T, B, Scene

PART = "Part 5 — The roof"
INTRO = ("After the Hyperspace League. {HERO} talks with the player in Team MZ's room, then battles them on the "
         "Department Store roof: Chikorita's, Tepig's and Totodile's final forms, two Lumiose Pokémon, and Mega "
         "Floette (Eternal Flower). Afterwards {HERO} gives the player Floette and its Floettite. Team MZ stays "
         "in Goldenrod; each member can be battled once a day. In rematches {HERO} uses Florges in Floette's "
         "place, and a random one of the three starters holds its Mega Stone.")

SCENES = [
Scene("The talk", "Team MZ's room", [
    N("Morning light [palette tint: warm, faint]. The room is quieter than usual. Lida is asleep at the table "
      "on a pile of fabric; Naveen has put a jacket over her shoulders. {FRIEND} is reading a report and "
      "pretending not to listen. {HERO} is at the window with Floette and the flower. When the player walks "
      "in, {HERO} doesn't turn."),
    T("KalosTalk_Hero",
      ("{HERO}", "Floette brought two flowers this morning."),
      N("{HERO} turns from the window at last [face down]."),
      ("{HERO}", "It's never done that before."),
      N("{FRIEND} lifts the report higher, in front of their face [walk in place, slow]."),
      ("{FRIEND}", "...I'm not listening. I'm reading. This graph is very interesting."),
      N("{HERO} walks across from the window and stops beside the player [walk, slow]; both face the "
        "window [face]."),
      ("{HERO}", "{PLAYER}. Can I tell you something? I haven't said it to anyone. Not even {FRIEND}."),
      ("{FRIEND}", "I'm still reading."),
      ("{HERO}", "When AZ left Floette to all of us... I was scared to take it. I thought, I'm not old enough, "
                 "or good enough, or sad enough. He'd waited three thousand years. Who was I?"),
      N("{HERO} walks back to the sill [walk 2, slow] and touches the glass [walk in place]."),
      ("{HERO}", "So I've been careful. Every day. Holding Floette like it'd break. Ramos saw it. Grant saw "
                 "it. Valerie saw it. Everyone saw it except me."),
      N("Lida stirs in her sleep [walk in place]; Naveen gets up and tucks the jacket back over her "
        "[walk 1] [walk in place] [step back]."),
      ("{HERO}", "Last night, in the Hall of Fame, {CHAMP} asked me if AZ was happy at the end."),
      ("{HERO}", "And I said yes. And I realised I'd never said it out loud before. Not once."),
      ("{HERO}", "He was happy. He let go of everything, at the end. Even Floette. He trusted us to carry it."),
      N("{HERO} turns to face the room [face down]."),
      ("{HERO}", "...I don't think I've let go of anything.")),
    N("Floette leaves the window and floats to the player. It stays there. It doesn't go back. "
      "[FLDEFF_SPARKLE] [emote heart, from Floette]. {FRIEND} quietly puts the report down."),
    T("KalosTalk_Floette",
      ("{HERO}", "It keeps doing that. Since the first day you came into this room."),
      ("{HERO}", "I think Floette wants to see more than one city. More than one window. AZ kept it in one "
                 "place for so long. For his own sake. He knew it, too."),
      N("{HERO} walks to the player [walk] and stops a tile away."),
      ("{HERO}", "So. The roof. Our battle."),
      ("{HERO}", "If you win, Floette goes with you. If I win... it still goes with you. I've decided. "
                 "But I want to battle you with Floette one last time. Properly. Everything."),
      ("{HERO}", "I want Floette to see what it's choosing."),
      N("{FRIEND} stands up [jump in place, small] and comes round the table [walk]."),
      ("{FRIEND}", "...{HERO}. Are you sure?"),
      ("{HERO}", "No. That's how I know I should."),
      N("{FRIEND} looks at {HERO} a long moment, then nods [walk in place, slow]."),
      ("{FRIEND}", "...Okay. Okay! Then I'm coming to watch. Everyone is. Lida! Wake up! We're going to the "
                   "roof!"),
      N("{FRIEND} shakes Lida's chair [walk in place, fast] [ShakeCamera, tiny]. Lida doesn't move."),
      ("LIDA", "Mmf... croissant...?"),
      N("Naveen stands [walk 1] and gathers up his sketchbook."),
      ("NAVEEN", "Let her sleep. I'll carry her if I have to. I'm not missing this."),
      N("Everyone starts to move: Naveen steers a sleepy Lida to the door [walk, slow, weaving]; "
        "{FRIEND} follows them out [walk]. {HERO} goes last, stops at the door, and looks back [face "
        "player]."),
      ("{HERO}", "Whenever you're ready, {PLAYER}. I'll be up there.")),
]),

Scene("The roof", "GoldenrodCity_DepartmentStore_7F_Hns, {HERO} at 16,9, the player at 16,11", [
    N("Sunset [palette tint: orange]. Wind [weather: none, but FLDEFF_ASH recoloured as petals drifts across "
      "the roof from the left, looping, slow]. Team MZ stands along the railing: {FRIEND}, Naveen holding a "
      "sleepy Lida upright, Korrina and Lucario. {HERO} faces the player; Floette floats between them. When "
      "the player reaches (16,11) the camera pulls back to show the city [camera pan, up]. [music: Z-A's final "
      "battle theme (MUS_STREAM_ZA_VS_TAUNIE_FINAL), from here through the battle]."),
    T("KalosRoof_Before",
      ("{HERO}", "In Lumiose, I always battled because something was going wrong. A Rogue Mega. A falling "
                 "tower. Somebody in trouble."),
      N("{HERO} walks to the railing and looks out over the city [walk right 2, face up]."),
      ("{HERO}", "Nothing's going wrong now. Nobody's in danger. It's just you, and me, and a sunset."),
      N("{HERO} walks back to (16,9) [walk] and faces the player."),
      ("{HERO}", "I didn't know a battle could feel like this. Thank you for showing me."),
      N("Floette rises between them [walk up, slow]; along the railing, Team MZ lean in [walk in place,"
        " all]."),
      ("{HERO}", "Floette. Let's show them everything. One more time."),
      (None, "Floette glows. Not softly this time. Brilliantly.")),
    B("KalosHeroBattle", "TRAINER_PW_KALOS_HERO", "Team MZ's {HERO} (Chikorita's, Tepig's, Totodile's lines; two "
      "Lumiose Pokémon; Mega Floette, Eternal Flower)",
      "Team MZ's {HERO}. With Floette. Let's go.",
      "...Ha. Haha. I lost. And I'm laughing. I didn't know I could do that either.",
      "That's the best battle I've ever had. Thank you."),
    N("After the battle: Floette Mega Evolved for the last battle; now it reverts in a shower of light "
      "[FLDEFF_SPARKLE, many, rising, white and red]. It floats to the player and stays."),
    T("KalosRoof_After",
      ("{HERO}", "Floette. Go on."),
      N("Floette floats halfway [walk down 1, slow], stops, and turns back [face up]. {HERO} nods [walk"
        " in place]."),
      (None, "Floette drifted over to {PLAYER}, and looked back once at {HERO}."),
      ("{HERO}", "I'll be right here. In Goldenrod, or Lumiose, or wherever. You can always come back to visit."),
      N("{HERO} walks up to the player [walk 1]."),
      ("{HERO}", "But go see things. Lots of things. He'd have wanted you to."),
      (None, "{HERO} held out a small stone, glowing faintly pink and white."),
      ("{HERO}", "Floette's Floettite. For Mega Evolution. Korrina says you're ready. I think so too.")),
    T("KalosRoof_GotFloette",
      (None, "{PLAYER} received FLOETTE!")),
    T("KalosRoof_FloetteToPC",
      (None, "There's no room in the party, so Floette was sent to the PC.")),
    T("KalosRoof_GotFloettite",
      (None, "{PLAYER} received the FLOETTITE!")),
    N("Floette is added to the party (or the PC). It is AZ's Floette: Eternal Flower form, with an "
      "original-trainer name that says AZ and a ribbon or mark the owner chooses."),
    T("KalosRoof_Team",
      N("Team MZ come away from the railing in a rush [walk, fast]: Korrina first, skating, Lucario "
        "behind; Lida half awake and weaving [walk, weaving]."),
      ("KORRINA", "That was the best thing I've ever seen! I'm going to talk about it for a year! Lucario, "
                  "tell them!"),
      ("LIDA", "I was awake for the whole thing! Mostly! The last half! That ending was SO good!"),
      N("Naveen hugs the sketchbook to his chest [walk in place, slow] and turns it away when Lida "
        "tries to look [face away]."),
      ("NAVEEN", "...I drew it. All of it. Don't look yet. It's not finished."),
      ("NAVEEN", "It'll never be finished. That's the good kind."),
      N("{FRIEND} walks up to the player [walk]."),
      ("{FRIEND}", "{PLAYER}. You know what AZ would have said?"),
      N("{FRIEND} nods. Very slowly [walk in place, slow, x2]."),
      ("{FRIEND}", "...Nothing, probably. He'd have nodded. Very slowly. Like this."),
      ("{FRIEND}", "And then he'd have said thank you. By name. So... thank you, {PLAYER}."),
      N("Everyone lines up behind {FRIEND} [walk, all] and, together, they bow [walk in place, all]."),
      ("{FRIEND}", "From all of Team MZ. And from him.")),
    N("A last beat: the sun sets [palette tint: deepen to dusk]. One white petal drifts across the roof and out "
      "over the city. The camera follows it, then holds on Goldenrod's lights coming on [camera pan]. "
      "[fade to black, slow]. Fade back in on the roof, night, Team MZ gone, only the player."),
    T("KalosRoof_Night",
      (None, "Floette is turning slowly in the night air, looking at the lights of Goldenrod."),
      N("Floette drifts to the railing [walk]; the player comes to stand beside it [player: walk]."),
      (None, "It seems to like them.")),
]),

Scene("Floette and the window", "Team MZ's room, the window, after the roof", [
    N("With Floette in the party, examining the window: Floette comes out of its ball "
      "[FLDEFF_POKEBALL_TRAIL] and lays a new flower on the sill, beside the old one [FLDEFF_SPARKLE]."),
    T("KalosWindow_Floette",
      (None, "Floette came out to place a fresh white flower beside the old one on the windowsill."),
      N("Floette floats back to the player [walk 1] and spins once [face left, up, right, down]."),
      (None, "Then it came back to {PLAYER}'s side, as if to say: that's done. Where next?")),
]),

Scene("Team MZ in Goldenrod", "Team MZ's room, daily rematches", [
    N("Each member offers a battle once a day (talk; YES/NO). Levels about 75-80. If refused, their idle line."),
    N("Staging: the room stays lively after the roof: Lida practises at the mirror (spins), Naveen "
      "sketches, Korrina paces with Lucario, {FRIEND} carries the report between the table and the "
      "window, {HERO} sits by the window with Florges. For a rematch, the member walks to the middle of"
      " the room to face the player [walk] and goes back afterwards [walk]."),
    B("KalosRematchFriendBattle", "TRAINER_PW_KALOS_FRIEND_REMATCH", "Team MZ's {FRIEND}",
      "The board can wait! Battle time! I need this. Please. I've been reading graphs since breakfast.",
      "Lost again! Totally worth it. Back to the graphs.",
      "Same time tomorrow? It's in my calendar. I put it in my calendar. It's the only thing in my calendar "
      "I'm looking forward to."),
    B("KalosRematchLidaBattle", "TRAINER_PW_KALOS_LIDA_REMATCH", "Team MZ's Lida",
      "I've been working on a new routine! For battles! Staryu knows all the steps! Watch!",
      "Missed a step. Only one! I'm counting that as a win, actually.",
      "I didn't hesitate once that time. Not once. Did you notice? You noticed. I can tell."),
    B("KalosRematchNaveenBattle", "TRAINER_PW_KALOS_NAVEEN_REMATCH", "Team MZ's Naveen",
      "...Fine. One battle. I'm only doing this to see how the jacket moves.",
      "...The sleeve works. I knew it would.",
      "I still don't like battling. I like battling you. Those are different. Don't tell Lida."),
    B("KalosRematchKorrinaBattle", "TRAINER_PW_KALOS_KORRINA_REMATCH", "Gym Leader Korrina",
      "Lucario's been waiting all day! I've been waiting all day! We've both been waiting all day! Go!",
      "AAAH! Okay! Good battle! GREAT battle!",
      "I told Grandpa about the memory me. He laughed so hard he had to sit down. Then he got very quiet and "
      "hugged me. Grandpas are like that."),
    B("KalosRematchHeroBattle", "TRAINER_PW_KALOS_HERO_REMATCH", "Team MZ's {HERO} (Florges in Floette's place; one "
      "starter Mega Evolves)",
      "...Again? Yeah. Again.",
      "Ha. Still fun. Still the best.",
      "Florges is from Lumiose's flower market. I picked one up after you left with Floette. It's... different. "
      "It's mine. That's nice too."),
    N("Asking for the day's battle (each member's once a day; NO: their idle line)."),
    T("KalosRoom_RematchAsk",
      (None, "Battle with them today?")),
    T("KalosRoom_HeroAfter",
      ("{HERO}", "How's Floette? ...Good. Good."),
      ("{HERO}", "I sleep better now. I didn't notice I wasn't sleeping before.")),
    T("KalosRoom_FriendAfter",
      ("{FRIEND}", "We're staying in Goldenrod a while longer. Quasartico wants a permanent Royale here. "
                   "Permanent! With an office! I have to hire people! I'm terrified!"),
      ("{FRIEND}", "You'll visit, right? Honorary members visit. It's in the rules. I just made it a rule.")),
    T("KalosRoom_LidaAfter",
      ("LIDA", "I found the PERFECT croissant. Finally. In Goldenrod. Behind the Game Corner. I'm not telling "
               "anyone where. Okay, I'm telling you. It's behind the Game Corner.")),
    T("KalosRoom_NaveenAfter",
      ("NAVEEN", "The drawing of the roof is finished. I lied. It is finished. I didn't want it to be."),
      ("NAVEEN", "...It's on the wall. Over there. Don't look at it while I'm in the room.")),
    T("KalosRoom_KorrinaAfter",
      ("KORRINA", "I've been thinking about the memory me. She was so sure of everything."),
      ("KORRINA", "I'm not sure of anything anymore. And I'm way stronger. Funny how that works.")),
]),

Scene("Key items", "descriptions", [
    T("KalosItem_RoyaleCard",
      (None, "A card from the Goldenrod Royale. It shows your rank and buzzes when you rank up.")),
    T("KalosItem_ZygardeCube",
      (None, "A cube that gathers Zygarde Cells and Cores. It hums when Cells are close by.")),
    T("KalosItem_HyperspaceRing",
      (None, "A small golden ring left by Hoopa. Hold it up at Goldenrod's crossroads to open the way to "
             "Hyperspace Johto.")),
    T("KalosItem_TeamMZBadge",
      (None, "Team MZ's badge: an M and a Z swept together in bright enamel. It marks an honorary member.")),
]),
]
