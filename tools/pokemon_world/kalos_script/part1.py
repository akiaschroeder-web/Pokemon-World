# Pokémon World: the Kalos update - Part 1, Team MZ comes to Goldenrod.
# Source of truth for the dialogue: tools/pokemon_world/kalos_script/build.py turns it into
# data/scripts/pw_kalos_text.inc (game text) and the script doc's markdown.
#
# Beats:  N("stage direction")                                  doc only; effects are named in [brackets]
#         T("Label", ("SPEAKER", "text"), ...)                    one message (each tuple = a new speaker box)
#         B("Name", "TRAINER_CONST", who, intro, defeat, after)   a battle's three lines
# Placeholders: {PLAYER}; {FRIEND} Taunie (Urbain if the player is Paxton); {HERO} Paxton (Harmony if the
# player is Paxton); {CHAMP} Calem (Serena if the player is Calem); {RANK} a Royale rank.
#
# Effects named in the stage directions are the engine's own unless marked NEW:
#   [fade to black/white], [ShakeCamera], [ShakeScreen], [camera pan] (SpawnCameraObject), [emote !], [emote !!],
#   [emote ?], [emote heart], [emote ...], [FLDEFF_SPARKLE], [FLDEFF_PHOTO_FLASH], [FLDEFF_RAYQUAZA_SPOTLIGHT],
#   [FLDEFF_ASH], [FLDEFF_POKEBALL_TRAIL], [FLDEFF_OW_ENCOUNTER_SPAWN_ANIM], [weather: ...], [darkness]
#   (setflashlevel), [palette tint] (PW_AlolaTintMapPalettes' blend), [cry: Species], [music: ...].
# Movement (applymovement): [walk], [walk, fast/slow], [face ...], [step back], [jump in place],
#   [walk in place] (a gesture: nod, bow, laugh), [slide] (ice); "player:" marks the player's own movement.
#   An N(...) inside a T(...) runs between that message's text boxes, which become <label>_2, _3, ...
#   Characters should never just stand through a scene: give each speaker a beat of movement.

from .beats import N, T, B, Scene

PART = "Part 1 — Team MZ comes to Goldenrod"
INTRO = ("The Kalos update starts after the player has cleared Johto's Indigo League and freed the Radio Tower "
         "(VAR_GOLDENROD_CITY_STATE 10 or more). Lumiose City's Team MZ has come to Goldenrod: Quasartico, now run "
         "by {FRIEND}, is bringing the Z-A Royale to Johto's biggest city as a sister-city festival. "
         "The cast: {FRIEND} (Taunie, or Urbain if the player is Paxton), Team MZ's founder and Quasartico's new "
         "head; Naveen, a fashion designer who would rather sketch than battle; Lida, a dance student with a "
         "Staryu and a weakness for croissants; Korrina, Shalour's Gym Leader and Mega Evolution's keeper, along "
         "for the Royale's Mega battles; and {HERO} (Paxton, or Harmony if the player is Paxton), the quiet "
         "Trainer who saved Lumiose, now caring for AZ's Floette. AZ died soon after Lumiose was saved and left "
         "Floette and Hotel Z to Team MZ. The update is about what people leave behind, and who carries it next. "
         "Assumption to check: in the room, the spot the plan gives Urbain (4,5) is {HERO}'s.")

