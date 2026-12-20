// Pokémon World: the Xtransceiver's screen. Everyone on the call has a panel with the place they call from behind them,
// blinks, and moves their mouth as their text comes up, as in Black and Black 2; their pictures, the places and Black
// 2's conversations are the games' (tools/pokemon_world/bw/xtrans.py). The contacts answer the questions they do in
// Black 2; what it keeps in tables per species and type is put together here from this game's own data.
//
// Portraits have up to 255 colours each, so the screen is drawn in plain colours (gPwDirectPicture).
#include "global.h"
#include "battle_main.h"
#include "battle_util.h"
#include "bg.h"
#include "data.h"
#include "decompress.h"
#include "event_data.h"
#include "field_player_avatar.h"
#include "field_screen_effect.h"
#include "field_weather.h"
#include "gpu_regs.h"
#include "international_string_util.h"
#include "item.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "move.h"
#include "overworld.h"
#include "palette.h"
#include "party_menu.h"
#include "pokedex.h"
#include "pokemon.h"
#include "pokemon_world.h"
#include "pw_calls.h"
#include "random.h"
#include "region_map.h"
#include "regions.h"
#include "rtc.h"
#include "scanline_effect.h"
#include "script.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "strings.h"
#include "task.h"
#include "text.h"
#include "window.h"
#include "constants/items.h"
#include "constants/map_types.h"
#include "constants/pw_story.h"
#include "constants/rgb.h"
#include "constants/rtc.h"
#include "constants/songs.h"
#include "constants/weather.h"

#include "data/pw_xtrans.h"
#include "data/pw_xtrans_text.h"

#define PIC_W       128
#define PIC_H       160
#define PANEL_H     112         // the panels; the text box is under them
#define PIC_TOP     6           // the portrait's first row shown
#define TEXT_X      12
#define TEXT_Y      (PANEL_H + 13)
#define TEXT_W      216
#define MAX_PANELS  4
#define NAME_SIZE   24
#define TEXT_SIZE   2800
#define FADE        16
#define LIST_MAX    7
#define SEE_THROUGH 0x8000

enum { ST_FADE_IN, ST_TALK, ST_PAGE_END, ST_MENU, ST_MONS, ST_LEAVE };
enum { KEY_NONE, KEY_PAGE, KEY_SCROLL, KEY_END };
enum { DO_TALK, DO_STORY, DO_EVOLUTION, DO_POKEDEX, DO_TYPES, DO_ABILITY, DO_FRIENDSHIP, DO_EFFORT, DO_BYE };
enum { AFTER_MENU, AFTER_LEAVE };

struct Panel
{
    const u16 *pic;             // palette and pixels
    const u8 *parts[6];         // eyes open, half, shut; mouth closed, half, open
    const u16 *view;
    u8 *front;                  // or the player's battle picture: its pixels and colours
    u16 colours[16];
    u8 frontSize, frontTop;
    u8 blink;                   // frames into a blink (0: none)
    u8 nextBlink;
    u8 name[NAME_SIZE];
};

static EWRAM_DATA u16 sPicture[DISPLAY_WIDTH * DISPLAY_HEIGHT] = {0};

static EWRAM_DATA struct
{
    struct Panel panels[MAX_PANELS];
    u8 panelCount;
    u8 speaker;                 // whose panel speaks
    u8 state;
    u8 key;                     // the key waited for
    u8 after;                   // where a conversation goes when it's said
    u8 fade;
    u8 who;                     // XT_TALK_*
    u8 doing;
    u8 cursor;
    u8 monCursor;
    u8 listCount;
    u8 listDo[LIST_MAX];
    u8 list[LIST_MAX][40];
    u8 prompt[100];
    u8 lines[2][120];
    u8 line, at;
    u8 wait;
    u16 frame;
    const u8 *next;
    u8 text[TEXT_SIZE];
} *sXt = NULL;

static EWRAM_DATA u8 *sCallText = NULL;     // a call waiting for the screen
static EWRAM_DATA u8 sCallWith = 0;         // or a contact
static EWRAM_DATA u8 sTalked[8] = {0};      // conversations had, by XT_TALK_*

const u16 *gPwDirectPicture = NULL;

static void CB2_OpenXtrans(void);

// ---------------------------------------------------------------- the pictures

static u32 PortraitOf(const u8 *name)
{
    bool32 later = FlagGet(FLAG_PW_UNOVA_TIME_SKIP);
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sXtCustom); i++)        // pictures added by hand come first
        if (sXtCustom[i].name != NULL && PW_CallNameIs(name, sXtCustom[i].name))
            return sXtCustom[i].id;
    if (PW_CallNameIs(name, COMPOUND_STRING("JUNIPER")))
        return later ? XT_JUNIPER2 : XT_JUNIPER;
    if (PW_CallNameIs(name, COMPOUND_STRING("CHEREN")))
        return later ? XT_CHEREN2 : XT_CHEREN;
    if (PW_CallNameIs(name, COMPOUND_STRING("BIANCA")))
        return later ? XT_BIANCA2 : XT_BIANCA;
    if (PW_CallNameIs(name, COMPOUND_STRING("HUGH")))
        return XT_HUGH;
    if (PW_CallNameIs(name, COMPOUND_STRING("MOM")) && PW_GetStartRegion() == REGION_UNOVA)
    {
        u32 design = PW_GetPlayerDesign();

        return design == PW_DESIGN_NATE || design == PW_DESIGN_ROSA ? XT_MOM2 : XT_MOM;
    }
    return XT_AUDIO_ONLY;
}

