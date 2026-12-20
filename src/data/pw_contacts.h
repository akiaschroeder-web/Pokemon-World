// Pokémon World: who can be called on each device, and what they say (src/pw_calls.c). The text is wrapped to the
// device's box as it's shown, so it's written here without line breaks. STR_VAR_1-3: on the Holo Caster {FRIEND},
// {HERO} and {CHAMP} (PW_KalosBufferNames); elsewhere STR_VAR_1 is Unova's badges and STR_VAR_2 the species caught.

#define SAY(s)          COMPOUND_STRING(s)
#define CHAT(...)       (const u8 *const[]){__VA_ARGS__, NULL}
#define NOW(...)        (const struct PwCallLine[]){__VA_ARGS__, {{0}, NULL}}

static const struct PwContact sContacts[] =
{
    // ------------------------------------------------ Pokégear: Johto and Kanto
    {
        .device = DEVICE_POKEGEAR, .when = {IF_FROM, REGION_JOHTO}, .name = SAY("MOM"),
        .now = NOW({{IF_CLEAR, REGION_JOHTO}, SAY("MOM: {PLAYER}! The whole town is talking about the new Champion.\pMOM: I just tell them you still forget to pack a coat.")}),
        .chat = CHAT(SAY("MOM: Hello? Oh, {PLAYER}! It's good to hear your voice.\pMOM: Are you eating properly? Are your Pokémon?"),
                     SAY("MOM: Your room is just the way you left it. Come home whenever you need a rest."),
                     SAY("MOM: PROF. ELM asks about you all the time. Give him a call too, won't you?")),
    },
    {
        .device = DEVICE_POKEGEAR, .when = {IF_FROM, REGION_KANTO}, .name = SAY("MOM"),
        .now = NOW({{IF_CLEAR, REGION_KANTO}, SAY("MOM: {PLAYER}! I saw you on TV. A Champion from PALLET TOWN!\pMOM: I'm so proud of you.")}),
        .chat = CHAT(SAY("MOM: Hello? Oh, {PLAYER}! It's good to hear your voice.\pMOM: Are you eating properly? Are your Pokémon?"),
                     SAY("MOM: Your room is just the way you left it. Come home whenever you need a rest.")),
    },
    {
        .device = DEVICE_POKEGEAR, .when = {IF_MET, CHAR_ELM}, .name = SAY("PROF. ELM"),
        .now = NOW({{IF_BADGES, REGION_JOHTO, 1}, SAY("PROF. ELM: {PLAYER}? You've started on the GYMS! How are your Pokémon doing?\pPROF. ELM: They grow so much with a good Trainer. I should be writing this down.")},
                   {{IF_BADGES, REGION_JOHTO, 8}, SAY("PROF. ELM: All eight of JOHTO's BADGES! {PLAYER}, that's amazing!\pPROF. ELM: The POKéMON LEAGUE is next. Everyone at the lab is cheering for you!")},
                   {{IF_CLEAR, REGION_JOHTO}, SAY("PROF. ELM: {PLAYER}, you're the Champion! It feels like yesterday that I gave you that errand.")}),
        .chat = CHAT(SAY("PROF. ELM: Hello? Oh, {PLAYER}! I was just in the middle of my research.\pPROF. ELM: There's still so much about how Pokémon evolve that we don't know."),
                     SAY("PROF. ELM: Did you know some Pokémon only evolve once they trust their Trainer?\pPROF. ELM: Let yours walk with you. It really does make a difference."),
                     SAY("PROF. ELM: If you find an Egg, keep it with your party. It needs to be near lively Pokémon to hatch.")),
    },
    {
        .device = DEVICE_POKEGEAR, .when = {IF_MET, CHAR_OAK}, .name = SAY("PROF. OAK"),
        .chat = CHAT(SAY("OAK: Hello, {PLAYER}! You've caught {STR_VAR_2} kinds of Pokémon so far, I see.\pOAK: Every page you fill helps us understand them a little better."),
                     SAY("OAK: I'm recording my radio show today. It's all about where Pokémon live.\pOAK: You could teach me a thing or two on that, I'm sure."),
                     SAY("OAK: Some Pokémon only come out at certain times of day. If you can't find one, try again later.")),
    },
    {
        .device = DEVICE_POKEGEAR, .when = {IF_MET, CHAR_BILL}, .name = SAY("BILL"),
        .chat = CHAT(SAY("BILL: Hiya, {PLAYER}! The storage system's running just fine.\pBILL: If your Boxes look crowded, that's a good sign. It means you're out there catching 'em!"),
                     SAY("BILL: I'm tinkering with the Time Capsule again. Connecting two eras isn't easy, you know."),
                     SAY("BILL: My family's from GOLDENROD. If you're passing by, say hello to them for me!")),
    },
    {
        .device = DEVICE_POKEGEAR, .when = {IF_MET, CHAR_KURT}, .name = SAY("KURT"),
        .chat = CHAT(SAY("KURT: Eh? Who's this? Oh, {PLAYER}. Speak up!\pKURT: If you've got APRICORNS, bring them over. I don't make BALLS over the phone."),
                     SAY("KURT: A good BALL takes a full day. You can't rush it.\pKURT: And never mind my back. It's fine."),
                     SAY("KURT: My granddaughter says hello. She's been learning to carve. She's got the hands for it.")),
    },
    {
        .device = DEVICE_POKEGEAR, .when = {IF_VAR, VAR_SAFARI_ZONE_GATE_STATE, 2}, .name = SAY("BAOBA"),
        .chat = CHAT(SAY("BAOBA: Ah, {PLAYER}! The SAFARI ZONE is open, as always.\pBAOBA: Take a good look around. You never know what's hiding in the grass."),
                     SAY("BAOBA: We keep changing the place around so the Pokémon stay happy. Come and see what's new!")),
    },
    {
        .device = DEVICE_POKEGEAR, .when = {IF_BADGE, REGION_JOHTO, 0}, .name = SAY("FALKNER"),
        .chat = CHAT(SAY("FALKNER: {PLAYER}. I'm training with my father's Pokémon.\pFALKNER: I lost to you once. I intend to soar higher for it."),
                     SAY("FALKNER: People say you can ground a Flying type with one jolt of electricity. I won't let them keep saying it.")),
    },
    {
        .device = DEVICE_POKEGEAR, .when = {IF_BADGE, REGION_JOHTO, 1}, .name = SAY("BUGSY"),
        .chat = CHAT(SAY("BUGSY: Oh, hi {PLAYER}! I was in ILEX FOREST, writing down where every bug Pokémon sleeps."),
                     SAY("BUGSY: There's always something new to learn about bug Pokémon. I'll be the authority on them one day!")),
    },
    {
        .device = DEVICE_POKEGEAR, .when = {IF_BADGE, REGION_JOHTO, 2}, .name = SAY("WHITNEY"),
        .chat = CHAT(SAY("WHITNEY: Hi, {PLAYER}! I'm out shopping in GOLDENROD! What's up?"),
                     SAY("WHITNEY: I wasn't crying that time! Okay, I was. But I'm over it!\pWHITNEY: MILTANK says hi!")),
    },
    {
        .device = DEVICE_POKEGEAR, .when = {IF_BADGE, REGION_JOHTO, 3}, .name = SAY("MORTY"),
        .chat = CHAT(SAY("MORTY: I had a feeling you would call, {PLAYER}."),
                     SAY("MORTY: I still look to the BELL TOWER every morning. One day I'll see what I'm training to see.")),
    },
    {
        .device = DEVICE_POKEGEAR, .when = {IF_BADGE, REGION_JOHTO, 4}, .name = SAY("CHUCK"),
        .chat = CHAT(SAY("CHUCK: WAHAHAH! {PLAYER}! I'm under the waterfall! You'll have to shout!"),
                     SAY("CHUCK: My wife says I should train less and eat less. I told her I can't do both!")),
    },
    {
        .device = DEVICE_POKEGEAR, .when = {IF_BADGE, REGION_JOHTO, 5}, .name = SAY("JASMINE"),
        .chat = CHAT(SAY("JASMINE: …Um, hello. This is JASMINE. …Oh, you knew that. You called me."),
                     SAY("JASMINE: AMPHY is doing well. The LIGHTHOUSE is shining tonight… Please come and see it sometime.")),
    },
    {
        .device = DEVICE_POKEGEAR, .when = {IF_BADGE, REGION_JOHTO, 6}, .name = SAY("PRYCE"),
        .chat = CHAT(SAY("PRYCE: Ah, {PLAYER}. Winter has been kind to these old bones this year."),
                     SAY("PRYCE: I have been with Pokémon for fifty years. They still teach me something each day.")),
    },
    {
        .device = DEVICE_POKEGEAR, .when = {IF_BADGE, REGION_JOHTO, 7}, .name = SAY("CLAIR"),
        .chat = CHAT(SAY("CLAIR: What is it, {PLAYER}? I'm in the middle of training."),
                     SAY("CLAIR: The DRAGON'S DEN doesn't forgive a lazy Trainer. Neither do I.\pCLAIR: …You're not lazy. I'll give you that.")),
    },
    {
        .device = DEVICE_POKEGEAR, .when = {IF_CLEAR, REGION_KANTO}, .name = SAY("{RIVAL}"),
        .chat = CHAT(SAY("{RIVAL}: Yo, {PLAYER}. Calling to say you miss me? Smell ya later!\p{RIVAL}: …Just kidding. What's up?"),
                     SAY("{RIVAL}: Gramps keeps asking how your POKéDEX is going. Do me a favor and call him instead of me.")),
    },
    {
        .device = DEVICE_POKEGEAR, .when = {IF_CLEAR, REGION_JOHTO}, .name = SAY("LANCE"),
        .chat = CHAT(SAY("LANCE: {PLAYER}. It's good to hear from you.\pLANCE: A Champion's work is never only battling. If you see something wrong, act on it."),
                     SAY("LANCE: My DRAGONITE still remembers our battle. So do I.")),
    },

    // ------------------------------------------------ Xtransceiver: Unova
    {
        .device = DEVICE_XTRANSCEIVER, .when = {IF_FROM, REGION_UNOVA}, .name = SAY("MOM"), .talk = XT_TALK_MOM,
    },
    {
        .device = DEVICE_XTRANSCEIVER, .when = {IF_MET, CHAR_JUNIPER}, .name = SAY("PROF. JUNIPER"), .talk = XT_TALK_JUNIPER,
    },
    {
        .device = DEVICE_XTRANSCEIVER, .when = {IF_EARLY_UNOVA, CHAR_CHEREN}, .name = SAY("CHEREN"),
        .now = NOW({{IF_CLEAR, REGION_UNOVA}, SAY("CHEREN: Even the one who beat the League still calls me?\pCHEREN: I'm training on Victory Road. I want to know what I'm getting strong for.")}),
        .chat = CHAT(SAY("CHEREN: {PLAYER}. What is it?\pCHEREN: Gym Badges from Unova: {STR_VAR_1}. I'm keeping count, you know.\pCHEREN: I won't be left behind. See you at the next Gym."),
                     SAY("CHEREN: Know your Pokémon's types and moves by heart. That's where a battle is decided.")),
    },
    {
        .device = DEVICE_XTRANSCEIVER, .when = {IF_EARLY_UNOVA, CHAR_BIANCA}, .name = SAY("BIANCA"),
        .now = NOW({{IF_CLEAR, REGION_UNOVA}, SAY("BIANCA: {PLAYER}! I'm helping out at Professor Juniper's lab now!\pBIANCA: There's so, so much to learn!")}),
        .chat = CHAT(SAY("BIANCA: Heeey, {PLAYER}! I can see you! Can you see me?\pBIANCA: We should battle the next time we run into each other, okay?"),
                     SAY("BIANCA: I've been taking my time and looking at everything along the way.\pBIANCA: Going slowly is fun too, you know!")),
    },
    {
        .device = DEVICE_XTRANSCEIVER, .when = {IF_LATER_UNOVA, CHAR_CHEREN}, .name = SAY("CHEREN"), .talk = XT_TALK_CHEREN,
    },
    {
        .device = DEVICE_XTRANSCEIVER, .when = {IF_LATER_UNOVA, CHAR_BIANCA}, .name = SAY("BIANCA"), .talk = XT_TALK_BIANCA,
    },
    {
        .device = DEVICE_XTRANSCEIVER, .when = {IF_LATER_BADGES, 1}, .name = SAY("HUGH"), .talk = XT_TALK_HUGH,
    },
    {
        .device = DEVICE_XTRANSCEIVER, .when = {IF_STRANGER, FALSE}, .name = SAY("CURTIS"), .talk = XT_TALK_STRANGER,
    },
    {
        .device = DEVICE_XTRANSCEIVER, .when = {IF_STRANGER, TRUE}, .name = SAY("YANCY"), .talk = XT_TALK_STRANGER,
    },

    // ------------------------------------------------ Holo Caster: Kalos, Team MZ, and the Shadow story's lab
    {
        .device = DEVICE_HOLO_CASTER, .name = SAY("{STR_VAR_1}"),
        .now = NOW({{IF_FLAG, FLAG_KALOS_RANK_A}, SAY("{STR_VAR_1}: Rank A! I'm still telling people about it!\p{STR_VAR_1}: The board wants to know how you did it. I said “by winning”. They want a graph.")},
                   {{IF_FLAG, FLAG_KALOS_BACK_DONE}, SAY("{STR_VAR_1}: {PLAYER}! The permanent Royale is really happening. I've hired two people! I'm somebody's boss!\p{STR_VAR_1}: Come by the room. Honorary members visit. It's still the rule.")}),
        .chat = CHAT(SAY("{STR_VAR_1}: {PLAYER}! Look at that, the Holo Caster works! How do I look? Blue?\p{STR_VAR_1}: Keep climbing the ranks. The whole room is following you."),
                     SAY("{STR_VAR_1}: {STR_VAR_2} asked how you were doing. Well. Looked at your Royale Card and nodded.\p{STR_VAR_1}: I've learned to read the nods."),
                     SAY("{STR_VAR_1}: The Royale only opens its doors to your rank's Trainers. If you're stuck, go and train with somebody new for a bit.")),
    },
    {
        .device = DEVICE_HOLO_CASTER, .name = SAY("LIDA"),
        .chat = CHAT(SAY("LIDA: {PLAYER}! Hi! You called ME!\pLIDA: I'm between rehearsals. Did you want to talk about battling or croissants? I can do both."),
                     SAY("LIDA: My teacher says keep dancing even when you miss a step. I think that works for battles too."),
                     SAY("LIDA: Naveen's finishing my new costume. I'm not allowed to see it. I've seen it. Don't tell him!")),
    },
    {
        .device = DEVICE_HOLO_CASTER, .name = SAY("NAVEEN"),
        .chat = CHAT(SAY("NAVEEN: …Oh. You called. Everyone else just sends messages.\pNAVEEN: It's nice, actually."),
                     SAY("NAVEEN: I've been drawing what people wear on the Magnet Train. Nobody looks at each other. They should."),
                     SAY("NAVEEN: I don't say much on calls. That doesn't mean hang up.")),
    },
    {
        .device = DEVICE_HOLO_CASTER, .name = SAY("KORRINA"),
        .now = NOW({{IF_FLAG, FLAG_KALOS_LEAGUE_DONE}, SAY("KORRINA: {PLAYER}! Lucario heard your voice and stood straight up!\pKORRINA: We're both still thinking about that League. We've got a lot more training to do!")}),
        .chat = CHAT(SAY("KORRINA: Hey, {PLAYER}! Hold on, let me stop rolling. …Okay! Stopped!"),
                     SAY("KORRINA: Mega Evolution is a bond you can see. If it feels off, don't force it. Spend the day together instead."),
                     SAY("KORRINA: Grandpa says I talk about you too much. I told him he'd do the same if he'd seen you battle!")),
    },
    {
        .device = DEVICE_HOLO_CASTER, .when = {IF_FLAG, FLAG_KALOS_RANK_A_ROOM}, .name = SAY("{STR_VAR_2}"),
        .now = NOW({{IF_FLAG, FLAG_KALOS_BACK_DONE}, SAY("{STR_VAR_2}: {PLAYER}. Floette's here. She's waving at you.\p{STR_VAR_2}: …So am I.")}),
        .chat = CHAT(SAY("{STR_VAR_2}: …{PLAYER}. I'm listening."),
                     SAY("{STR_VAR_2}: It's quiet tonight. I keep looking at the rooftops anyway. Habit.")),
    },
    {
        .device = DEVICE_HOLO_CASTER, .when = {IF_FLAG, FLAG_KALOS_GYM_AFTER + 0}, .name = SAY("VIOLA"),
        .chat = CHAT(SAY("VIOLA: {PLAYER}! Hold it right there! …Oh, I can't photograph a hologram. I've tried."),
                     SAY("VIOLA: My sister Alexa wants to write about the Royale. I said I'd take the pictures. Expect us both!")),
    },
    {
        .device = DEVICE_HOLO_CASTER, .when = {IF_FLAG, FLAG_KALOS_GYM_AFTER + 1}, .name = SAY("RAMOS"),
        .chat = CHAT(SAY("RAMOS: Ho! {PLAYER}! Standing in my greenhouse, all blue! Mind the seedlings. Hoho!"),
                     SAY("RAMOS: A plant grows at its own pace. So does a Trainer. You can't pull on the leaves to hurry it along.")),
    },
    {
        .device = DEVICE_HOLO_CASTER, .when = {IF_FLAG, FLAG_KALOS_GYM_AFTER + 2}, .name = SAY("CLEMONT"),
        .chat = CHAT(SAY("CLEMONT: {PLAYER}! You're coming through clearly! I adjusted my Holo Caster myself. It only smoked a little."),
                     SAY("CLEMONT: Bonnie says hello. She also says you should come and battle me again. I'd like that too.")),
    },
    {
        .device = DEVICE_HOLO_CASTER, .when = {IF_FLAG, FLAG_KALOS_GYM_AFTER + 4}, .name = SAY("GRANT"),
        .chat = CHAT(SAY("GRANT: {PLAYER}. Give me a second, I'm halfway up something.\pGRANT: …All right. Go ahead."),
                     SAY("GRANT: There's always a higher wall. That isn't bad news. It's the good part.")),
    },
    {
        .device = DEVICE_HOLO_CASTER, .when = {IF_FLAG, FLAG_KALOS_GYM_AFTER + 5}, .name = SAY("OLYMPIA"),
        .chat = CHAT(SAY("OLYMPIA: You call. I had already set down my tea."),
                     SAY("OLYMPIA: The stars are many tonight. One of them is bright over the place where you stand.")),
    },
    {
        .device = DEVICE_HOLO_CASTER, .when = {IF_FLAG, FLAG_KALOS_GYM_AFTER + 6}, .name = SAY("WULFRIC"),
        .chat = CHAT(SAY("WULFRIC: HA! {PLAYER}! Good to see you! Doesn't matter if it's a hologram, good to see you!"),
                     SAY("WULFRIC: Ice looks hard, but it changes with the weather. Be like that. Solid, not stubborn.")),
    },
    {
        .device = DEVICE_HOLO_CASTER, .when = {IF_FLAG, FLAG_KALOS_GYM_AFTER + 7}, .name = SAY("VALERIE"),
        .chat = CHAT(SAY("VALERIE: …Hello. You look like a little blue spirit. How lovely."),
                     SAY("VALERIE: I have been thinking of Johto. I may go home for a while. Really home, this time.")),
    },
    {
        .device = DEVICE_HOLO_CASTER, .when = {IF_FLAG, FLAG_KALOS_LEAGUE_DONE}, .name = SAY("DIANTHA"),
        .chat = CHAT(SAY("DIANTHA: {PLAYER}. What a pleasant surprise. I have a few minutes before my next scene."),
                     SAY("DIANTHA: Every battle is a performance, but the feeling in it has to be real. Yours always is.")),
    },
    {
        .device = DEVICE_HOLO_CASTER, .when = {IF_FLAG, FLAG_SHADOW_INTRO_DONE}, .name = SAY("EMMA"),
        .chat = CHAT(SAY("EMMA: {PLAYER}! Hi! Mable says I'm not supposed to walk around while I'm on this thing.\pEMMA: I'm walking around. What's up?"),
                     SAY("EMMA: If you find a Shadow Pokémon, keep it close and let it battle beside you. That's how its heart opens up.")),
    },
    {
        .device = DEVICE_HOLO_CASTER, .when = {IF_FLAG, FLAG_SHADOW_INTRO_DONE}, .name = SAY("MABLE"),
        .chat = CHAT(SAY("MABLE: You have my attention, {PLAYER}. For about a minute."),
                     SAY("MABLE: The research is going well. I'd be more specific, but you'd fall asleep.")),
    },

    // ------------------------------------------------ Rotom Phone: Galar, and the visitors from Paldea
    {
        .device = DEVICE_ROTOM_PHONE, .when = {IF_MET, CHAR_HOP}, .name = SAY("HOP"),
        .now = NOW({{IF_CLEAR, REGION_GALAR}, SAY("Hop: Hey, Champion! I'm in the lab with Sonia.\pHop: There's loads to learn to be a Professor. I'm going to do it, though. You'll see!")}),
        .chat = CHAT(SAY("Hop: {PLAYER}! Good timing, mate! We've just finished training.\pHop: Wooloo's been rolling about all morning!"),
                     SAY("Hop: We're rivals, yeah? So don't you slow down on my account!"),
                     SAY("Hop: Have you been camping lately? Nothing beats a curry with your team.")),
    },
    {
        .device = DEVICE_ROTOM_PHONE, .when = {IF_MET, CHAR_LEON}, .name = SAY("LEON"),
        .now = NOW({{IF_CLEAR, REGION_GALAR}, SAY("Leon: Champion {PLAYER}! Now that has a ring to it!\pLeon: I've got plenty to keep me busy. My goal hasn't changed: I want everyone in Galar to grow stronger!")}),
        .chat = CHAT(SAY("Leon: {PLAYER}! I was on my way to Wyndon. At least, I think I was. Charizard says it's the other way."),
                     SAY("Leon: Win or lose, look back at each battle and think it over. That's how you get to the next one."),
                     SAY("Leon: How's my little brother doing? Keep pushing him. He pushes you too, I can tell!")),
    },
    {
        .device = DEVICE_ROTOM_PHONE, .when = {IF_MET, CHAR_SONIA}, .name = SAY("SONIA"),
        .chat = CHAT(SAY("Sonia: Hiya, {PLAYER}! Yamper, down! …Sorry about that."),
                     SAY("Sonia: I've got books open on every table here. Galar's history is full of gaps, and I'm going to fill them."),
                     SAY("Sonia: Gran's still the sharpest mind in the region. Don't tell her I said so, I'll never hear the end of it.")),
    },
    {
        .device = DEVICE_ROTOM_PHONE, .when = {IF_MET, CHAR_MAGNOLIA}, .name = SAY("PROF. MAGNOLIA"),
        .chat = CHAT(SAY("Magnolia: Ah, {PLAYER}. Do make sure your Dynamax Band is kept dry."),
                     SAY("Magnolia: I have studied Dynamax most of my life, and it can still surprise me. That is what keeps one young.")),
    },
    {
        .device = DEVICE_ROTOM_PHONE, .when = {IF_MET, CHAR_MARNIE}, .name = SAY("MARNIE"),
        .chat = CHAT(SAY("Marnie: Oh, {PLAYER}. Morpeko's just eaten, so we've got a minute."),
                     SAY("Marnie: Team Yell's behavin'. Mostly. If they're not, you tell me."),
                     SAY("Marnie: I'm goin' to make Spikemuth somewhere people want to visit. You'd better come when I do.")),
    },
    {
        .device = DEVICE_ROTOM_PHONE, .when = {IF_MET, CHAR_BEDE}, .name = SAY("BEDE"),
        .chat = CHAT(SAY("Bede: You? Well, I suppose I can spare a moment for you."),
                     SAY("Bede: I'll have you know my Pokémon and I are improving every day. I look forward to showing you.")),
    },
    {
        .device = DEVICE_ROTOM_PHONE, .when = {IF_MET, CHAR_RAIHAN}, .name = SAY("RAIHAN"),
        .chat = CHAT(SAY("Raihan: {PLAYER}! Say hi, I'm filming! …Kidding. My Rotom's charging."),
                     SAY("Raihan: The weather decides half my battles. The other half's down to me. Come and test that any time.")),
    },
    {
        .device = DEVICE_ROTOM_PHONE, .when = {IF_FLAG, FLAG_PW_PALDEA_STARTER}, .name = SAY("NEMONA"),
        .now = NOW({{IF_FLAG, FLAG_PW_PALDEA_LEAGUE_DONE}, SAY("NEMONA: {PLAYER}! You beat GEETA! You're Champion rank, just like me!\pNEMONA: You know what that means, right? BATTLES! All of them! With me!")}),
        .chat = CHAT(SAY("NEMONA: {PLAYER}! Are you calling to battle? Please say you're calling to battle!"),
                     SAY("NEMONA: I threw a Poké Ball at a wild Pokémon today and missed. Twice. My arm's fine. My pride isn't!"),
                     SAY("NEMONA: How's your team coming along? Raise them however you like. I'll be ready for it!")),
    },
    {
        .device = DEVICE_ROTOM_PHONE, .when = {IF_FLAG, FLAG_PW_PALDEA_STARTER}, .name = SAY("ARVEN"),
        .chat = CHAT(SAY("ARVEN: Hey, little buddy. I've got something on the stove, so talk fast."),
                     SAY("ARVEN: Mabosstiff's doing great. He ate two sandwiches today. Two! One of them was mine."),
                     SAY("ARVEN: Make sure you eat something decent out there. Your Pokémon too.")),
    },
    {
        .device = DEVICE_ROTOM_PHONE, .when = {IF_FLAG, FLAG_PW_PALDEA_STARTER}, .name = SAY("PENNY"),
        .chat = CHAT(SAY("PENNY: …You could've just messaged me, you know."),
                     SAY("PENNY: I'm in the middle of some code. It's fine. I needed to look at something that isn't a screen. …You're on a screen."),
                     SAY("PENNY: If your Rotom Phone's being weird, switch it off and on again. I'm serious. It likes the rest.")),
    },
    {
        .device = DEVICE_ROTOM_PHONE, .when = {IF_VAR, VAR_PW_PALDEA_LEAGUE, 2}, .name = SAY("GEETA"),
        .now = NOW({{IF_FLAG, FLAG_PW_PALDEA_LEAGUE_DONE}, SAY("GEETA: Champion {PLAYER}. It is a pleasure to call you that.\pGEETA: I hope you will go on helping others find their own brilliance.")}),
        .chat = CHAT(SAY("GEETA: {PLAYER}. My Gym Leaders are looking forward to meeting you. Seek them out across Unova."),
                     SAY("GEETA: I have a meeting in four minutes. I have had one every four minutes since morning.\pGEETA: Your call is a welcome exception.")),
    },
};

#undef SAY
#undef CHAT
#undef NOW