SCENES = [
Scene("Goldenrod — a collision", "GoldenrodCity_Hns, 33,33", [
    N("Trigger: the player steps onto the crossroads south of the Radio Tower with the Indigo League cleared. "
      "[music: Z-A's Lumiose City theme (MUS_STREAM_ZA_LUMIOSE_CITY) fades in over Goldenrod's.] {FRIEND} comes running north from the "
      "station road with an armful of flyers, looking back over a shoulder, and walks straight into the player. "
      "[ShakeCamera, small] Both get [emote !]. Flyers scatter: [FLDEFF_ASH] recoloured as paper, drifting "
      "on the wind (NEW recolour only)."),
    T("KalosMeet_Bump",
      ("{FRIEND}", "Whoa! Sorry, sorry! I wasn't looking, I was counting crossroads, and Goldenrod has SO many "
                   "crossroads..."),
      ("{FRIEND}", "Oh no, the flyers. Lida spent all night on those. If even one of them ends up in a fountain "
                   "she'll never let me hear the end of it.")),
    N("The player helps. Each press of A picks one up; the last one lands face-up and the camera holds on it "
      "for a beat: a stylised Z and A over Goldenrod's skyline."),
    T("KalosMeet_Flyer",
      (None, "The flyer reads: THE Z-A ROYALE COMES TO GOLDENROD! Climb from Rank Z to Rank A! "
             "Ask Team MZ for your Royale Card!"),
      N("{FRIEND} straightens up with the flyers hugged to their chest and turns to the player [face "
        "player]."),
      ("{FRIEND}", "You're a lifesaver. Thank you, um..."),
      N("{FRIEND} stops, leans in for a closer look [walk in place, slow, facing the player], then "
        "jumps [jump in place] [emote !!]."),
      ("{FRIEND}", "...Wait. Wait wait wait. I know that face. You're {PLAYER}! Johto's new Champion!"),
      ("{FRIEND}", "They played your Hall of Fame on the radio the night we got in. The whole hotel lobby went "
                   "quiet to listen. Even the bellhop!")),
    N("{FRIEND} tucks the flyers under one arm; the two shake hands [walk in place, both, facing each "
      "other]."),
    T("KalosMeet_Intro",
      ("{FRIEND}", "I'm {FRIEND}. I'm from Lumiose City, over in Kalos. I run Team MZ."),
      ("{FRIEND}", "Well. I started Team MZ. These days I also run a company called Quasartico, which is a long "
                   "story with a lot of paperwork in it."),
      N("{FRIEND} turns to look up at the Radio Tower [face up], then back [face player]."),
      ("{FRIEND}", "Lumiose and Goldenrod just became sister cities. Big cities, big towers, lots of people who "
                   "love Pokémon battles. So Quasartico is bringing our battle league here. The Z-A Royale!")),
    T("KalosMeet_Royale",
      ("{FRIEND}", "In Lumiose, the Royale is how Trainers prove themselves. Everybody starts at Rank Z."),
      N("{FRIEND} paces two steps east and back, counting ranks on their fingers [walk right 2, walk "
        "left 2]."),
      ("{FRIEND}", "You beat other Royale Trainers, you climb. Z, Y, X... all the way up to Rank A."),
      ("{FRIEND}", "It's not about one big title. It's about showing up, again and again, and getting a little "
                   "better every time. That's the part I love."),
      N("{FRIEND} stops pacing and points west [face left] [emote !], then back at the player [face "
        "player]."),
      ("{FRIEND}", "Hey, Team MZ rented a room above a house on the west side. Come meet everyone! "
                   "They'll lose their minds when I tell them who I crashed into.")),
    N("{FRIEND} turns, takes two steps, stops, and comes back [emote ...]."),
    T("KalosMeet_Directions",
      ("{FRIEND}", "...It's the house by the Bike Shop. Upstairs. There are stairs now. There weren't before. "
                   "We asked first, I promise."),
      ("{FRIEND}", "See you there!")),
    N("{FRIEND} runs off west and leaves the screen. The music settles back to Goldenrod's. The House2 stairs "
      "(10,2) now lead up to Team MZ's room."),
]),

Scene("Team MZ's room", "the new room above GoldenrodCity_House2_Hns", [
    N("The room is small and full: a long table covered in fabric swatches and flyer drafts, a rail of jackets, "
      "a mirror Lida has claimed for practice, and a window at (9,2) with a single white flower in a glass on "
      "the sill. Floette hovers by it. On entering, {FRIEND} at (3,3) waves; the camera pans across the room "
      "to each member as {FRIEND} introduces them [camera pan]."),
    N("{FRIEND} hurries from (3,3) to meet the player at the top of the stairs [walk], then spins round"
      " to face the room, arms wide [face up] [jump in place]."),
    T("KalosRoom_Welcome",
      ("{FRIEND}", "Everybody! Guess who I found! Actually don't guess, you'll take forever. This is {PLAYER}, "
                   "Johto's Champion!")),
    N("[camera pan to Lida at (7,3)] Lida is mid-spin in front of the mirror. She finishes it, bows to nobody, "
      "then notices the player [emote !]."),
    T("KalosRoom_Lida",
      ("LIDA", "The Champion! In our room! And I'm in my practice clothes. Perfect. Love that for me."),
      N("Lida skips over [walk, fast] and stops a tile from the player with a little curtsey [walk in "
        "place]."),
      ("LIDA", "I'm Lida! I dance, and I battle, and honestly those are the same thing if you squint."),
      ("LIDA", "Footwork, timing, knowing when your partner's about to move... My Staryu taught me more about "
               "rhythm than any teacher."),
      N("Lida leans in close [walk 1 towards the player] [emote ?]."),
      ("LIDA", "Also, do you know where to get a good croissant in Goldenrod? It's been four days. I'm starting "
               "to get worried.")),
    N("[camera pan to Naveen at (5,3)] Naveen sits at the table with a sketchbook and doesn't look up at first. "
      "When he does, it's to look the player up and down, slowly, like a tailor."),
    T("KalosRoom_Naveen",
      ("NAVEEN", "...Hm. Naveen. I make clothes."),
      N("Naveen gets up and walks a slow half-circle round the player [walk, slow], studying them, then"
        " stops in front of them."),
      ("NAVEEN", "You've walked a long way in those shoes. The heels are worn on the outside edge. You lean into "
                 "turns."),
      ("NAVEEN", "I don't battle much. I'm not fond of it. But I like watching people who do. You learn how "
                 "someone moves when they stop thinking about it."),
      N("Naveen holds a pencil out at arm's length, measuring [walk in place, slow], sketches a few "
        "strokes, and goes back to his seat [walk]."),
      ("NAVEEN", "Hold still a moment. ...There. I'll remember that.")),
    N("[camera pan to Korrina at (9,4)] The door slams open behind the player [ShakeCamera, small]; Korrina "
      "skates in, spins to a stop next to the window, and Lucario follows at a calm walk [emote !!]."),
    T("KalosRoom_Korrina",
      ("KORRINA", "Did I hear CHAMPION? Where? Oh! Right there! Hi!"),
      N("Korrina skates a quick lap of the table [walk, fast, round the table] and stops in front of "
        "the player."),
      ("KORRINA", "Korrina! Shalour City's Gym Leader! I'm here for the Royale. When Trainers in Goldenrod "
                  "start Mega Evolving, someone who knows what she's doing should be close by."),
      ("KORRINA", "Mega Evolution is a bond. A real one. When it goes wrong, it goes really wrong. Lumiose learned "
                  "that the hard way."),
      N("Lucario walks up beside her [walk]; Korrina and Lucario bump fists [jump in place, both]."),
      ("KORRINA", "But when it goes right... Ha! You'll see. I can tell already. You've got that look Lucario "
                  "gets right before a big fight.")),
    N("[camera pan to {HERO} at (4,5)] {HERO} has been by the wall the whole time, arms folded, quiet. Floette "
      "leaves the window and floats over to the player, circles once, and returns to {HERO}'s shoulder "
      "[FLDEFF_SPARKLE] [cry: Floette]."),
    T("KalosRoom_Hero",
      ("{FRIEND}", "And that's {HERO}. {HERO} doesn't talk much. Don't take it personally."),
      N("{HERO} lifts one hand, not very far [walk in place, slow]."),
      ("{HERO}", "...Hi."),
      ("{FRIEND}", "{HERO} is the reason there's still a Lumiose to have a Royale in. Long story. It involves a "
                   "tower, a lot of Rogue Megas, and the scariest night of my life."),
      N("{HERO} looks away, towards the window [face the window]."),
      ("{HERO}", "It wasn't just me."),
      ("{FRIEND}", "See? That's all you'll get. That's {HERO} being chatty.")),
    N("{FRIEND} claps [jump in place]; everyone turns to face {FRIEND} [face, all]."),
    T("KalosRoom_Membership",
      ("{FRIEND}", "Okay! Official business!"),
      ("{FRIEND}", "Team MZ helps people and Pokémon in our city. We battle Rogue Megas, we find lost Pokémon, "
                   "we fix things nobody else wants to fix."),
      ("{FRIEND}", "We're a long way from Lumiose. But we figured, if we're here, we should be useful here too."),
      N("{FRIEND} walks up to stand right in front of the player [walk], suddenly nervous [emote ...]."),
      ("{FRIEND}", "So... {PLAYER}, would you be an honorary member of Team MZ? It's not a big deal! "
                   "It's a huge deal. Please say yes.")),
    N("YES/NO. NO: {FRIEND} deflates [emote ...], then rallies: the offer stands, ask again any time (talking "
      "to {FRIEND} repeats the question)."),
    N("After Naveen's badge line: the badge goes in the Badge Case (its own slot, after Galar), not the Bag."),
    T("KalosRoom_GotMZBadge",
      (None, "{PLAYER} received the TEAM MZ BADGE!\n{PLAYER} put it in the BADGE CASE.")),
    T("KalosRoom_MembershipNo",
      ("{FRIEND}", "That's... fine! Totally fine. Think it over. Sleep on it. Sleep on it in Goldenrod, ideally."),
      N("{FRIEND} points at the door [face down]. It creaks on its own [ShakeCamera, tiny]."),
      ("{FRIEND}", "The door's always open. Well, the door sticks a little. But it opens.")),
    T("KalosRoom_MembershipYes",
      N("{FRIEND} jumps twice [jump in place x2] [emote !!]."),
      ("{FRIEND}", "YES! Okay! Naveen, the thing!"),
      N("Naveen walks over from the table [walk] with something small in his hand and stops in front of"
        " the player."),
      ("NAVEEN", "I made it last night. I didn't know who it was for yet. Now I do."),
      (None, "Naveen pinned a small enamel badge to {PLAYER}'s collar: Team MZ's M and Z, swept together in "
             "bright colors."),
      ("NAVEEN", "Gold thread wouldn't hold up on the road. Enamel will."),
      N("Naveen steps back to look at the badge [step back]. Lida rushes in beside the player [walk, "
        "fast] [emote heart]."),
      ("LIDA", "Welcome to the team! We have snacks. Usually. Today we have half a bag of crackers."),
      N("Korrina skates up on the player's other side [walk, fast]; Lucario follows at a walk."),
      ("KORRINA", "Welcome aboard! First training session's tomorrow at dawn! Kidding! ...Mostly!"),
      N("Lida and Korrina make room; {FRIEND} comes forward holding a card in both hands [walk]."),
      ("{FRIEND}", "And this is your Royale Card. You're Rank Z, same as everyone on day one."),
      (None, "{PLAYER} received the ROYALE CARD!"),
      N("{FRIEND} goes to the window and points out over the city [walk, face the window]; the others "
        "drift back to their places [walk]."),
      ("{FRIEND}", "Royale Trainers are all over Goldenrod: the streets, the Underground, the Department Store, "
                   "the Game Corner, the Radio Tower. Two at every rank."),
      ("{FRIEND}", "Beat both, and the Card ranks you up. Each win pays Battle Points, too. You'll know a Royale "
                   "Trainer when you see one. They're the ones who look like they've been waiting for you.")),
]),

Scene("A moment for AZ", "Team MZ's room, the window (9,2)", [
    N("Trigger: the first time the player examines the window after joining. The room's music fades out "
      "[music: fade]. Floette leaves {HERO} and settles beside the white flower on the sill. Light through the "
      "window: [FLDEFF_RAYQUAZA_SPOTLIGHT] recoloured warm white, centred on the sill, while the rest of the "
      "room dims slightly [palette tint, 25% towards dusk blue]."),
    T("KalosAZ_Flower",
      (None, "A single white flower in a glass of water. It's perfectly fresh, though nothing about the room "
             "suggests anyone bought it today."),
      N("Lida comes over and stands beside the player at the sill [walk]."),
      ("LIDA", "Floette does that. Every morning, wherever we are, there's a new one. We've never seen where it "
               "gets them."),
      N("{FRIEND} looks up from the table [face the window] and comes over, slowly [walk, slow]."),
      ("{FRIEND}", "It's for AZ.")),
    T("KalosAZ_AskHear",
      ("{FRIEND}", "...Sorry. You don't know who that is. Do you want to? It's okay if you don't.")),
    N("YES/NO. NO: {FRIEND} smiles, says 'another time', and the scene ends gently (the light fades back). "
      "The window can be examined again later to hear it."),
    T("KalosAZ_Later",
      ("{FRIEND}", "Another time, then. He'd have liked you. He liked people who didn't pry.")),
    N("YES: Everyone gathers. {FRIEND} walks to the window; the others turn to face it. [music: X/Y's AZ theme, "
      "quietly (MUS_STREAM_KALOS_AZ).]"),
    T("KalosAZ_Story",
      ("{FRIEND}", "AZ owned Hotel Z, in Lumiose. He gave me my first job there. Carrying bags, mostly. "
                   "Badly."),
      ("{FRIEND}", "He was very tall and very old. Older than you're thinking. Older than the city."),
      N("Naveen puts his pencil down and turns his chair to the window [face the window]."),
      ("NAVEEN", "Three thousand years, give or take. He said it the way other people say they're from out of "
                 "town."),
      ("{FRIEND}", "A long, long time ago he was a king. There was a war, and his Floette was lost in it."),
      N("{FRIEND} looks down at the glass [walk in place, slow]."),
      ("{FRIEND}", "He did something terrible to bring Floette back, and then something worse with the same "
                   "power to end the war. And then he spent three thousand years wishing he hadn't."),
      N("Lida turns away from the window for a moment [face away], then back [face the window]."),
      ("LIDA", "He used to say he was just waiting. We never knew for what. I think... for permission to stop "
               "waiting."),
      N("Korrina steps in closer [walk 1]; Lucario follows and stays at her side."),
      ("KORRINA", "Floette came back to him a few years before Lumiose's troubles. A young Trainer battled him, "
                  "the day Kalos celebrated its new Champion. Afterwards Floette was just... there. Home."),
      ("{FRIEND}", "And when Lumiose nearly fell, he put everything he had left into stopping it. "
                   "Him, {HERO}, Zygarde, all of us."),
      N("{FRIEND} turns from the window to face everyone [face down]."),
      ("{FRIEND}", "After, he was so tired. He sat in the lobby in his big chair, with Floette, and he said "
                   "thank you to every single one of us. By name."),
      N("Nobody moves [pause, about a second]."),
      ("{FRIEND}", "And then he was gone.")),
    N("A long pause. Floette's light pulses once [FLDEFF_SPARKLE] [cry: Floette, soft]. {HERO} steps up to the "
      "sill for the first time."),
    T("KalosAZ_Hero",
      ("{HERO}", "He left Floette to all of us. Not to me."),
      ("{HERO}", "{FRIEND} gave Floette to me anyway. Said Floette kept following me around the lobby, so it was "
                 "already decided."),
      ("{HERO}", "...I don't know if I'm the right person. He waited three thousand years for Floette. "
                 "I've had Floette for a season."),
      N("Lida crosses to {HERO} [walk] and bumps {HERO}'s shoulder with her own [walk in place, fast]."),
      ("LIDA", "{HERO}. You're doing fine."),
      N("{HERO} turns the glass so the flower faces the room [walk in place, slow] and sets it back."),
      ("{HERO}", "Floette brings the flower. I just change the water.")),
    T("KalosAZ_Close",
      N("{FRIEND} turns back to the room and claps, a little too brightly [face down] [jump in place]."),
      ("{FRIEND}", "Anyway! That's AZ. That's why there's a flower on our windowsill, in every city we go to."),
      ("{FRIEND}", "He spent so long being sorry. I like to think the flowers are Floette saying he can stop "
                   "now."),
      N("Everyone drifts back to their places [walk]; the player is left at the sill with Floette."),
      (None, "The flower trembles slightly, though the window is closed.")),
    N("The tint lifts, the light fades [fade back], and the room's music returns. From now on, examining the "
      "window shows only the flower line below."),
    T("KalosAZ_Window",
      (None, "A single white flower in a glass of water. Floette must have brought a new one this morning.")),
]),

Scene("The room while the Royale goes on", "Team MZ's room, talking to each member", [
    N("Idle lines before Rank P. Later lines replace these as the Royale goes on (Part 2)."),
    N("Idle staging (the room is never still): Lida practises at the mirror (a spin [face left, up, "
      "right, down] every few seconds); Naveen sketches at the table [walk in place, slow, now and "
      "then]; Korrina paces the room with Lucario at her heels [wander, 2 tiles]; {FRIEND} carries the "
      "report between the table and the window; {HERO} stays by the wall but turns to watch whoever is "
      "moving. Each turns to face the player when spoken to and goes back to what they were doing "
      "afterwards."),
    T("KalosRoom_FriendIdle",
      ("{FRIEND}", "Quasartico's board wants a report on the Goldenrod Royale every week. A REPORT. With graphs."),
      ("{FRIEND}", "I used to battle Rogue Megas on rooftops. Now I have to make graphs. If you see me fall "
                   "asleep at the table, poke me.")),
    T("KalosRoom_LidaIdle",
      ("LIDA", "I found a bakery behind the Department Store! The croissants are... fine. They're fine. "
               "They're not Lumiose fine. But they're fine."),
      ("LIDA", "I'm going back tomorrow anyway. To be sure.")),
    T("KalosRoom_NaveenIdle",
      ("NAVEEN", "Goldenrod dresses in a hurry. Everyone's on the way somewhere."),
      ("NAVEEN", "Lumiose dresses to be seen. I can't decide which I like better. I'm drawing both.")),
    T("KalosRoom_KorrinaIdle",
      ("KORRINA", "I skated the whole Magnet Train platform this morning! Got told off! Worth it!"),
      ("KORRINA", "Seriously though, when you meet Royale Trainers with Mega Stones, watch their Pokémon, not "
                  "their stone. You can always tell who's partners and who's just wearing jewellery.")),
    T("KalosRoom_HeroIdle",
      ("{HERO}", "..."),
      ("{HERO}", "Goldenrod's loud. In a good way."),
      (None, "Floette spins once around {PLAYER} and goes back to the window.")),
]),
]