static const u16 *ViewHere(void)
{
    static const u8 sDay[] = {[TIME_MORNING] = 0, [TIME_DAY] = 0, [TIME_EVENING] = 1, [TIME_NIGHT] = 2};
    static const u8 sForest[] = _("FOREST"), sWood[] = _("WOOD");
    u32 view, time = GetTimeOfDay(), i, k;
    u8 name[40];

    switch (gMapHeader.mapType)
    {
    case MAP_TYPE_INDOOR:
    case MAP_TYPE_SECRET_BASE:
        return sXtViews[XT_VIEW_ROOM];
    case MAP_TYPE_UNDERGROUND:
        return sXtViews[XT_VIEW_CAVE];
    case MAP_TYPE_TOWN:
    case MAP_TYPE_CITY:
        view = XT_VIEW_CITY_DAY;
        break;
    case MAP_TYPE_OCEAN_ROUTE:
        view = XT_VIEW_SEA_DAY;
        break;
    default:
        view = XT_VIEW_HILLS_DAY;
        if (gMapHeader.weather == WEATHER_SANDSTORM)
            view = XT_VIEW_DESERT_DAY;
        GetMapName(name, gMapHeader.regionMapSectionId, 0);
        for (i = 0; name[i] != EOS; i++)
        {
            for (k = 0; sForest[k] != EOS && (name[i + k] == sForest[k] || name[i + k] == sForest[k] - CHAR_A + CHAR_a); k++)
                ;
            if (sForest[k] == EOS)
                view = XT_VIEW_FOREST_DAY;
            for (k = 0; sWood[k] != EOS && (name[i + k] == sWood[k] || name[i + k] == sWood[k] - CHAR_A + CHAR_a); k++)
                ;
            if (sWood[k] == EOS)
                view = XT_VIEW_FOREST_DAY;
        }
        break;
    }
    return sXtViews[view + (time < ARRAY_COUNT(sDay) ? sDay[time] : 0)];
}

// where they'd be when called
static const u16 *ViewOf(const u8 *name)
{
    static const u8 sDay[] = {[TIME_MORNING] = 0, [TIME_DAY] = 0, [TIME_EVENING] = 1, [TIME_NIGHT] = 2};
    u32 time = GetTimeOfDay(), add = time < ARRAY_COUNT(sDay) ? sDay[time] : 0;

    if (PW_CallNameIs(name, COMPOUND_STRING("BIANCA")))
        return sXtViews[XT_VIEW_HILLS_DAY + add];
    if (PW_CallNameIs(name, COMPOUND_STRING("CHEREN")) || PW_CallNameIs(name, COMPOUND_STRING("HUGH")))
        return sXtViews[XT_VIEW_CITY_DAY + add];
    return sXtViews[XT_VIEW_ROOM];
}

static void SetPortrait(struct Panel *panel, u32 id)
{
    const u8 *face = sXtPortraits[id].face;
    u32 i;

    panel->pic = sXtPortraits[id].pic;
    for (i = 0; i < 6; i++)
    {
        panel->parts[i] = face;
        if (face != NULL)
            face += 4 + 2 * face[2] * face[3];
    }
    panel->nextBlink = 40 + Random() % 100;
}

// the player: their own portrait, or their battle picture enlarged
static void AddPlayer(void)
{
    static const u8 sPlayer[] = _("PLAYER ");
    struct Panel *panel = &sXt->panels[sXt->panelCount++];
    u32 design = PW_GetPlayerDesign(), i, x, pic;
    u8 name[40];

    StringCopy(panel->name, gSaveBlock2Ptr->playerName);
    panel->view = ViewHere();
    StringCopy(StringCopy(name, sPlayer), gPwDesigns[design].name);
    for (i = 0; i < ARRAY_COUNT(sXtCustom); i++)
    {
        if (sXtCustom[i].name != NULL && PW_CallNameIs(name, sXtCustom[i].name))
        {
            SetPortrait(panel, sXtCustom[i].id);
            return;
        }
    }
    switch (design)
    {
    case PW_DESIGN_HILBERT: SetPortrait(panel, XT_HILBERT); return;
    case PW_DESIGN_HILDA:   SetPortrait(panel, XT_HILDA);   return;
    case PW_DESIGN_NATE:    SetPortrait(panel, XT_NATE);    return;
    case PW_DESIGN_ROSA:    SetPortrait(panel, XT_ROSA);    return;
    }
    pic = design < PW_DESIGN_COUNT && gPwDesigns[design].name != NULL ? gPwDesigns[design].trainerPic
        : gSaveBlock2Ptr->playerGender == MALE ? TRAINER_PIC_BRENDAN : TRAINER_PIC_MAY;
    panel->frontSize = IsTrainerFrontPicBig(pic) ? 96 : 64;
    panel->front = AllocZeroed(panel->frontSize * panel->frontSize / 2 + 0x400);
    DecompressDataWithHeaderWram(GetTrainerFrontPicData(pic), panel->front);
    memcpy(panel->colours, GetTrainerFrontPicPalette(pic), 32);
    for (i = 0; i < panel->frontSize / 2; i++)          // its first row with anything in it
    {
        for (x = 0; x < panel->frontSize / 2; x++)
            if (panel->front[(i / 8 * (panel->frontSize / 8) + x / 4) * 32 + i % 8 * 4 + x % 4])
                break;
        if (x < panel->frontSize / 2)
            break;
    }
    panel->frontTop = i;
}

static u32 AddCaller(const u8 *name)
{
    struct Panel *panel;
    u32 i;

    for (i = 0; i < sXt->panelCount; i++)
        if (!StringCompare(sXt->panels[i].name, name))
            return i;
    if (sXt->panelCount >= MAX_PANELS - 1)
        return sXt->panelCount - 1;
    panel = &sXt->panels[sXt->panelCount++];
    StringCopy(panel->name, name);
    panel->view = ViewOf(name);
    SetPortrait(panel, PortraitOf(name));
    return i;
}

// ---------------------------------------------------------------- drawing

static void Dot(s32 x, s32 y, u32 colour)
{
    if (x >= 0 && x < DISPLAY_WIDTH && y >= 0 && y < DISPLAY_HEIGHT)
        sPicture[y * DISPLAY_WIDTH + x] = colour;
}

static void Box(s32 x, s32 y, s32 w, s32 h, u32 colour)
{
    s32 i, k;

    for (i = y; i < y + h; i++)
        for (k = x; k < x + w; k++)
            Dot(k, i, colour);
}

static void Text(const u8 *str, s32 x, s32 y, u32 colour, u32 shadow)
{
    static const u8 sColours[] = {0, 1, 2};
    const u8 *tiles = (const u8 *)GetWindowAttribute(0, WINDOW_TILE_DATA);
    u32 i, k, w = min(GetStringWidth(FONT_NORMAL, str, 0) + 1, DISPLAY_WIDTH);

    FillWindowPixelBuffer(0, PIXEL_FILL(0));
    AddTextPrinterParameterized4(0, FONT_NORMAL, 0, 0, 0, 0, sColours, TEXT_SKIP_DRAW, str);
    for (i = 0; i < 16; i++)
    {
        for (k = 0; k < w; k++)
        {
            u32 v = tiles[(i / 8 * 30 + k / 8) * 32 + i % 8 * 4 + k % 8 / 2];

            v = k & 1 ? v >> 4 : v & 15;
            if (v)
                Dot(x + k, y + i, v == 1 ? colour : shadow);
        }
    }
}

