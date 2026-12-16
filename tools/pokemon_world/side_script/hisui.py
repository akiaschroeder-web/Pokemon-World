# Pokémon World: the side stories - 3, the Hisui story (see paldea_ending.py for the beat types).

from .beats import N, T, B, Scene

PART = "3. The Hisui story"
INTRO = ("Unlocks once Celebi is caught (FLAG_CAUGHT_CELEBI) and the Sinnoh and Unova Leagues are both beaten. "
         "Ingo, one of Nimbasa City's Battle Subway Bosses, has gone missing, and the Subway is out of service. "
         "At the Ruins of Alph, Celebi opens a portal to the distant past: Hisuian Pokémon pour out, followed by "
         "Volo, Adaman and Irida, and finally Ingo himself, dressed as a Hisuian Warden and with no memory of who "
         "he is. Volo heads for Celestic Town to steal the Azure Flute and reach Arceus. The cast: Volo, a "
         "friendly travelling merchant who wants Arceus's power for himself; Adaman, leader of the Diamond Clan, "
         "loud and proud; Irida, leader of the Pearl Clan, calm and quick; Ingo, a Subway Boss who has spent "
         "years in Hisui as a Warden; Emmet, his brother. Sprites: Gen 3 style outside Unova (Volo, Warden Ingo; "
         "Adaman's and Irida's still to make), Ingo's Gen V warden overworld and trainer picture in Unova "
         "(OBJ_EVENT_GFX_PW_SIDE_WARDEN_INGO_UNOVA, graphics/trainers/front_pics/pw_side/warden_ingo.png).")

LEVELS = ("Levels (proposed): Volo at Celestic Lv 72-75; Volo at Spear Pillar Lv 76-80 with Giratina Lv 80; "
          "Arceus Lv 80; Irida and Adaman's daily battle Lv 74-78; Ingo and Emmet Lv 78-82. Teams: Volo, "
          "Adaman, Irida and Ingo from Legends: Arceus, Emmet from his Battle Subway teams, all at these levels.")

