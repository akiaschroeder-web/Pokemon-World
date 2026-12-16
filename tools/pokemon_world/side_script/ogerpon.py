# Pokémon World: the side stories - 5, Ogerpon (see paldea_ending.py for the beat types).

from .beats import N, T, B, Scene

PART = "5. Ogerpon"
INTRO = ("Johto, after the player beats the Johto League (FLAG_HNS_IS_CHAMPION). Carmine and her younger "
         "brother Kieran have come from Kitakami, which neighbours Johto, chasing a Pokémon their village calls "
         "the Ogre. It has run into Ecruteak City's Burned Tower. Carmine is loud and protective; Kieran is quiet, "
         "and wants the Ogre badly. Overworlds: Carmine OBJ_EVENT_GFX_PW_SIDE_CARMINE; Kieran's still to make.")

SCENES = [
Scene("Ecruteak City — the Ogre", "Ecruteak City, outside the Burned Tower", [
    N("Levels (proposed): Carmine Lv 55-58; the Rocket Grunt Lv 52-54; Kieran Lv 56-59; Ogerpon Lv 55. "
      "Trigger: walk up to the Burned Tower with FLAG_HNS_IS_CHAMPION set. Carmine and Kieran stand at the "
      "door. Kieran [face up] at the tower; Carmine sees the player [emote !] and walks over [walk]."),
    T("Ogerpon_Carmine",
      ("CARMINE", "Hey! You! Did you see something green run by here? About this tall, wearing a mask?"),
      ("KIERAN", "It went inside. The Ogre went inside, Carmine. I saw it."),
      ("CARMINE", "Yeah, yeah, I heard you. Sorry, this is my little brother, Kieran. I'm Carmine. We're from "
                  "Kitakami, just over the sea."),
      N("Carmine [face Kieran], then [face player]."),
      ("CARMINE", "Wait. You're the new Johto Champion, aren't you? No way am I letting some Champion swoop in "
                  "and grab our Ogre. Let's see how tough you really are!")),
    B("Ogerpon_Carmine", "TRAINER_PW_CARMINE_1", "Carmine",
      "CARMINE: Kitakami-style, no holding back!",
      "CARMINE: Ugh! Seriously?! Fine, fine, you're the real deal.",
      "CARMINE: Come on, then. If you're coming, keep up."),
    N("Carmine and Kieran walk into the Burned Tower [walk] and disappear. VAR_PW_OGERPON becomes 1."),
]),

Scene("Burned Tower — cornered", "Burned Tower, the bottom floor (B1F)", [
    N("Trigger: reach B1F with VAR_PW_OGERPON 1. Ogerpon (its overworld, Teal Mask) is backed into a corner; "
      "a Team Rocket Grunt stands in front of it. Carmine and Kieran are near the ladder. Ogerpon [jump in "
      "place] [cry: Ogerpon]."),
    T("Ogerpon_Grunt",
      ("GRUNT", "Hold still, you little green thing! Do you know what a Pokémon with four masks is worth?"),
      N("The Grunt [face player] [emote !]."),
      ("GRUNT", "Who invited you? Team Rocket's not finished in Johto, kid. This one's ours!"),
      ("KIERAN", "It's not yours. Get away from it!")),
    B("Ogerpon_Grunt", "TRAINER_PW_OGERPON_GRUNT", "Team Rocket Grunt",
      "GRUNT: You're getting in the way of a big payday!",
      "GRUNT: Aw, man! The boss is gonna hear about this...",
      "GRUNT: Keep the stupid Ogre, then!"),
    N("The Grunt runs off up the ladder [walk, fast] and disappears. Ogerpon walks out of its corner [walk] and "
      "stops in front of the player [face player] [emote heart]. Kieran [emote !]."),
    T("Ogerpon_Kieran",
      ("KIERAN", "No. No, no, no. It's going to you? I've been looking for the Ogre since I was little!"),
      ("CARMINE", "Kieran, chill. It just got saved, it's grateful, that's all."),
      ("KIERAN", "It's MINE. I found it first. I'm the one who knows the stories! Battle me. Whoever wins gets "
                 "the Ogre."),
      N("Kieran walks up to the player [walk].")),
    B("Ogerpon_Kieran", "TRAINER_PW_KIERAN_1", "Kieran",
      "KIERAN: This time I'm not losing. Not this time!",
      "KIERAN: ...Why. Why is it always like this?",
      "KIERAN: Take it. It picked you anyway."),
    N("Ogerpon hops [jump in place] [cry: Ogerpon] and walks over to the player [walk]."),
    T("Ogerpon_Joins",
      (None, "Ogerpon wants to come with you!"),
      (None, "{PLAYER} received Ogerpon! Ogerpon is wearing its Teal Mask, but its other masks are nowhere "
             "to be seen..."),
      N("Kieran [face away] and walks out [walk, fast]; he disappears up the ladder. Carmine watches him go, "
        "then [face player]."),
      ("CARMINE", "Sorry about him. He's not a bad kid. He just really, really wanted this."),
      ("CARMINE", "He'll come around. Probably. And hey, Ogerpon looks happy with you. That's what matters."),
      ("CARMINE", "Oh, and its other masks? The old stories back home say three Pokémon stole them. If they "
                  "followed Ogerpon here, they're somewhere out in Johto."),
      ("CARMINE", "We'll be hanging around Ecruteak for a while. If you want a rematch, I'll be at the "
                  "theater. Every day!")),
    N("FLAG_PW_OGERPON_DONE is set. Ogerpon (Lv 55) goes to the player; its Wellspring, Hearthflame and "
      "Cornerstone Masks are held by the Loyal Three, out in Johto from now on. Carmine gives a daily rematch in "
      "Ecruteak's theater until the Terapagos story begins."),
]),

Scene("Ecruteak City — the theater", "Ecruteak City, the theater", [
    T("Ogerpon_Theater",
      ("CARMINE", "There you are! Kieran's still sulking, so it's just me today. Ready?")),
    B("Ogerpon_CarmineDaily", "TRAINER_PW_CARMINE_2", "Carmine (daily rematch)",
      "CARMINE: No holding back this time either!",
      "CARMINE: Argh! One of these days!",
      "CARMINE: Same time tomorrow. Don't you dare skip!"),
]),

Scene("The Loyal Three", "Mt. Mortar, the Lake of Rage, Route 38", [
    N("Once Ogerpon's joined, each of the Loyal Three stands in a dead end, holding one of Ogerpon's masks: "
      "Okidogi (Cornerstone Mask) deep in Mt. Mortar, Munkidori (Hearthflame Mask) on the Lake of Rage's shore, "
      "Fezandipiti (Wellspring Mask) at the end of Route 38. Lv 60. Talking to one: [cry] [emote !] on the "
      "player, then a static battle. Caught or knocked out, it's gone for good; if the player gets away, it's "
      "back on re-entry."),
    T("Loyal_Static",
      (None, "{STR_VAR_1} is clutching one of Ogerpon's masks! It won't let go without a fight!")),
    N("After the third is dealt with:"),
    T("Loyal_AllDone",
      (None, "A sickly sweet smell drifts by on the wind... It seems to come from the direction of Violet City.")),
]),

Scene("Violet City under Pecharunt", "Violet City, Sprout Tower", [
    N("From the Loyal Three's end until Pecharunt's dealt with, Violet City and everything in it (its houses, "
      "Pokémon Center, Poké Mart, Gym and Sprout Tower) plays Mochi Mayhem (Pecharunt's own theme is its battle). Everyone but the player has a "
      "slight purple tint and spins back and forth in place; talking to anyone (the nurse and the clerk too: "
      "no healing, no shopping) gives one of the lines below. The tower's trainers don't see the player."),
    T("Possessed_1", (None, "Mochi... mochi... Mmm... I need more mochi...")),
    T("Possessed_2", (None, "Hehehe... Spin, spin, spin... It feels sooo good... Mochi!")),
    T("Possessed_3", (None, "Everyone's going up the tower... to see our master... Mochi mochi!")),
    T("Possessed_4", (None, "Peach... peach... Everything smells like peaches... Hehe...")),
    N("Four of the possessed block the way up Sprout Tower: a Lass in 1F's top corridor, a Sage at 2F's "
      "narrow spot, a Gentleman and a Beauty side by side in the gap on 3F. Talking to one starts a battle; "
      "beaten, they come to and leave."),
    B("Possessed_Lass", "TRAINER_PW_POSSESSED_LASS", "Lass Mimi",
      "LASS: Mochi... mochi... You can't go up... Master is busy... Mochi!",
      "LASS: Mochi...?",
      "LASS: ...Huh? What am I doing in Sprout Tower? Ugh, my head..."),
    B("Possessed_Sage", "TRAINER_PW_POSSESSED_SAGE", "Sage Ezra",
      "SAGE: The pillar sways... for Master now... Mochi...",
      "SAGE: Mo... chi...",
      "SAGE: What came over me? A Sage of this tower, possessed... I must go and meditate."),
    B("Possessed_Gentleman", "TRAINER_PW_POSSESSED_GENTLEMAN", "Gentleman Alfred",
      "GENTLEMAN: Such exquisite mochi... None shall pass!",
      "GENTLEMAN: ...Mochi?",
      "GENTLEMAN: Good heavens, why was I spinning? I'm far too old for this..."),
    B("Possessed_Beauty", "TRAINER_PW_POSSESSED_BEAUTY", "Beauty Odette",
      "BEAUTY: Hehe... Master's mochi made me sooo happy... Stay away from Master!",
      "BEAUTY: Mochiii...",
      "BEAUTY: Wh-where am I? Did I just battle you? I'm so sorry!"),
    N("At the top of the tower, Pecharunt (Lv 63) sits in front of the Elder. Talking to it:"),
    T("Pecharunt_Top",
      (None, "A small Pokémon is sitting in a glowing, peach-shaped shell... It's Pecharunt!"),
      ("PECHARUNT", "Mochi... mochi... Mo-chi!"),
      (None, "Pecharunt is the one controlling everyone in Violet City! It's attacking!")),
    N("Caught or knocked out, it's gone, and the town's itself again: the colours, the music, the people. If "
      "the player gets away, it's back on re-entry."),
    T("Pecharunt_Cleared",
      (None, "The sickly sweet smell faded away..."),
      (None, "Everyone in Violet City has come back to their senses!")),
]),
]