static void DrawPart(const u8 *part, s32 left, s32 clipL, s32 clipR)
{
    const u16 *c;
    u32 i, k;

    if (part == NULL || part[2] == 0)
        return;
    c = (const u16 *)(part + 4);
    for (i = 0; i < part[3]; i++)
    {
        for (k = 0; k < part[2]; k++, c++)
        {
            s32 x = left + part[0] + (s32)k, y = (s32)(part[1] + i) - PIC_TOP;

            if (*c != SEE_THROUGH && x >= clipL && x < clipR && y >= 0 && y < PANEL_H)
                Dot(x, y, *c);
        }
    }
}

static void DrawPanel(struct Panel *panel, u32 i, bool32 talking)
{
    static const u8 sBlink[] = {1, 1, 2, 2, 2, 1, 1};
    static const u8 sMouth[] = {0, 1, 2, 1};
    s32 l = i * DISPLAY_WIDTH / sXt->panelCount, r = (i + 1) * DISPLAY_WIDTH / sXt->panelCount;
    s32 left = (l + r) / 2 - PIC_W / 2, x, y;
    const u8 *view = (const u8 *)(panel->view + 256), *pic = (const u8 *)(panel->pic + 256);

    for (y = 0; y < PANEL_H; y++)
    {
        for (x = l; x < r; x++)
        {
            s32 px = x - left;
            u32 c = 0, v;

            if (px >= 0 && px < PIC_W)
            {
                c = panel->view[view[(y + PIC_TOP) * PIC_W + px]];
                if (panel->pic != NULL && (v = pic[(y + PIC_TOP) * PIC_W + px]) != 0)
                    c = panel->pic[v];
            }
            sPicture[y * DISPLAY_WIDTH + x] = c;
        }
    }
    if (panel->front != NULL)
    {
        s32 size = panel->frontSize;

        left = (l + r) / 2 - size;
        for (y = 0; y < PANEL_H; y++)
        {
            s32 sy = panel->frontTop + (y - 10) / 2;

            if (y < 10 || sy >= size)
                continue;
            for (x = l; x < r; x++)
            {
                s32 sx = (x - left) / 2;
                u32 v;

                if (x < left || sx >= size)
                    continue;
                v = panel->front[(sy / 8 * (size / 8) + sx / 8) * 32 + sy % 8 * 4 + sx % 8 / 2];
                v = sx & 1 ? v >> 4 : v & 15;
                if (v)
                    Dot(x, y, panel->colours[v]);
            }
        }
    }
    else if (panel->parts[0] != NULL)
    {
        if (panel->blink)
        {
            DrawPart(panel->parts[sBlink[panel->blink - 1]], left, l, r);
            if (++panel->blink > ARRAY_COUNT(sBlink))
                panel->blink = 0, panel->nextBlink = 60 + Random() % 160;
        }
        else if (--panel->nextBlink == 0)
        {
            panel->blink = 1;
        }
        if (talking)
            DrawPart(panel->parts[3 + sMouth[sXt->frame / 5 % 4]], left, l, r);
    }
    if (i)
        Box(l - 1, 0, 2, PANEL_H, RGB(4, 5, 8));
    // the one speaking has a bright frame
    if (i == sXt->speaker)
    {
        u32 c = RGB(12, 27, 31);

        Box(l + (i != 0), 0, r - l - (i != 0), 2, c);
        Box(l + (i != 0), PANEL_H - 2, r - l - (i != 0), 2, c);
        Box(l + (i != 0), 0, 2, PANEL_H, c);
        Box(r - 2 - (i + 1 < sXt->panelCount), 0, 2, PANEL_H, c);
    }
}

static void DrawList(const u8 items[][40], u32 count, u32 cursor, s32 right, s32 bottom)
{
    u32 i, w = 0;

    for (i = 0; i < count; i++)
        w = max(w, GetStringWidth(FONT_NORMAL, items[i], 0));
    w += 22;
    Box(right - w, bottom - count * 14 - 8, w, count * 14 + 8, RGB(6, 8, 13));
    Box(right - w + 2, bottom - count * 14 - 6, w - 4, count * 14 + 4, RGB(29, 30, 31));
    for (i = 0; i < count; i++)
    {
        s32 y = bottom - 5 - (count - i) * 14;

        if (i == cursor)
            Box(right - w + 4, y, w - 8, 14, RGB(16, 27, 31));
        Text(items[i], right - w + 12, y - 1, RGB(7, 7, 9), RGB(23, 24, 26));
    }
}

static void MonName(u32 slot, u8 *dst)
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][slot];

    GetMonData(mon, MON_DATA_NICKNAME, dst);
    StringGet_Nickname(dst);
}

