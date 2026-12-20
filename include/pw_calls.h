#ifndef GUARD_PW_CALLS_H
#define GUARD_PW_CALLS_H

// Pokémon World: the devices and their calls (src/pw_calls.c, src/pw_xtrans.c, src/pw_devices.c)

enum PwDevice
{
    DEVICE_POKEGEAR,
    DEVICE_POKENAV,
    DEVICE_POKETCH,
    DEVICE_XTRANSCEIVER,
    DEVICE_HOLO_CASTER,
    DEVICE_ROTOM_PHONE,
    DEVICE_COUNT,
};

bool32 PW_OwnsDevice(u32 device);               // src/pw_devices.c
void PW_DebugToggleDevice(u32 device);

void PW_CallOnDevice(u32 device);               // the next call comes through on this one, whatever the player chose
bool32 PW_TakeCall(u8 *text);                   // an expanded call: TRUE if a screen or a hologram shows it; else it's made to fit the window
bool32 PW_StartTrainerCall(u32 trainerId);       // a random call: TRUE if a screen or a hologram shows it
bool32 PW_IsCallOn(void);
void PW_EndCall(void);                          // (by the screen, once the map is back)
void PW_FitCallText(u8 *dst, const u8 *src, u32 width);
const u8 *PW_CallBody(const u8 *text);          // past its "… … Beep!" pages
const u8 *PW_CallSpeaker(const u8 *page, u8 *name);   // "NAME: " off the page's start (name empty: none)
bool32 PW_CallNameIs(const u8 *name, const u8 *what);
bool32 PW_LoadCallIcon(u8 *tiles, u16 *palette);      // the ringing window's turning picture, eight of 4x4 tiles, its colours among the window's

// src/pw_xtrans.c
enum { XT_TALK_NONE, XT_TALK_JUNIPER, XT_TALK_CHEREN, XT_TALK_BIANCA, XT_TALK_MOM, XT_TALK_HUGH, XT_TALK_STRANGER };
void PW_XtransCall(const u8 *text);             // the screen, with someone's lines
void PW_XtransTalk(u32 who);                    // the screen, with a contact who answers questions
void PW_XtransList(void);                       // the screen, with the contacts to choose from; VAR_RESULT: TRUE if one was called

// the contact books, by a contact's number in them (src/pw_calls.c)
u32 PW_ListContacts(u32 device, u8 *ids, u32 max);
void PW_GetContactName(u32 id, u8 *dst);
u32 PW_GetContactTalk(u32 id);                  // XT_TALK_*
void PW_GetContactText(u32 id, u8 *dst);        // what they say, for a plain call

// src/bw_script.c's CallXTransceiver, for Black's calls (1-6) and Black 2's (1-8)
bool32 PW_StartUnovaCall(bool32 black2, u32 call, const u8 *const *lines, u32 count);
const u8 *const *PW_B2CallLines(u32 call, u32 *count);

// the saved choice (VAR_PW_CALLS): 0 by the region, else the device + 1; above it, the calls with the Xtransceiver's
// owner (later Unova): how many, + 1, and who it is
#define CALLS_DEVICE(v)     ((v) & 15)
#define CALLS_STRANGER(v)   ((v) >> 8 & 127)
#define CALLS_YANCY         0x8000

extern const u16 *gPwDirectPicture;             // src/platform/gba_fast_draw.c: a 240x160 picture over everything

bool32 PW_DebugUnovaCall(bool32 black2, u32 call);      // src/bw_script.c

#endif // GUARD_PW_CALLS_H