SCENES = [
Scene("Anywhere — the news", "Any TV", [
    N(LEVELS),
    N("Trigger: the first TV the player checks with all three unlocks set. [music: the TV's news jingle]."),
    T("Hisui_News",
      (None, "...And now, news from Unova. Ingo, one of the Subway Bosses of Nimbasa City's Battle Subway, has "
             "gone missing."),
      (None, "He was last seen boarding a train late at night. The Battle Subway is out of service until "
             "further notice."),
      (None, "His brother, Subway Boss Emmet, asks anyone with information to come to Nimbasa City.")),
    N("VAR_PW_HISUI becomes 1. In Nimbasa City, the Battle Subway's challenge attendants turn players away; the "
      "Anville Town train still runs."),
    T("Hisui_SubwayClosed",
      ("ATTENDANT", "I'm sorry. The Battle Subway is out of service while Subway Boss Ingo is missing. The train "
                    "to Anville Town is still running, though.")),
]),

Scene("Nimbasa City — Emmet waits", "Nimbasa City, outside the Battle Subway", [
    N("Emmet (OBJ_EVENT_GFX_UNOVA2_OBJ107, his Gen V overworld) stands outside the Subway entrance while "
      "VAR_PW_HISUI is 1 to 3. He paces two steps left and right [walk] and turns to face the player when "
      "spoken to [face player]. His lines change as the story moves on."),
    T("Hisui_Emmet1",
      ("EMMET", "I am Emmet. Subway Boss. Usually, I smile. Today, smiling is hard."),
      ("EMMET", "Ingo got on the last train and never got off. No train. No Ingo. Nothing on any line."),
      N("Emmet [face away] toward the Subway entrance, then [face player]."),
      ("EMMET", "If you see a man in a black coat who talks very loudly, please tell him his brother is "
                "waiting. Right here.")),
    T("Hisui_Emmet2",
      ("EMMET", "You saw someone in a black coat? From a hole in time? ...Who talks like Ingo, but doesn't "
                "know he is Ingo?"),
      N("Emmet [emote ...]."),
      ("EMMET", "That is very strange. That is also very Ingo. I will keep waiting.")),
    T("Hisui_Emmet3",
      ("EMMET", "Still no Ingo. But I have a feeling. A good one. Like a train coming into the station.")),
    N("Hisui_Emmet1 before the portal opens; Hisui_Emmet2 after it (VAR_PW_HISUI 2-3); Hisui_Emmet3 once Arceus "
      "is dealt with, until Ingo's ending."),
]),

Scene("Ruins of Alph — the portal", "Ruins of Alph, the Ho-Oh chamber (room proposed)", [
    N("Trigger: enter the Ho-Oh chamber with VAR_PW_HISUI 1 and Celebi in the party. Celebi comes out of its Poké "
      "Ball by itself [FLDEFF_SPARKLE] (Celebi's overworld appears next to the player) [cry: Celebi]. It "
      "flies to the middle of the room [walk] and spins in place [face down, left, up, right]."),
    T("Hisui_CelebiOut",
      (None, "Celebi came out of its Poké Ball by itself!")),
    N("The room tints green [palette tint, green] and starts to shake [ShakeScreen]. A swirling hole opens in "
      "the air in front of Celebi [NEW: the time portal, a swirling green-and-gold vortex sprite, animated]. "
      "Player: [emote !!] [step back]."),
    N("Hisuian Pokémon burst out one after another, each running or flying out of the room past the player "
      "[walk, fast] and disappearing at the exit: Hisuian Growlithe, Hisuian Voltorb, Wyrdeer, Kleavor, "
      "Hisuian Qwilfish, Basculegion [cry: each]. FLAG_PW_HISUI_WILD is set: from now on Hisuian Pokémon live "
      "in fitting spots in Sinnoh (Wyrdeer in the Route 211 and 217 snowfields, Kleavor in Eterna Forest, "
      "Hisuian Growlithe on Route 207, and so on; spots to set when building). Blood Moon Ursaluna is not "
      "one of them (see part 4)."),
    N("Last, Enamorus flies out of the portal [cry: Enamorus], circles the room once and is registered in the "
      "Pokédex as seen [setseenmon], then flies off. From now on she roams Sinnoh's routes (Lv 70) until caught; "
      "knocked out, she's back on the next map change."),
    T("Hisui_Enamorus",
      (None, "A Pokémon flew out of the portal! Enamorus's data was added to the Pokédex."),
      N("Enamorus flies off the screen [walk, faster]."),
      (None, "Enamorus flew off far to the north...")),
    N("A man in a long cloak runs out of the portal [walk, fast]: Volo. He runs straight into the player; the "
      "player is pushed one step aside [player: walk left, fast, facing locked] [emote !]."),
    T("Hisui_VoloPast",
      ("VOLO", "Oh! Pardon me! So sorry, I'm in a bit of a hurry!"),
      N("Volo stops at the room's exit and turns back for a moment [face player]."),
      ("VOLO", "So this is the future. And Sinnoh is still right where I left it. Wonderful! Now, where would "
               "that flute have ended up...?"),
      N("Volo leaves the room [walk, fast] and disappears.")),
    N("Two more people step out of the portal [walk]: Adaman and Irida. They look around the chamber [face "
      "left, right], then at the player [face player]."),
    T("Hisui_Clans",
      ("ADAMAN", "That flash of gold... Was that Volo? He shoved right past you!"),
      ("IRIDA", "Adaman, look around. Stone walls, strange letters... and this light. We're not in Hisui "
                "anymore."),
      ("ADAMAN", "Then where... no. WHEN are we?"),
      N("Irida walks up to the player [walk]."),
      ("IRIDA", "You. You were here when it opened. I'm Irida, leader of the Pearl Clan. This loudmouth is "
                "Adaman, leader of the Diamond Clan."),
      ("ADAMAN", "Hey! ...Fine. We chased Volo into that rift. He's after something that should never be "
                 "his. We have to stop him.")),
    N("One last figure steps out of the portal [walk, slow]: Warden Ingo (Gen 3 warden overworld). The portal "
      "closes behind him [NEW: the time portal shrinking away] and the room's tint fades [palette tint, "
      "back to normal]. Celebi flies back to the player [walk] and returns to its Poké Ball."),
    T("Hisui_IngoArrives",
      ("INGO", "...Where... is this? Not the Hisui I know. Not anywhere I know."),
      N("Ingo [face player]."),
      ("INGO", "You. Have we met? No... I don't think so. But something about this place, about this time, "
               "feels very familiar."),
      ("ADAMAN", "Ingo! You came through too?"),
      ("INGO", "I followed you. I am a Warden. I follow where I'm needed. Beyond that... I'm afraid I don't "
               "remember anything at all."),
      N("Ingo [face away], then walks out of the room [walk, slow] and disappears."),
      ("IRIDA", "He's been like that since the day he arrived in Hisui. He'll be all right. Volo won't wait "
                "for us, though.")),
    T("Hisui_Follow",
      ("IRIDA", "Volo said 'flute.' There's only one flute he'd want. The Azure Flute."),
      ("ADAMAN", "In our time, it was kept safe by the people of a village near Mount Coronet. Is that village "
                 "still around?"),
      (None, "Adaman and Irida will travel with you!")),
    N("VAR_PW_HISUI becomes 2. Adaman and Irida join as followers (both follow the player, one behind the other) "
      "until Celestic Town. Talking to them on the way: Hisui_OnTheWay."),
    T("Hisui_OnTheWay",
      ("ADAMAN", "Everything's so different. So many people, and none of them are afraid of Pokémon!"),
      ("IRIDA", "Focus, Adaman. Celestic Town, {PLAYER} said. Volo will already be there.")),
]),

Scene("Celestic Town — the Azure Flute", "Celestic Town, the elder's house", [
    T("Hisui_Shout",
      (None, "Someone is shouting in the house up the hill!")),
    N("The elder's existing Azure Flute function is removed: she no longer hands the flute out. Trigger: enter "
      "Celestic Town with VAR_PW_HISUI 2. A shout from the elder's house [emote !] over the player and both "
      "followers. Inside, the elder stands by her table; Volo stands by the back shelf "
      "[face down]; the Azure Flute's item icon shows above him for a moment."),
    T("Hisui_Elder",
      ("ELDER", "Young man, put that back! That flute has been in this town for longer than anyone can "
                "remember!"),
      ("VOLO", "And that's exactly why I need it, madam. Something that old remembers things. Things like the "
               "way to the god of Sinnoh."),
      N("Volo [face player]. The followers step out beside the player [walk]."),
      ("VOLO", "Oh dear. You again. And you brought the clan leaders. How tiresome."),
      ("ADAMAN", "Give it back, Volo!"),
      ("VOLO", "Since you're all so determined... let's settle this properly. I've always loved a good battle!")),
    B("Hisui_VoloCelestic", "TRAINER_PW_VOLO_1", "Volo (Pokémon Wielder), his Legends: Arceus team without Giratina",
      "VOLO: Let's see what a Trainer from the future can do!",
      "VOLO: Oh, splendid! What a battle! You're every bit as interesting as I hoped.",
      "VOLO: But I'm afraid I have somewhere to be."),
    N("A bright flash fills the room [FLDEFF_PHOTO_FLASH] [fade to white]; when the screen comes back, Volo is "
      "gone. Player and followers: [emote !!]."),
    T("Hisui_VoloGone",
      ("ELDER", "He went for Spear Pillar. If he plays that flute at the top of Mount Coronet... "
                "the stairs to the god of Sinnoh will appear."),
      ("IRIDA", "Then that's where we're going. {PLAYER}, show us the way.")),
    N("VAR_PW_HISUI becomes 3. The followers stay with the player to Spear Pillar."),
]),

Scene("Spear Pillar — the stairs", "Spear Pillar", [
    N("Trigger: reach the top of Spear Pillar with VAR_PW_HISUI 3. Volo stands in the middle of the ruins, "
      "facing north. [music: an old flute melody, NEW] Rings of light pulse out from him [FLDEFF_SPARKLE] "
      "[ShakeScreen]. A staircase of light appears to the north, leading up out of view (the port's existing "
      "Azure Flute staircase effect) [camera pan up, then back]."),
    T("Hisui_Stairs",
      ("VOLO", "There it is. The way to the Hall of Origin. To the one who made everything."),
      N("Volo [face player]."),
      ("VOLO", "I've spent my whole life chasing this. In Hisui, I nearly had it. I won't be stopped twice."),
      ("ADAMAN", "You were stopped once already, Volo. Give it up!"),
      ("VOLO", "Oh, but I'm not alone this time either. I brought an old friend from the other side.")),
    B("Hisui_VoloSpear", "TRAINER_PW_VOLO_2", "Volo (Pokémon Wielder), seven Pokémon: his team plus Giratina "
      "(Altered Forme) last",
      "VOLO: Come! Show me everything you've got!",
      "VOLO: No... No! I was so close!",
      "VOLO: All of that, for nothing..."),
    N("In battle, NEW: when Giratina (Altered) is knocked out, it doesn't faint. The battle screen darkens "
      "[palette tint, dark purple] and shakes [ShakeScreen]; Giratina's HP bar refills to full; it changes to "
      "Origin Forme (the form change animation) [cry: Giratina] and the battle goes on. Volo has 7 Pokémon; "
      "the rule allows it for him only. As built: his six, then Giratina (Altered) in a battle of its own, and when it "
      "falls the screen darkens and shakes and it comes back in its Origin Forme for one more (a party holds six)."),
    T("Hisui_VoloSixDown",
      ("VOLO", "Splendid... But my old friend isn't done with you yet. Come out, Giratina!")),
    T("Hisui_GiratinaDown",
      ("VOLO", "Giratina! ...Ha. Ha ha. Not yet!")),
    T("Hisui_GiratinaRises",
      (None, "Giratina won't stay down! It rose again in its Origin Forme!")),
    N("After the battle: a roar from the top of the stairs [cry: Arceus] [ShakeScreen]. A bright light at the "
      "top of the stairs [FLDEFF_RAYQUAZA_SPOTLIGHT]; Arceus's overworld walks down to the foot of the stairs "
      "[walk, slow]. Everyone [emote !!]."),
    T("Hisui_Judgment",
      ("VOLO", "Arceus... At last. Look at me. I came all this way for you!"),
      N("Arceus [face Volo]. The screen flashes white three times [fade to white, quick] [ShakeScreen] "
        "(NEW: Judgment, columns of light falling around Volo). When it clears, Volo is gone. An item ball "
        "appears where he stood [FLDEFF_SPARKLE]: the Azure Flute."),
      ("IRIDA", "It sent him back. To Hisui. To where he belongs."),
      ("ADAMAN", "...Serves him right.")),
    N("Arceus walks back up the stairs [walk, slow] and waits at the top. The player can climb and battle it: "
      "wild Arceus, Lv 80, a normal static encounter, back on re-entry until caught. The Azure Flute: the "
      "player picks it up and the followers say to return it."),
    T("Hisui_Flute",
      (None, "{PLAYER} picked up the Azure Flute."),
      ("IRIDA", "Take it back to the elder in Celestic Town. It's been safe there for a long time."),
      ("ADAMAN", "And then... I guess we need to go home. Back to the ruins where we came through.")),
    N("Returning the flute to the elder (Hisui_ElderThanks) is optional; it's a story item, not a key to "
      "anything else. VAR_PW_HISUI becomes 4."),
    T("Hisui_ElderThanks",
      ("ELDER", "You brought it back! Thank you, dear. It'll stay on that shelf from now on, I promise.")),
]),

Scene("Ruins of Alph — going home", "Ruins of Alph, the Ho-Oh chamber", [
    N("Trigger: enter the chamber with VAR_PW_HISUI 4. Celebi comes out by itself again [FLDEFF_SPARKLE] "
      "[cry: Celebi], the room tints green [palette tint, green] and the portal opens [NEW: time portal] "
      "[ShakeScreen]."),
    T("Hisui_GoingHome",
      ("IRIDA", "There it is. Our way home."),
      ("ADAMAN", "Thanks, {PLAYER}. We'd never have caught up to Volo without you. Don't let anyone tell you "
                 "the future's soft."),
      N("Adaman [walk in place] (a nod). Irida walks up to the player [walk]."),
      ("IRIDA", "If that Celebi ever opens this door again... come and visit. We'll want a rematch."),
      N("Adaman and Irida walk into the portal [walk] and disappear. The portal closes [NEW: time portal "
        "shrinking away]; the tint fades. Celebi returns to its Poké Ball.")),
    T("Hisui_NeedCelebi",
      ("IRIDA", "The rift won't open by itself. We need that Celebi of yours, {PLAYER}.")),
    N("Hisui_NeedCelebi when Celebi isn't in the party; the scene waits for the next visit."),
    N("FLAG_PW_HISUI_DONE is set (this unlocks Ingo's ending and Blood Moon Ursaluna). From the next day on, "
      "the portal opens in this chamber once a day."),
    T("Hisui_PortalHint",
      (None, "The rift to the past is open. Step through?")),
]),

Scene("Ruins of Alph — the daily portal", "Ruins of Alph, the Ho-Oh chamber; its past version", [
    N("Once a day (a daily flag, cleared at midnight like the other daily rematches): the portal stands open "
      "in the chamber, no Celebi needed [NEW: time portal]. Stepping into it [fade to white] takes the player to "
      "the same chamber in the past: the same map with a sepia tint over everything [palette tint, sepia], "
      "no letters on the walls. Adaman and Irida stand waiting."),
    T("Hisui_PastHello",
      ("ADAMAN", "{PLAYER}! You came back! Irida, I told you they would!"),
      ("IRIDA", "You said they wouldn't. ...Well, you're here. Let's battle.")),
    B("Hisui_PastClans", "TRAINER_PW_IRIDA_ADAMAN", "Irida and Adaman, a double battle (both at once)",
      "ADAMAN: Pearl and Diamond, together for once!",
      "IRIDA: Strong as ever. Hisui could use Trainers like you.",
      "ADAMAN: Same time tomorrow? The portal decides, not us."),
    N("After the battle, stepping back into the portal [fade to white] returns the player to the present "
      "chamber; the tint is gone and the portal closes [NEW: time portal shrinking away] until the next day."),
]),

Scene("Nimbasa City — Ingo's ending", "Nimbasa City, outside the Battle Subway", [
    N("Trigger: enter Nimbasa City with FLAG_PW_HISUI_DONE set and FLAG_PW_INGO_HOME not set. Warden Ingo "
      "(his Gen V warden overworld, OBJ_EVENT_GFX_PW_SIDE_WARDEN_INGO_UNOVA) stands outside the Battle Subway, "
      "facing Emmet. Emmet walks in a small circle around him [walk] and stops in front of him [face Ingo]."),
    T("Hisui_IngoEmmet",
      ("EMMET", "Ingo. It's me. Emmet. Your brother. We have the same face! Look!"),
      ("INGO", "...I don't know you. I'm sorry. I don't know why I came here at all. My feet just... brought "
               "me to this station."),
      ("EMMET", "You came because this is home. The Battle Subway! Double battles! You always shout 'All "
                "aboard!'"),
      N("Ingo [face away], then [face Emmet]. [emote ...]."),
      ("INGO", "All... aboard...? It sounds familiar. But it's just out of reach."),
      N("Emmet sees the player [emote !] and [face player]. He hops [jump in place].")),
    T("Hisui_EmmetIdea",
      ("EMMET", "You! Perfect timing! I have an idea. A very good idea."),
      ("EMMET", "Ingo, we will battle this Trainer together. You and me. Two Subway Bosses, one double "
                "battle. Like always!"),
      ("INGO", "A battle... together? I don't understand how that would help. But..."),
      N("Ingo [face player]."),
      ("INGO", "...if it might help me remember, then I accept. Let's begin.")),
    B("Hisui_SubwayBosses", "TRAINER_PW_INGO_EMMET", "Emmet and Warden Ingo, a double battle against both; "
      "Emmet uses a strong team from his Battle Subway Pokémon, Ingo a strong version of his Hisui team",
      "EMMET: Next stop, victory! Departure!",
      "INGO: ...This feeling... I know this feeling!",
      "EMMET: Ingo? Ingo!"),
    N("After the battle, Ingo stands still [emote !!]. The screen flashes white once [fade to white, quick] "
      "and comes back. Ingo [face Emmet]."),
    T("Hisui_IngoRemembers",
      ("INGO", "...Emmet."),
      ("EMMET", "...!"),
      ("INGO", "Emmet. I'm Ingo. Subway Boss. The Battle Subway... the last train... I remember. I remember "
               "everything."),
      N("Emmet [jump in place] twice and walks up next to Ingo [walk]. They stand side by side [face each "
        "other]. [music: the Battle Subway theme]."),
      ("EMMET", "Welcome home, Ingo. You were gone a very long time. I kept your seat warm."),
      ("INGO", "Thank you, Emmet. I'm sorry I made you wait. I won't miss the last train again."),
      N("Both [face player]."),
      ("INGO", "And thank you, Trainer. You brought me back. Bravo! Most excellent!"),
      ("EMMET", "Thank you! The Battle Subway is open again. Come ride with us anytime!"),
      N("Ingo and Emmet walk into the Battle Subway together [walk] and disappear.")),
    N("FLAG_PW_INGO_HOME is set. The Battle Subway is open again (the attendants' Hisui_SubwayClosed lines "
      "stop). From now on Ingo uses his Gen V warden overworld and the warden trainer picture wherever he "
      "appears in the Subway, and his Subway teams mix his Hisui Pokémon in with his usual ones."),
]),
]