static void DrawScreen(void)
{
    static const u8 sTag[] = _(" ");
    const struct Panel *who = &sXt->panels[sXt->speaker];
    u32 i, w;
    bool32 talking = sXt->state == ST_TALK;

    for (i = 0; i < sXt->panelCount; i++)
        DrawPanel(&sXt->panels[i], i, talking && i == sXt->speaker);
    // the box
    Box(0, PANEL_H, DISPLAY_WIDTH, DISPLAY_HEIGHT - PANEL_H, RGB(3, 5, 9));
    Box(2, PANEL_H + 2, DISPLAY_WIDTH - 4, DISPLAY_HEIGHT - PANEL_H - 4, RGB(8, 13, 20));
    Box(3, PANEL_H + 3, DISPLAY_WIDTH - 6, DISPLAY_HEIGHT - PANEL_H - 6, RGB(4, 7, 13));
    if (who->name[0] != EOS && StringCompare(who->name, sTag))
    {
        w = GetStringWidth(FONT_NORMAL, who->name, 0) + 12;
        Box(6, PANEL_H - 6, w, 17, RGB(3, 5, 9));
        Box(7, PANEL_H - 5, w - 2, 15, RGB(12, 27, 31));
        Text(who->name, 12, PANEL_H - 5, RGB(3, 5, 9), RGB(9, 20, 24));
    }
    if (sXt->state == ST_MENU || sXt->state == ST_MONS)
    {
        u8 a[100];
        u8 *b;

        StringCopy(a, sXt->prompt);
        for (b = a; *b != EOS && *b != CHAR_NEWLINE; b++)
            ;
        if (*b == CHAR_NEWLINE)
        {
            *b++ = EOS;
            Text(b, TEXT_X, TEXT_Y + 15, RGB_WHITE, RGB(9, 11, 16));
        }
        Text(a, TEXT_X, TEXT_Y, RGB_WHITE, RGB(9, 11, 16));
    }
    else
    {
        Text(sXt->lines[0], TEXT_X, TEXT_Y, RGB_WHITE, RGB(9, 11, 16));
        Text(sXt->lines[1], TEXT_X, TEXT_Y + 15, RGB_WHITE, RGB(9, 11, 16));
    }
    if (sXt->state == ST_MENU)
        DrawList(sXt->list, sXt->listCount, sXt->cursor, DISPLAY_WIDTH - 4, PANEL_H - 4);
    if (sXt->state == ST_MONS)
        DrawList(sXt->list, sXt->listCount, sXt->monCursor, DISPLAY_WIDTH - 4, PANEL_H - 4);
    if (sXt->state == ST_PAGE_END && sXt->frame / 16 % 2)
        for (i = 0; i < 4; i++)
            Box(DISPLAY_WIDTH - 15 + i, DISPLAY_HEIGHT - 11 + i, 7 - 2 * i, 1, RGB(12, 27, 31));
    if (sXt->fade < FADE)
    {
        for (i = 0; i < ARRAY_COUNT(sPicture); i++)
        {
            u32 c = sPicture[i];

            sPicture[i] = RGB(GET_R(c) * sXt->fade / FADE, GET_G(c) * sXt->fade / FADE, GET_B(c) * sXt->fade / FADE);
        }
    }
}

// ---------------------------------------------------------------- the text

static void ClearLines(void)
{
    sXt->lines[0][0] = sXt->lines[1][0] = EOS;
    sXt->line = sXt->at = 0;
}

static void StartPage(void)
{
    u8 name[NAME_SIZE];

    ClearLines();
    sXt->next = PW_CallSpeaker(sXt->next, name);
    if (name[0] != EOS)
        sXt->speaker = AddCaller(name);
}

static void Say(const u8 *text, u32 after)
{
    u32 n;

    if (text != sXt->text)
        PW_FitCallText(sXt->text, text, TEXT_W);
    n = StringLength(sXt->text);
    while (n && sXt->text[n - 1] == CHAR_PROMPT_CLEAR)
        sXt->text[--n] = EOS;
    sXt->next = sXt->text;
    sXt->after = after;
    sXt->state = ST_TALK;
    StartPage();
}

static void ScrollLine(void)
{
    StringCopy(sXt->lines[0], sXt->lines[1]);
    sXt->lines[1][0] = EOS;
    sXt->line = 1;
    sXt->at = 0;
}

static bool32 Letter(void)      // one more; FALSE once a key is waited for
{
    u8 *line = sXt->lines[sXt->line];
    u32 c = *sXt->next;

    switch (c)
    {
    case EOS:
        sXt->key = KEY_END;
        return FALSE;
    case CHAR_PROMPT_CLEAR:
        sXt->next++;
        sXt->key = KEY_PAGE;
        return FALSE;
    case CHAR_PROMPT_SCROLL:
        sXt->next++;
        sXt->key = KEY_SCROLL;
        return FALSE;
    case CHAR_NEWLINE:
        sXt->next++;
        if (sXt->line == 0)
            sXt->line = 1, sXt->at = 0;
        else
            ScrollLine();
        return TRUE;
    case EXT_CTRL_CODE_BEGIN:
        sXt->next += 1 + GetExtCtrlCodeLength(sXt->next[1]);
        return TRUE;
    }
    if (sXt->at < sizeof(sXt->lines[0]) - 3)
    {
        line[sXt->at++] = c;
        if (c == CHAR_KEYPAD_ICON || c == CHAR_EXTRA_SYMBOL)
            line[sXt->at++] = *++sXt->next;
        line[sXt->at] = EOS;
    }
    sXt->next++;
    return TRUE;
}

// ---------------------------------------------------------------- the contacts

static const struct
{
    u8 hello, bye, prompt, talk, talks;
    u8 options[5][2];           // what is asked, its text
} sTalks[] =
{
    [XT_TALK_JUNIPER] = {59, 70, 14, 60, 10, {{DO_TALK, 9}, {DO_EVOLUTION, 10}, {DO_POKEDEX, 11}, {DO_BYE, 12}}},
    [XT_TALK_HUGH] = {71, 82, 18, 72, 8, {{DO_TALK, 15}, {DO_STORY, 16}, {DO_BYE, 17}}},
    [XT_TALK_CHEREN] = {136, 147, 25, 137, 10, {{DO_TALK, 19}, {DO_TYPES, 20}, {DO_ABILITY, 21}, {DO_BYE, 22}}},
    [XT_TALK_BIANCA] = {148, 159, 51, 149, 9, {{DO_TALK, 26}, {DO_FRIENDSHIP, 27}, {DO_EFFORT, 28}, {DO_BYE, 29}}},
    [XT_TALK_MOM] = {160, 171, 55, 161, 10, {{DO_TALK, 56}, {DO_BYE, 57}}},
};

static const u8 *const sTalkNames[] = {[XT_TALK_JUNIPER] = COMPOUND_STRING("JUNIPER"), [XT_TALK_CHEREN] = COMPOUND_STRING("CHEREN"),
    [XT_TALK_BIANCA] = COMPOUND_STRING("BIANCA"), [XT_TALK_MOM] = COMPOUND_STRING("MOM"), [XT_TALK_HUGH] = COMPOUND_STRING("HUGH")};

static void SayLine(const u8 *line, u32 after)
{
    u8 *text = Alloc(TEXT_SIZE);

    StringExpandPlaceholders(text, line);
    Say(text, after);
    Free(text);
}

static void OpenMenu(void)
{
    u32 i;

    sXt->state = ST_MENU;
    StringCopy(sXt->prompt, sXtContact[sTalks[sXt->who].prompt]);
    for (i = 0; i < 5 && sTalks[sXt->who].options[i][1]; i++)
    {
        StringCopy(sXt->list[i], sXtContact[sTalks[sXt->who].options[i][1]]);
        sXt->listDo[i] = sTalks[sXt->who].options[i][0];
    }
    sXt->listCount = i;
}

static void OpenMons(u32 prompt)
{
    u32 i, n = 0;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES) == SPECIES_NONE)
            continue;
        MonName(i, sXt->list[n]);
        sXt->listDo[n++] = i;
    }
    if (n == 0)
        return;
    StringCopy(sXt->list[n], gText_Cancel);
    sXt->listDo[n++] = PARTY_SIZE;
    sXt->listCount = n;
    sXt->monCursor = min(sXt->monCursor, n - 1);
    StringExpandPlaceholders(sXt->prompt, sXtContact[prompt]);
    sXt->state = ST_MONS;
}

static u8 *Add(u8 *dst, const u8 *src)
{
    return StringCopy(dst, src);
}

// "A Normal- and Flying-type Pokémon… It's weak against Rock-, Electric-, and Ice-type attacks."
static void SayTypes(struct Pokemon *mon)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES_OR_EGG), a = GetSpeciesType(species, 0), b = GetSpeciesType(species, 1), t, n = 0, k = 0;
    u8 weak[NUMBER_OF_MON_TYPES];
    u8 *text = Alloc(600), *p = text;
    u32 first = gTypesInfo[a].name[0];

    for (t = TYPE_NORMAL; t < NUMBER_OF_MON_TYPES; t++)
    {
        uq4_12_t m;

        if (t == TYPE_MYSTERY || t == TYPE_STELLAR)
            continue;
        m = GetTypeModifier(t, a);
        if (a != b)
            m = uq4_12_multiply(m, GetTypeModifier(t, b));
        if (m > UQ_4_12(1.0))
            weak[n++] = t;
    }
    p = Add(p, first == CHAR_E || first == CHAR_I ? COMPOUND_STRING("An ") : COMPOUND_STRING("A "));
    p = Add(p, gTypesInfo[a].name);
    if (a != b)
    {
        p = Add(p, COMPOUND_STRING("- and "));
        p = Add(p, gTypesInfo[b].name);
    }
    p = Add(p, COMPOUND_STRING("-type Pokémon...\p"));
    if (n == 0)
    {
        p = Add(p, COMPOUND_STRING("It isn't weak against any type."));
    }
    else
    {
        p = Add(p, n == 1 ? COMPOUND_STRING("It's weak against only ") : COMPOUND_STRING("It's weak against "));
        for (k = 0; k < n; k++)
        {
            if (k && k == n - 1)
                p = Add(p, n == 2 ? COMPOUND_STRING(" and ") : COMPOUND_STRING(", and "));
            else if (k)
                p = Add(p, COMPOUND_STRING(", "));
            p = Add(p, gTypesInfo[weak[k]].name);
            p = Add(p, COMPOUND_STRING("-"));
        }
        p = Add(p, COMPOUND_STRING("type attacks."));
        if (n >= 5)
            p = Add(p, COMPOUND_STRING("\pBecause it's weak against many types,\na Trainer has to plan for it."));
    }
    Say(text, AFTER_MENU);
    Free(text);
}

static void SayAbility(struct Pokemon *mon)
{
    u32 ability = GetMonAbility(mon);
    u8 *text;

    if (ability < ARRAY_COUNT(sXtAbility) && sXtAbility[ability][0] != EOS)
    {
        SayLine(sXtAbility[ability], AFTER_MENU);
        return;
    }
    text = Alloc(400);
    StringCopy(StringCopy(StringCopy(text, gAbilitiesInfo[ability].name), COMPOUND_STRING(", huh...\p")), gAbilitiesInfo[ability].description);
    Say(text, AFTER_MENU);
    Free(text);
}

// "This Pokémon evolves when you use a Fire Stone on it.", for each way there is
static u8 *EvolutionWay(u8 *p, const struct Evolution *e)
{
    const struct EvolutionParam *c = e->params;
    bool32 friendly = FALSE, time = FALSE;
    u32 item = ITEM_NONE, move = MOVE_NONE, moveType = TYPE_NONE, gender = 0xFF, place = FALSE, company = SPECIES_NONE, weather = FALSE, other = FALSE;

    for (; c != NULL && c->condition != CONDITIONS_END; c++)
    {
        switch (c->condition)
        {
        case IF_MIN_FRIENDSHIP:     friendly = TRUE;    break;
        case IF_TIME:
        case IF_NOT_TIME:           time = TRUE;        break;
        case IF_HOLD_ITEM:          item = c->arg1;     break;
        case IF_KNOWS_MOVE:         move = c->arg1;     break;
        case IF_KNOWS_MOVE_TYPE:    moveType = c->arg1; break;
        case IF_GENDER:             gender = c->arg1;   break;
        case IF_IN_MAP:
        case IF_IN_MAPSEC:          place = TRUE;       break;
        case IF_SPECIES_IN_PARTY:   company = c->arg1;  break;
        case IF_WEATHER:            weather = TRUE;     break;
        case IF_REGION:
        case IF_NOT_REGION:         break;
        default:                    other = TRUE;       break;
        }
    }
    if (gender != 0xFF)
        p = Add(p, gender == MON_MALE ? COMPOUND_STRING("If this Pokémon is ♂, it ") : COMPOUND_STRING("If this Pokémon is ♀, it "));
    else
        p = Add(p, COMPOUND_STRING("This Pokémon "));
    switch (e->method)
    {
    case EVO_ITEM:
        p = Add(p, COMPOUND_STRING("evolves when you use the "));
        p = Add(p, GetItemName(e->param));
        p = Add(p, COMPOUND_STRING(" on it"));
        break;
    case EVO_TRADE:
        p = Add(p, COMPOUND_STRING("evolves when you trade it"));
        break;
    case EVO_LEVEL:
    case EVO_LEVEL_BATTLE_ONLY:
        if (other)
            p = Add(p, COMPOUND_STRING("may evolve when it levels up"));
        else
            p = Add(p, COMPOUND_STRING("evolves when it levels up"));
        if (e->param > 1)
        {
            p = Add(p, COMPOUND_STRING(" to Lv. "));
            p = ConvertIntToDecimalStringN(p, e->param, STR_CONV_MODE_LEFT_ALIGN, 3);
        }
        break;
    default:
        p = Add(p, COMPOUND_STRING("evolves in a special way. I'm still looking into it myself"));
        break;
    }
    if (friendly)
        p = Add(p, COMPOUND_STRING(" with high friendship"));
    if (item)
    {
        p = Add(p, COMPOUND_STRING(" while it's holding the "));
        p = Add(p, GetItemName(item));
    }
    if (move)
    {
        p = Add(p, COMPOUND_STRING(" and knows "));
        p = Add(p, GetMoveName(move));
    }
    if (moveType)
    {
        p = Add(p, COMPOUND_STRING(" and knows a move of the "));
        p = Add(p, gTypesInfo[moveType].name);
        p = Add(p, COMPOUND_STRING(" type"));
    }
    if (company)
    {
        p = Add(p, COMPOUND_STRING(" with "));
        p = Add(p, GetSpeciesName(company));
        p = Add(p, COMPOUND_STRING(" in your party"));
    }
    if (place)
        p = Add(p, COMPOUND_STRING(" in a special place"));
    if (weather)
        p = Add(p, COMPOUND_STRING(" in certain weather"));
    p = Add(p, COMPOUND_STRING("."));
    if (time)
        p = Add(p, COMPOUND_STRING("\pIt may evolve depending on the time."));
    return p;
}

static void SayEvolution(struct Pokemon *mon)
{
    const struct Evolution *e;
    u8 *text, *p;
    u32 i, n = 0, species = GetMonData(mon, MON_DATA_SPECIES_OR_EGG);

    if (species == SPECIES_EGG)
    {
        SayLine(sXtEvolution[65], AFTER_MENU);
        return;
    }
    e = GetSpeciesEvolutions(species);
    p = text = Alloc(TEXT_SIZE);
    *p = EOS;
    for (i = 0; e != NULL && e[i].method != EVOLUTIONS_END && p < text + TEXT_SIZE - 500; i++)
    {
        u32 k;
        bool32 same = FALSE;

        if (e[i].method == EVO_NONE || e[i].targetSpecies == SPECIES_NONE)
            continue;
        for (k = 0; k < i; k++)     // (a second way that would read the same)
            same |= e[k].method == e[i].method && e[k].param == e[i].param && e[k].params == e[i].params;
        if (same)
            continue;
        if (n++)
            *p++ = CHAR_PROMPT_CLEAR;
        p = EvolutionWay(p, &e[i]);
    }
    if (n == 0)
    {
        SayLine(sXtEvolution[0], AFTER_MENU);
    }
    else
    {
        if (n >= 4)
        {
            memmove(text + 60, text, p - text + 1);
            p = Add(text, COMPOUND_STRING("There are many ways to evolve\nthis Pokémon.\p"));
            memmove(p, text + 60, StringLength(text + 60) + 1);
        }
        Say(text, AFTER_MENU);
    }
    Free(text);
}

static void SayFriendship(struct Pokemon *mon, u32 slot)
{
    static const u8 sTiers[][2] = {{255, 37}, {200, 36}, {150, 35}, {100, 34}, {70, 33}, {1, 31}, {0, 32}};
    u32 i, v = GetMonData(mon, MON_DATA_FRIENDSHIP);

    MonName(slot, gStringVar2);
    for (i = 0; v < sTiers[i][0]; i++)
        ;
    SayLine(sXtContact[sTiers[i][1]], AFTER_MENU);
}

static void SayEffort(struct Pokemon *mon, u32 slot)
{
    u32 i, sum = 0, best = 0, n = 0, which[NUM_STATS], evs[NUM_STATS];
    u8 *text = Alloc(600), *p;
    bool32 hard;

    for (i = 0; i < NUM_STATS; i++)
    {
        evs[i] = GetMonData(mon, MON_DATA_HP_EV + i);
        sum += evs[i];
        best = max(best, evs[i]);
    }
    for (i = 0; i < NUM_STATS; i++)
        if (best && evs[i] == best)
            which[n++] = i;
    hard = sum >= MAX_TOTAL_EVS / 2;
    MonName(slot, gStringVar2);
    p = StringExpandPlaceholders(text, sXtContact[hard ? 40 : 39]);
    if (n == 1 || n == 2)
    {
        StringCopy(gStringVar1, sXtContact[43 + which[0]]);
        if (n == 2)
            StringCopy(gStringVar2, sXtContact[43 + which[1]]);
        StringExpandPlaceholders(p, sXtContact[(hard ? 41 : 49) + n - 1]);
    }
    Say(text, AFTER_MENU);
    Free(text);
}

static void SayPokedex(void)
{
    u32 caught = GetNationalPokedexCount(FLAG_GET_CAUGHT);

    ConvertIntToDecimalStringN(gStringVar1, GetNationalPokedexCount(FLAG_GET_SEEN), STR_CONV_MODE_LEFT_ALIGN, 4);
    ConvertIntToDecimalStringN(gStringVar2, caught, STR_CONV_MODE_LEFT_ALIGN, 4);
    SayLine(caught >= NATIONAL_DEX_COUNT ? COMPOUND_STRING("Let me have a look...\pYou've caught {STR_VAR_2} kinds of Pokémon!\pThat's every Pokémon we know of!\nCongratulations! I can't thank you enough!")
        : COMPOUND_STRING("Let me have a look...\pYou've seen {STR_VAR_1} kinds of Pokémon,\nand caught {STR_VAR_2} of them.\pThat's wonderful!\nKeep it up, OK?"), AFTER_MENU);
}

static u32 UnovaBadges(void)
{
    u32 i, n = 0;

    for (i = 0; i < 8; i++)
        n += PW_HasBadge(REGION_UNOVA, i) != 0;
    return n;
}

// Hugh's "Something up?": how his hunt for Team Plasma goes, by the later Unova's badges
static void SayHughsStory(void)
{
    static const u8 sAt[] = {81, 81, 83, 86, 120, 88, 125, 127, 101};
    u32 i, n = 0;

    for (i = 0; i < 8; i++)
        n += FlagGet(FLAG_UNOVA2_BADGE01_GET + i) != 0;
    SayLine(sXtContact[PW_IsRegionClear(REGION_UNOVA) && n == 8 ? 105 : sAt[n]], AFTER_MENU);
}

// the place Mom talks about, if the player is in one she knows: the text names it
static const u8 *MomsPlace(void)
{
    u8 name[40];
    u32 i, k, n;

    if (GetCurrentRegion() != REGION_UNOVA || !FlagGet(FLAG_PW_UNOVA_TIME_SKIP))    // (they are the later Unova's)
        return NULL;
    GetMapName(name, gMapHeader.regionMapSectionId, 0);
    n = StringLength(name);
    for (i = 4; i < ARRAY_COUNT(sXtMomPlace) && n >= 4; i++)
    {
        const u8 *p = sXtMomPlace[i];

        for (; *p != EOS && *p != CHAR_PROMPT_CLEAR; p++)
        {
            for (k = 0; k < n; k++)
            {
                u32 a = p[k], b = name[k];

                a = a == CHAR_NEWLINE ? CHAR_SPACE : a >= CHAR_a && a <= CHAR_z ? a - CHAR_a + CHAR_A : a;
                b = b >= CHAR_a && b <= CHAR_z ? b - CHAR_a + CHAR_A : b;
                if (a != b)
                    break;
            }
            if (k == n && !(p[k] >= CHAR_0 && p[k] <= CHAR_9))
                return sXtMomPlace[i];
        }
    }
    return NULL;
}

static void Answer(u32 what)
{
    const u8 *place;

    sXt->doing = what;
    switch (what)
    {
    case DO_TALK:
        if (sXt->who == XT_TALK_MOM && !(sTalked[XT_TALK_MOM] & 1) && (place = MomsPlace()) != NULL)
        {
            sTalked[XT_TALK_MOM]++;
            SayLine(place, AFTER_MENU);
            break;
        }
        SayLine(sXtContact[sTalks[sXt->who].talk + sTalked[sXt->who]++ % sTalks[sXt->who].talks], AFTER_MENU);
        break;
    case DO_STORY:
        SayHughsStory();
        break;
    case DO_POKEDEX:
        SayPokedex();
        break;
    case DO_EVOLUTION:
        OpenMons(13);
        break;
    case DO_TYPES:
        OpenMons(23);
        break;
    case DO_ABILITY:
        OpenMons(24);
        break;
    case DO_FRIENDSHIP:
        OpenMons(30);
        break;
    case DO_EFFORT:
        OpenMons(38);
        break;
    case DO_BYE:
        SayLine(sXtContact[sTalks[sXt->who].bye], AFTER_LEAVE);
        break;
    }
}

static void AnswerAbout(u32 slot)
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][slot];

    if (slot >= PARTY_SIZE)
    {
        OpenMenu();
        return;
    }
    if (sXt->doing != DO_EVOLUTION && GetMonData(mon, MON_DATA_IS_EGG))
    {
        PlaySE(SE_FAILURE);
        return;
    }
    switch (sXt->doing)
    {
    case DO_EVOLUTION:  SayEvolution(mon);              break;
    case DO_TYPES:      SayTypes(mon);                  break;
    case DO_ABILITY:    SayAbility(mon);                break;
    case DO_FRIENDSHIP: SayFriendship(mon, slot);       break;
    case DO_EFFORT:     SayEffort(mon, slot);           break;
    }
}

// The Xtransceiver's owner: their calls in order, then the later ones again (Black 2's own, but for those that need
// the two to have met; Curtis's and Yancy's are 78 lines apart)
static void StrangersCall(void)
{
    static const u8 sCurtis[] = {186, 188, 190, 192, 194, 196, 200, 201, 205, 206, 208, 209, 210, 211, 212, 213, 215, 217, 218, 219,
        223, 224, 226, 228, 229, 230, 232, 233, 234, 235, 236, 237, 238, 239, 241};
    static const u16 sYancy[] = {264, 266, 268, 270, 272, 274, 278, 279, 283, 284, 286, 287, 288, 289, 290, 291, 293, 295, 296, 297,
        301, 302, 304, 306, 307, 308, 310, 311, 312, 313, 314, 315, 316, 317, 319};
    u32 v = VarGet(VAR_PW_CALLS), n = CALLS_STRANGER(v) - 1;
    bool32 yancy = (v & CALLS_YANCY) != 0;
    u8 *text = Alloc(TEXT_SIZE), *p = text;

    if (n + 2 < 127)
        VarSet(VAR_PW_CALLS, v + 0x100);
    else
        VarSet(VAR_PW_CALLS, (v & ~0x7F00) | 0x1500);
    ConvertIntToDecimalStringN(gStringVar2, UnovaBadges(), STR_CONV_MODE_LEFT_ALIGN, 1);
    p = Add(p, yancy ? COMPOUND_STRING("YANCY: ") : COMPOUND_STRING("CURTIS: "));
    p = StringExpandPlaceholders(p, sXtContact[(yancy ? 255 : 177)]);
    StringExpandPlaceholders(p, sXtContact[yancy ? sYancy[n % ARRAY_COUNT(sYancy)] : sCurtis[n % ARRAY_COUNT(sCurtis)]]);
    Say(text, AFTER_LEAVE);
    Free(text);
}

// ---------------------------------------------------------------- the screen

static const struct BgTemplate sXtBgs[] =
{
    { .bg = 0, .charBaseIndex = 0, .mapBaseIndex = 31, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0 },
};

static const struct WindowTemplate sXtWindows[] =           // (only drawn in, never shown)
{
    { .bg = 0, .tilemapLeft = 0, .tilemapTop = 0, .width = 30, .height = 2, .paletteNum = 0, .baseBlock = 1 },
    DUMMY_WIN_TEMPLATE,
};

static void Task_BackOnMap(u8 taskId)
{
    if (gPaletteFade.active)
        return;
    PW_EndCall();
    DestroyTask(taskId);
}

static void FieldCB_AfterXtrans(void)
{
    LockPlayerFieldControls();
    FadeInFromBlack();
    CreateTask(Task_BackOnMap, 10);
}

static void CloseScreen(void)
{
    u32 i;

    gPwDirectPicture = NULL;
    for (i = 0; i < MAX_PANELS; i++)
        TRY_FREE_AND_SET_NULL(sXt->panels[i].front);
    FreeAllWindowBuffers();
    TRY_FREE_AND_SET_NULL(sXt);
    gFieldCallback = FieldCB_AfterXtrans;
    SetMainCallback2(CB2_ReturnToField);
}

static void Pick(u8 *cursor)
{
    u32 n = sXt->listCount;

    if (JOY_REPEAT(DPAD_UP))
        *cursor = (*cursor + n - 1) % n, PlaySE(SE_SELECT);
    else if (JOY_REPEAT(DPAD_DOWN))
        *cursor = (*cursor + 1) % n, PlaySE(SE_SELECT);
}

static void MainCB2_Xtrans(void)
{
    u32 n;

    sXt->frame++;
    switch (sXt->state)
    {
    case ST_FADE_IN:
        if (++sXt->fade >= FADE)
            sXt->state = ST_TALK;
        break;
    case ST_TALK:
        if (JOY_HELD(A_BUTTON | B_BUTTON) && sXt->wait == 0)
            n = 3;
        else
            n = sXt->frame & 1;
        if (sXt->wait)
            sXt->wait--;
        while (n--)
        {
            if (!Letter())
            {
                sXt->state = ST_PAGE_END;
                break;
            }
        }
        break;
    case ST_PAGE_END:
        if (!JOY_NEW(A_BUTTON | B_BUTTON))
            break;
        sXt->wait = 12;         // (held on from the last page, the key doesn't rush this one)
        PlaySE(SE_SELECT);
        sXt->state = ST_TALK;
        switch (sXt->key)
        {
        case KEY_PAGE:
            StartPage();
            break;
        case KEY_SCROLL:
            ScrollLine();
            break;
        case KEY_END:
            if (sXt->after == AFTER_MENU)
            {
                OpenMenu();
                break;
            }
            PlaySE(SE_POKENAV_HANG_UP);
            sXt->state = ST_LEAVE;
            break;
        }
        break;
    case ST_MENU:
        Pick(&sXt->cursor);
        if (JOY_NEW(A_BUTTON))
            PlaySE(SE_SELECT), Answer(sXt->listDo[sXt->cursor]);
        else if (JOY_NEW(B_BUTTON))
            PlaySE(SE_SELECT), Answer(DO_BYE);
        break;
    case ST_MONS:
        Pick(&sXt->monCursor);
        if (JOY_NEW(A_BUTTON))
            PlaySE(SE_SELECT), AnswerAbout(sXt->listDo[sXt->monCursor]);
        else if (JOY_NEW(B_BUTTON))
            PlaySE(SE_SELECT), OpenMenu();
        break;
    case ST_LEAVE:
        if (sXt->fade == 0)
        {
            CloseScreen();
            return;
        }
        sXt->fade--;
        break;
    }
    DrawScreen();
}

static void VBlankCB_Xtrans(void)
{
    LoadOam();
    TransferPlttBuffer();
}

static void CB2_OpenXtrans(void)
{
    u8 name[NAME_SIZE];

    SetVBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0);
    DmaFill16(3, 0, VRAM, VRAM_SIZE);
    DmaFill32(3, 0, OAM, OAM_SIZE);
    DmaFill16(3, 0, PLTT, PLTT_SIZE);
    ScanlineEffect_Stop();
    ResetTasks();
    ResetSpriteData();
    ResetPaletteFade();
    FreeAllSpritePalettes();
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sXtBgs, ARRAY_COUNT(sXtBgs));
    InitWindows(sXtWindows);
    DeactivateAllTextPrinters();
    sXt = AllocZeroed(sizeof(*sXt));
    if (sCallText != NULL)
    {
        const u8 *body = PW_CallBody(sCallText), *p;

        // everyone on the call is there from the start
        PW_CallSpeaker(body, name);
        AddCaller(name);
        for (p = body; *p != EOS; p++)
        {
            if (*p != CHAR_PROMPT_CLEAR)
                continue;
            PW_CallSpeaker(p + 1, name);
            if (name[0] != EOS)
                AddCaller(name);
        }
        Say(body, AFTER_LEAVE);
        TRY_FREE_AND_SET_NULL(sCallText);
    }
    else
    {
        sXt->who = sCallWith;
        StringCopy(gStringVar1, gSaveBlock2Ptr->playerName);
        if (sXt->who == XT_TALK_STRANGER)
        {
            AddCaller(VarGet(VAR_PW_CALLS) & CALLS_YANCY ? COMPOUND_STRING("YANCY") : COMPOUND_STRING("CURTIS"));
            StrangersCall();
        }
        else
        {
            AddCaller(sTalkNames[sXt->who]);
            SayLine(sXtContact[sTalks[sXt->who].hello], AFTER_MENU);
        }
    }
    AddPlayer();
    sXt->speaker = 0;
    sXt->state = ST_FADE_IN;
    DrawScreen();
    gPwDirectPicture = sPicture;
    EnableInterrupts(INTR_FLAG_VBLANK);
    SetVBlankCallback(VBlankCB_Xtrans);
    SetMainCallback2(MainCB2_Xtrans);
}

// ---------------------------------------------------------------- on the map: it rings, then the screen opens

#define tState data[0]
#define tTimer data[1]

static void Task_Ring(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        if (task->tTimer == 0 || task->tTimer == 45)
            PlaySE(SE_POKENAV_CALL);
        if (++task->tTimer < 80)
            break;
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        task->tState++;
        break;
    case 1:
        if (gPaletteFade.active)
            break;
        DestroyTask(taskId);
        CleanupOverworldWindowsAndTilemaps();
        SetMainCallback2(CB2_OpenXtrans);
        break;
    }
}

#undef tState
#undef tTimer

void PW_XtransCall(const u8 *text)
{
    sCallText = Alloc(StringLength(text) + 1);
    StringCopy(sCallText, text);
    CreateTask(Task_Ring, 80);
}

void PW_XtransTalk(u32 who)
{
    sCallWith = who;
    TRY_FREE_AND_SET_NULL(sCallText);
    CreateTask(Task_Ring, 80);
}

// Black 2's own calls, by the number its scripts give
const u8 *const *PW_B2CallLines(u32 call, u32 *count)
{
    static const struct { const u8 *const *lines; u8 count; } sCalls[] =
    {
        [1] = {sXtCall1, ARRAY_COUNT(sXtCall1)}, [2] = {sXtCall2, ARRAY_COUNT(sXtCall2)}, [3] = {sXtCall3, ARRAY_COUNT(sXtCall3)},
        [4] = {sXtCall4, ARRAY_COUNT(sXtCall4)}, [5] = {sXtCall5, ARRAY_COUNT(sXtCall5)}, [6] = {sXtCall6, ARRAY_COUNT(sXtCall6)},
        [7] = {sXtCall7, ARRAY_COUNT(sXtCall7)}, [8] = {sXtCall8, ARRAY_COUNT(sXtCall8)},
    };

    if (call >= ARRAY_COUNT(sCalls))
        call = 0;
    *count = sCalls[call].count;
    return sCalls[call].lines;
}
