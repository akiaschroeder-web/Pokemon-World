// Pokémon World: the World Championships' screens, as Black 2's World Tournament has them.
//
// The bracket is its overlay 320 (wbt_list_graphic.c): eight faces in frames, the pair that is up shown by two name
// plates sliding in, the loser turned grey and the winner's line growing towards the crown. Its picture, cells,
// animations, places and timing are the game's (tools/pokemon_world/bw/b2_worldscreen.py); only the sixteen plain
// columns beside the crown are left out, and the panel under it is one line high, for this screen's 240x160.
//
// The stadium's big screen (overlay 134) is drawn by src/bw_cmds_b.inc's B2Stadium*; the entrants' faces and names on it
// are made here.
#include "global.h"
#include "bg.h"
#include "bw_script.h"
#include "data.h"
#include "decompress.h"
#include "gpu_regs.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "pokemon.h"
#include "pw_worlds.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "window.h"
#include "constants/rgb.h"
#include "constants/songs.h"
#include "platform/web3d.h"

#include "data/pw_worlds_screen.h"

#define W_IN        256         // Black 2's picture
#define CUT_A       112         // the plain columns left out: 112-119, 136-143
#define CUT_B       136
#define CUT_W       8
#define TOP_ROW     2
#define PANEL_ROW   144         // ours: the panel, 16 rows
#define COL_TEXT    120         // the text's colours in the palette
#define COL_FACES   128         // sixteen each

enum { TEXT_WHITE = 1, TEXT_SHADOW, TEXT_PLAYER };
enum { OP_END, OP_SAY, OP_IN, OP_OUT, OP_OUT_NOW, OP_WIN, OP_WAIT, OP_PAGE, OP_FADE };
enum { SAY_TOURNAMENT, SAY_ENTRANTS, SAY_STARTS, SAY_NEXT, SAY_WHO, SAY_ROUND_1, SAY_ROUND_2, SAY_ROUND_3, SAY_RESULT };

#define RESULTS     25          // five each: lopsided, won well, close, great, from behind
#define PAGE_FRAMES 100
#define SLIDE       9           // frames for a name plate to slide in

struct Op { u8 op, a, b; };

static EWRAM_DATA struct
{
    struct PwWorldsBracket b;
    u8 *canvas;                 // 240x160 as 8bpp tiles
    u8 *faces;                  // eight, a palette number a pixel (0 see-through)
    u8 window;
    bool8 watch;
    bool8 dirty;
    struct Op ops[40];
    u8 op, count;
    u8 plates[2];               // the slots whose name plates are out (0xFF none)
    s8 slide;                   // 0 out .. SLIDE in
    s8 slideBy;
    u16 timer;
    u8 grey;                    // slots out of it
    u8 grown[3];                // per column, the slots' lines drawn (bits)
    u8 growColumn, growSlot;    // the line growing
    u16 growFrame;              // 0: none
    u16 frame;
    u32 said;                   // result lines used already (bits)
    u8 text[160];
    const u8 *page;
} *sScreen = NULL;

// ---------------------------------------------------------------- faces

static u32 Pixel4(const u8 *tiles, u32 tilesWide, u32 x, u32 y)
{
    u32 b = tiles[(y / 8 * tilesWide + x / 8) * 32 + y % 8 * 4 + x % 8 / 2];

    return x & 1 ? b >> 4 : b & 15;
}

// a Trainer's 32x32 face, a byte a pixel, and its colours: Black 2's, or their battle picture's head
static void GetFace(u32 pic, u8 *face, u16 *palette)
{
    u32 i, x, y, size, top, sum, n;
    u8 *image;
    s32 left;

    for (i = 0; i < ARRAY_COUNT(sFaceOf); i++)
    {
        if (sFaceOf[i][0] == pic)
        {
            for (y = 0; y < 32; y++)
                for (x = 0; x < 32; x++)
                    face[y * 32 + x] = Pixel4((const u8 *)sFaces + 512 * sFaceOf[i][1], 4, x, y);
            memcpy(palette, &sFacePalettes[16 * sFaceOf[i][1]], 32);
            return;
        }
    }
    size = IsTrainerFrontPicBig(pic) ? 96 : 64;
    image = AllocZeroed(size * size / 2 + 0x400);
    DecompressDataWithHeaderWram(GetTrainerFrontPicData(pic), image);
    for (top = 0; top < size - 32; top++)       // the first row with a few pixels: their hair
    {
        for (n = x = 0; x < size; x++)
            n += Pixel4(image, size / 8, x, top) != 0;
        if (n >= 3)
            break;
    }
    for (sum = n = 0, y = top; y < top + 14; y++)
        for (x = 0; x < size; x++)
            if (Pixel4(image, size / 8, x, y))
                sum += x, n++;
    left = n ? (s32)(sum / n) - 16 : 16;
    left = min(max(left, 0), (s32)size - 32);
    top = top > 1 ? top - 1 : 0;
    for (y = 0; y < 32; y++)
        for (x = 0; x < 32; x++)
            face[y * 32 + x] = Pixel4(image, size / 8, left + x, top + y);
    memcpy(palette, GetTrainerFrontPicPalette(pic), 32);
    Free(image);
}

// ---------------------------------------------------------------- the stadium's screen

static void ToTiles(const u8 *pixels, u32 w, u32 h, u8 *tiles)
{
    u32 x, y;

    memset(tiles, 0, w * h / 2);
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++)
            tiles[(y / 8 * (w / 8) + x / 8) * 32 + y % 8 * 4 + x % 8 / 2] |= pixels[y * w + x] << (x & 1) * 4;
}

void PW_WorldsStadiumFace(const char *texture, u32 pic)
{
    u8 *face = Alloc(1024 + 512);
    u16 palette[16];

    GetFace(pic, face, palette);
    ToTiles(face, 32, 32, face + 1024);
    Web3D_GimmickTexture(texture, 32, 32, face + 1024, palette, TRUE);
    Free(face);
}

// a name, its middle at x, on a 128x16 texture (Black 2 draws it with its own font the same way)
void PW_WorldsStadiumName(const char *texture, const u8 *name, u32 middle, bool32 winner)
{
    static const struct WindowTemplate sTemplate = {.bg = 0, .tilemapLeft = 0, .tilemapTop = 0, .width = 16, .height = 2, .paletteNum = 15, .baseBlock = 1};
    static const u16 sPalettes[2][16] = {{0, RGB_WHITE, RGB(8, 8, 10)}, {0, RGB(31, 10, 4), RGB(31, 27, 14)}};
    static const u8 sColours[3] = {0, 1, 2};
    u32 window = AddWindow(&sTemplate), font = GetFontIdToFit(name, FONT_NORMAL, 0, middle * 2), width;

    if (window == WINDOW_NONE)
        return;
    FillWindowPixelBuffer(window, 0);
    width = GetStringWidth(font, name, 0);
    AddTextPrinterParameterized4(window, font, middle > width / 2 ? middle - width / 2 : 0, 1, 0, 0, sColours, TEXT_SKIP_DRAW, name);
    Web3D_GimmickTexture(texture, 128, 16, gWindows[window].tileData, sPalettes[winner], TRUE);
    RemoveWindow(window);
}

// ---------------------------------------------------------------- drawing the bracket

static void Put(s32 x, s32 y, u32 colour)
{
    if (x < 0 || x >= W_IN || (x >= CUT_A && x < CUT_A + CUT_W) || (x >= CUT_B && x < CUT_B + CUT_W))
        return;
    x -= (x >= CUT_A + CUT_W) * CUT_W + (x >= CUT_B + CUT_W) * CUT_W;
    y -= TOP_ROW;
    if (y < 0 || y >= PANEL_ROW)
        return;
    sScreen->canvas[(y / 8 * 30 + x / 8) * 64 + y % 8 * 8 + x % 8] = colour;
}

static void PutCell(u32 cell, s32 x, s32 y, bool32 flipX, bool32 flipY)
{
    const u8 *src = &sScreenCells[sCells[cell].at];
    u32 i, j;

    for (j = 0; j < sCells[cell].h; j++)
    {
        for (i = 0; i < sCells[cell].w; i++)
        {
            s32 px = sCells[cell].x + (s32)i, py = sCells[cell].y + (s32)j;

            if (src[j * sCells[cell].w + i])
                Put(x + (flipX ? -px - 1 : px), y + (flipY ? -py - 1 : py), src[j * sCells[cell].w + i]);
        }
    }
}

// text into the picture: wide 0: from x, else its middle of that width
static void PutText(const u8 *text, u32 font, s32 x, s32 y, u32 room, u32 colour, bool32 panel)
{
    u8 colours[3] = {0, colour, TEXT_SHADOW};
    const u8 *tiles = gWindows[sScreen->window].tileData;
    s32 i, j;

    font = GetFontIdToFit(text, font, 0, room);
    FillWindowPixelBuffer(sScreen->window, 0);
    AddTextPrinterParameterized4(sScreen->window, font, 0, 0, 0, 0, colours, TEXT_SKIP_DRAW, text);
    for (j = 0; j < 16; j++)
    {
        for (i = 0; i < room; i++)
        {
            u32 v = Pixel4(tiles, 30, i, j);

            if (v == 0)
                continue;
            if (panel)
                sScreen->canvas[((y + j) / 8 * 30 + (x + i) / 8) * 64 + (y + j) % 8 * 8 + (x + i) % 8] = COL_TEXT + v;
            else
                Put(x + i, y + j, COL_TEXT + v);
        }
    }
}

static const s16 sFrameAt[8][2] = {{0, 3}, {0, 39}, {0, 75}, {0, 111}, {224, 3}, {224, 39}, {224, 75}, {224, 111}};

static void DrawFace(u32 slot)
{
    const u8 *face = sScreen->faces + slot * 1024;
    u32 x, y;

    for (y = 0; y < 32; y++)
        for (x = 0; x < 32; x++)
            if (face[y * 32 + x])
                Put(sFrameAt[slot][0] + x, sFrameAt[slot][1] + 1 + y, COL_FACES + slot * 16 + face[y * 32 + x]);
}

// 0x0219ee94: a winner's line, by column and place in it - where, flipped (bit 0 sideways, bit 1 upside down)
static void DrawLine(u32 column, u32 slot, u32 frame, bool32 growing)
{
    static const struct { s16 x, y; u8 flip; } sLines[2][8] =
    {
        {{74, 28, 0}, {74, 48, 2}, {74, 100, 0}, {74, 120, 2}, {182, 28, 1}, {182, 48, 3}, {182, 100, 1}, {182, 120, 3}},
        {{106, 56, 0}, {106, 92, 2}, {150, 56, 1}, {150, 92, 3}},
    };
    static const u8 sIdle[2][4] = {{35, 32, 33, 34}, {47, 48, 49, 50}};
    u32 cell;

    if (column > 1)
        return;
    slot >>= column;
    cell = growing ? min(frame / 3, column ? 10 : 21) + (column ? 36 : 10) : sIdle[column][frame / 4 % 4];
    PutCell(cell, sLines[column][slot].x, sLines[column][slot].y, sLines[column][slot].flip & 1, sLines[column][slot].flip >> 1);
}

static void DrawFrame(u32 slot)
{
    static const u8 sFlash[] = {0, 1, 0, 2, 2, 3, 3, 2, 2};     // (the winner's frame: sequences 12 and 15, two frames each)
    static const u8 sCell[2][4] = {{0, 1, 52, 53}, {5, 6, 54, 55}};
    u32 right = slot >= 4, cell = sCell[right][0];

    if (sScreen->grey & (1 << slot))
        cell = right ? 7 : 2;
    else if (sScreen->growFrame && sScreen->growSlot == slot)
        cell = sCell[right][sFlash[sScreen->growFrame / 2 % ARRAY_COUNT(sFlash)]];
    PutCell(cell, sFrameAt[slot][0], sFrameAt[slot][1], FALSE, FALSE);
}

static void DrawPlate(u32 slot)
{
    bool32 right = slot >= 4, player = sScreen->b.player == slot;
    s32 x = right ? 220 - 72 * sScreen->slide / SLIDE : -72 + 72 * sScreen->slide / SLIDE, y = 6 + 36 * (slot & 3);

    // (it slides in from its own side, under the face)
    if (sScreen->slide == 0)
        return;
    PutCell(right ? 8 + player : 3 + player, x, y, FALSE, FALSE);
    PutText(sScreen->b.names[slot], FONT_NORMAL, x + (right ? 8 : 40), y + 6, 62, TEXT_WHITE, FALSE);
}

static void DrawScreen(void)
{
    u32 x, y, i, c;

    for (y = 0; y < PANEL_ROW; y++)
        for (x = 0; x < W_IN; x++)
            Put(x, y + TOP_ROW, sScreenBg[(y + TOP_ROW) * W_IN + x]);
    for (y = PANEL_ROW; y < DISPLAY_HEIGHT; y++)
        for (x = 0; x < DISPLAY_WIDTH; x++)
            sScreen->canvas[(y / 8 * 30 + x / 8) * 64 + y % 8 * 8 + x % 8] = sScreenBg[(y - PANEL_ROW + 160) * W_IN + 8];
    for (c = 0; c < 3; c++)
        for (i = 0; i < 8; i++)
            if (sScreen->grown[c] & (1 << i))
                DrawLine(c, i, sScreen->frame, FALSE);
    if (sScreen->growFrame)
        DrawLine(sScreen->growColumn, sScreen->growSlot, sScreen->growFrame - 1, TRUE);
    for (i = 0; i < 8; i++)
        if (sScreen->b.names[i])
            DrawFrame(i);
    for (i = 0; i < 2; i++)
        if (sScreen->plates[i] != 0xFF)
            DrawPlate(sScreen->plates[i]);
    for (i = 0; i < 8; i++)
        if (sScreen->b.names[i])
            DrawFace(i);
    if (sScreen->page != NULL)
        PutText(sScreen->page, FONT_SMALL, 6, PANEL_ROW + 1, 230, TEXT_WHITE, TRUE);
    sScreen->dirty = TRUE;
}

static void Grey(u32 slot)      // each colour's (red + green + blue) / 3
{
    u32 i;

    sScreen->grey |= 1 << slot;
    for (i = 0; i < 16; i++)
    {
        u32 c = gPlttBufferUnfaded[COL_FACES + slot * 16 + i], v = ((c & 31) + (c >> 5 & 31) + (c >> 10 & 31)) / 3;

        gPlttBufferUnfaded[COL_FACES + slot * 16 + i] = RGB(v, v, v);
        if (!gPaletteFade.active)
            gPlttBufferFaded[COL_FACES + slot * 16 + i] = RGB(v, v, v);
    }
}

// ---------------------------------------------------------------- what happens on it

// a/0/0/2 file 406
static const u8 *const sResults[RESULTS] =
{
    COMPOUND_STRING("That was a lopsided battle!\nThe winner is {STR_VAR_1}!"),
    COMPOUND_STRING("It was a totally one-sided game!\n{STR_VAR_1} won the battle!"),
    COMPOUND_STRING("The opponent couldn’t do much at all.\nThe winner is {STR_VAR_1}!"),
    COMPOUND_STRING("{STR_VAR_1} was never in any danger.\nIt was an extremely easy victory!"),
    COMPOUND_STRING("An overwhelming victory for {STR_VAR_1}!"),
    COMPOUND_STRING("The winner of this thrilling game is {STR_VAR_1}!"),
    COMPOUND_STRING("What an intense battle!\nThe winner of this heated battle is {STR_VAR_1}!"),
    COMPOUND_STRING("Was {STR_VAR_1} slightly better than the opponent?\nCongratulations!"),
    COMPOUND_STRING("{STR_VAR_1} pulled away from the persistent\nopponent and won!"),
    COMPOUND_STRING("The one who won the breathtaking battle\nis {STR_VAR_1}!"),
    COMPOUND_STRING("What a clash of wills!\n{STR_VAR_1} has slightly surpassed the opponent!"),
    COMPOUND_STRING("The battle could have gone either way.\nBut the winner is {STR_VAR_1}!"),
    COMPOUND_STRING("They were evenly matched!\nThe one who moved a step ahead was {STR_VAR_1}!"),
    COMPOUND_STRING("It was a jaw-dropping seesaw match!\nThe winner is {STR_VAR_1}!"),
    COMPOUND_STRING("What a suspenseful match!\nThe winner is {STR_VAR_1}!"),
    COMPOUND_STRING("I’m so happy I got to see this battle!\nBig applause for {STR_VAR_1}!"),
    COMPOUND_STRING("{STR_VAR_1} won! Now we know how strong\nTrainers and Pokémon can become!"),
    COMPOUND_STRING("Is this the showdown at the summit?\n{STR_VAR_1}. Who is this person?!"),
    COMPOUND_STRING("What a tremendous battle!\nThe survivor is {STR_VAR_1}!"),
    COMPOUND_STRING("This battle will go down in history!\n{STR_VAR_1}’s name will be renowned!"),
    COMPOUND_STRING("What a come-from-behind victory!\n{STR_VAR_1} beat the opponent!"),
    COMPOUND_STRING("Give a big cheer to {STR_VAR_1}, who defied\nall predictions and seized the win!"),
    COMPOUND_STRING("{STR_VAR_1} turned the tide and won!\nWell done, {STR_VAR_1}!"),
    COMPOUND_STRING("The goddess of victory smiled at {STR_VAR_1}.\nIt was a glorious victory!"),
    COMPOUND_STRING("The tough Trainer, cool in a pinch but\nhot as fire, is none other than {STR_VAR_1}!"),
};

static const u8 *const sSays[] =
{
    [SAY_TOURNAMENT] = COMPOUND_STRING("The World Championships!\n{STR_VAR_3}"),
    [SAY_ENTRANTS]   = COMPOUND_STRING("These are the Pokémon Trainers\nwho entered this tournament!"),
    [SAY_STARTS]     = COMPOUND_STRING("{STR_VAR_3} starts now!"),
    [SAY_NEXT]       = COMPOUND_STRING("Let’s move on to the next battle!"),
    [SAY_WHO]        = COMPOUND_STRING("Which Trainer will win the World Championships?"),
    [SAY_ROUND_1]    = COMPOUND_STRING("The first round…\n{STR_VAR_1} vs. {STR_VAR_2}!"),
    [SAY_ROUND_2]    = COMPOUND_STRING("The second round…\n{STR_VAR_1} vs. {STR_VAR_2}!"),
    [SAY_ROUND_3]    = COMPOUND_STRING("The final round…\n{STR_VAR_1} vs. {STR_VAR_2}!"),
};

static void PlayB2Se(u32 id)
{
    u32 song = BwScript_Song(id);

    if (song)
        PlaySE(song);
}

static void Add(u32 op, u32 a, u32 b)
{
    if (sScreen->count < ARRAY_COUNT(sScreen->ops))
    {
        sScreen->ops[sScreen->count].op = op;
        sScreen->ops[sScreen->count].a = a;
        sScreen->ops[sScreen->count++].b = b;
    }
}

static u32 Opponent(u32 slot, u32 column)   // who a slot's winner met in a column
{
    u32 k = (slot >> column) ^ 1;

    return column == 0 ? k : sScreen->b.winners[column - 1][k];
}

// the order Black 2 shows things in (0x0219ec00)
static void Plan(void)
{
    const struct PwWorldsBracket *b = &sScreen->b;
    u32 i, k, column, foe;

    sScreen->count = sScreen->op = 0;
    if (b->shown < 3)           // the matches just played
    {
        for (i = 0; i < 4 >> b->shown; i++)
        {
            k = b->winners[b->shown][i];
            foe = Opponent(k, b->shown);
            Add(OP_IN, min(k, foe), max(k, foe));
            Add(OP_SAY, SAY_RESULT, k);
            Add(OP_OUT, 0, 0);
            Add(OP_WIN, k, foe);
            Add(OP_WAIT, 60, 0);
        }
        if (b->more)            // that was this bracket's final: the next one
            return;
    }
    column = b->decided;
    if (column == 0)
    {
        Add(OP_SAY, SAY_TOURNAMENT, 0);
        Add(OP_SAY, SAY_ENTRANTS, 0);
        Add(OP_SAY, SAY_STARTS, 0);
    }
    else
    {
        Add(OP_SAY, column == 2 ? SAY_WHO : SAY_NEXT, 0);
    }
    if (column < 3)
    {
        foe = Opponent(b->player, column);
        Add(OP_IN, min(b->player, foe), max(b->player, foe));
        Add(OP_SAY, SAY_ROUND_1 + column, 0);
        Add(OP_OUT, 0, 0);
    }
}

static void Say(u32 what, u32 slot)
{
    const struct PwWorldsBracket *b = &sScreen->b;
    u32 kind, k;

    if (what == SAY_RESULT)
    {
        StringCopy(gStringVar1, b->names[slot]);
        // how it went: the player's by the Pokémon they had left, the others' a guess that stays the same
        if (slot == b->player && b->left)
            kind = b->left >= 5 ? 0 : b->left >= 3 ? 1 : b->left == 2 ? 2 : 3;
        else
            kind = (b->seed >> (slot * 3 + b->shown * 5)) % 5;
        for (k = kind * 5 + (b->seed >> slot) % 5; sScreen->said & (1 << k); k = kind * 5 + (k + 1) % 5)
            if ((sScreen->said >> kind * 5 & 31) == 31)
                sScreen->said &= ~(31 << kind * 5);
        sScreen->said |= 1 << k;
        StringExpandPlaceholders(sScreen->text, sResults[k]);
    }
    else
    {
        if (sScreen->plates[0] != 0xFF)
        {
            StringCopy(gStringVar1, b->names[sScreen->plates[0]]);
            StringCopy(gStringVar2, b->names[sScreen->plates[1]]);
        }
        StringCopy(gStringVar3, b->title);
        // (a bracket that is the last one: the Championships' own final)
        StringExpandPlaceholders(sScreen->text, what == SAY_ROUND_3 && b->last ? COMPOUND_STRING("The World Championships’ final…\n{STR_VAR_1} vs. {STR_VAR_2}!") : sSays[what]);
    }
    sScreen->page = sScreen->text;
}

// the text's next page ('\n' ends one: the panel has one line). FALSE: that was all of it
static bool32 NextPage(void)
{
    const u8 *p = sScreen->page;

    while (*p != EOS)
        p++;
    if (p[1] != 0xFE)
        return FALSE;
    sScreen->page = p + 2;
    return TRUE;
}

static void SplitPages(void)    // '\n' -> EOS and a mark
{
    u8 *p = sScreen->text, *end = p + StringLength(p), *q;

    for (; *p != EOS; p++)
    {
        if (*p != CHAR_NEWLINE)
            continue;
        for (q = end + 1; q > p; q--)
            q[0] = q[-1];
        end++;
        p[0] = EOS;
        p[1] = 0xFE;
        p++;
    }
    end = sScreen->text + sizeof(sScreen->text);
    for (p = end - 1; *p != EOS && p > sScreen->text; p--)
        ;
}

static void StartOp(void)
{
    const struct Op *op = &sScreen->ops[sScreen->op];

    sScreen->timer = 0;
    switch (op->op)
    {
    case OP_SAY:
        memset(sScreen->text, 0, sizeof(sScreen->text));
        Say(op->a, op->b);
        SplitPages();
        break;
    case OP_IN:
        sScreen->plates[0] = op->a;
        sScreen->plates[1] = op->b;
        sScreen->slideBy = 1;
        PlayB2Se(0x834);
        break;
    case OP_OUT:
        sScreen->slideBy = -1;
        sScreen->page = NULL;
        PlayB2Se(0x836);
        break;
    case OP_WIN:
        Grey(op->b);
        sScreen->growColumn = sScreen->b.shown;
        sScreen->growSlot = op->a;
        sScreen->growFrame = 1;
        PlayB2Se(0x833);
        break;
    }
}

static bool32 RunOp(void)       // FALSE: this one is over
{
    const struct Op *op = &sScreen->ops[sScreen->op];

    sScreen->timer++;
    switch (op->op)
    {
    case OP_SAY:
        if (sScreen->timer < PAGE_FRAMES && !(sScreen->timer > 8 && JOY_NEW(A_BUTTON)))
            return TRUE;
        sScreen->timer = 0;
        return NextPage();
    case OP_IN:
    case OP_OUT:
        sScreen->slide += sScreen->slideBy;
        if (sScreen->slide > 0 && sScreen->slide < SLIDE)
            return TRUE;
        if (sScreen->slide <= 0)
            sScreen->slide = 0, sScreen->plates[0] = sScreen->plates[1] = 0xFF;
        return FALSE;
    case OP_WIN:
        if (++sScreen->growFrame <= (sScreen->growColumn == 1 ? 33 : 66))
            return TRUE;
        sScreen->grown[sScreen->growColumn] |= 1 << op->a;
        sScreen->growFrame = 0;
        return FALSE;
    case OP_WAIT:
        return sScreen->timer < op->a && !JOY_NEW(A_BUTTON);
    }
    return FALSE;
}

// everything already settled, drawn at once
static void Settle(void)
{
    const struct PwWorldsBracket *b = &sScreen->b;
    u32 c, i, upTo = sScreen->watch && b->shown < 3 ? b->shown : b->decided;

    for (c = 0; c < upTo; c++)
    {
        for (i = 0; i < 4 >> c; i++)
        {
            u32 k = b->winners[c][i];

            sScreen->grown[c] |= 1 << k;
            Grey(Opponent(k, c));
        }
    }
}

static void LoadBracket(void)
{
    u32 i;
    u16 palette[16];

    sScreen->grey = 0;
    memset(sScreen->grown, 0, sizeof(sScreen->grown));
    memset(sScreen->plates, 0xFF, sizeof(sScreen->plates));
    sScreen->slide = 0;
    sScreen->growFrame = 0;
    sScreen->page = NULL;
    for (i = 0; i < 8; i++)
    {
        GetFace(sScreen->b.pics[i], sScreen->faces + i * 1024, palette);
        LoadPalette(palette, COL_FACES + i * 16, 32);
    }
    Settle();
    if (sScreen->watch)
    {
        Plan();
        StartOp();
    }
    else
    {
        memset(sScreen->text, 0, sizeof(sScreen->text));
        StringCopy(sScreen->text, sScreen->b.title);
        sScreen->page = sScreen->text;
    }
}

// ---------------------------------------------------------------- the screen

static const struct BgTemplate sScreenBgs[] =
{
    { .bg = 0, .charBaseIndex = 0, .mapBaseIndex = 31, .screenSize = 0, .paletteMode = 1, .priority = 0, .baseTile = 0 },
};

static const struct WindowTemplate sScreenWindows[] =       // (only drawn in, never shown)
{
    { .bg = 0, .tilemapLeft = 0, .tilemapTop = 0, .width = 30, .height = 2, .paletteNum = 0, .baseBlock = 1 },
    DUMMY_WIN_TEMPLATE,
};

static void VBlankCB_Screen(void)
{
    if (sScreen != NULL && sScreen->dirty)
    {
        CpuFastCopy(sScreen->canvas, (void *)VRAM, DISPLAY_WIDTH * DISPLAY_HEIGHT);
        sScreen->dirty = FALSE;
    }
    LoadOam();
    TransferPlttBuffer();
}

static void MainCB2_Screen(void)
{
    RunTasks();
    UpdatePaletteFade();
}

static void Task_Screen(u8 taskId)
{
    s16 *state = &gTasks[taskId].data[0];

    sScreen->frame++;
    switch (*state)
    {
    case 0:
        if (!gPaletteFade.active)
            ++*state;
        break;
    case 1:
        if (!sScreen->watch)
        {
            if (JOY_NEW(A_BUTTON | B_BUTTON | START_BUTTON))
                PlaySE(SE_SELECT), *state = 2;
        }
        else if (JOY_NEW(B_BUTTON | START_BUTTON))      // skipped
        {
            *state = 2;
        }
        else if (!RunOp())
        {
            if (++sScreen->op >= sScreen->count)
                *state = 2;
            else
                StartOp();
        }
        break;
    case 2:
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        ++*state;
        break;
    case 3:
        if (gPaletteFade.active)
            break;
        if (sScreen->watch && sScreen->b.more)          // on to the next bracket
        {
            PW_WorldsGetBracket(&sScreen->b, TRUE);
            LoadBracket();
            DrawScreen();
            BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
            *state = 0;
            return;
        }
        SetVBlankCallback(NULL);
        FreeAllWindowBuffers();
        Free(sScreen->canvas);
        Free(sScreen->faces);
        TRY_FREE_AND_SET_NULL(sScreen);
        DestroyTask(taskId);
        SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
        return;
    }
    if (!(sScreen->frame & 1) || sScreen->slide % SLIDE || sScreen->growFrame)
        DrawScreen();
}

static EWRAM_DATA bool8 sWatch = FALSE;

static void CB2_OpenScreen(void)
{
    static const u16 sText[] = {0, RGB_WHITE, RGB(3, 3, 7), RGB(31, 24, 8)};
    u16 *map = (u16 *)BG_SCREEN_ADDR(31);
    u32 i;

    SetVBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0);
    SetGpuReg(REG_OFFSET_BG3CNT, 0);
    SetGpuReg(REG_OFFSET_BG2CNT, 0);
    SetGpuReg(REG_OFFSET_BG1CNT, 0);
    SetGpuReg(REG_OFFSET_BG0CNT, 0);
    DmaFill16(3, 0, VRAM, VRAM_SIZE);
    DmaFill32(3, 0, OAM, OAM_SIZE);
    DmaFill16(3, 0, PLTT, PLTT_SIZE);
    ScanlineEffect_Stop();
    ResetTasks();
    ResetSpriteData();
    ResetPaletteFade();
    FreeAllSpritePalettes();
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sScreenBgs, ARRAY_COUNT(sScreenBgs));
    ChangeBgX(0, 0, BG_COORD_SET);
    ChangeBgY(0, 0, BG_COORD_SET);
    InitWindows(sScreenWindows);
    DeactivateAllTextPrinters();
    sScreen = AllocZeroed(sizeof(*sScreen));
    sScreen->canvas = AllocZeroed(DISPLAY_WIDTH * DISPLAY_HEIGHT);
    sScreen->faces = Alloc(8 * 1024);
    sScreen->watch = sWatch;
    for (i = 0; i < 600; i++)
        map[i / 30 * 32 + i % 30] = i;
    LoadPalette(sScreenPalette, 0, SCREEN_COLOURS * 2);
    LoadPalette(sText, COL_TEXT, sizeof(sText));
    PW_WorldsGetBracket(&sScreen->b, FALSE);
    if (!sScreen->watch && sScreen->b.more)
        PW_WorldsGetBracket(&sScreen->b, TRUE);
    LoadBracket();
    DrawScreen();
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    ShowBg(0);
    BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    EnableInterrupts(INTR_FLAG_VBLANK);
    SetVBlankCallback(VBlankCB_Screen);
    SetMainCallback2(MainCB2_Screen);
    CreateTask(Task_Screen, 0);
}

// (the script has faded the screen out, and waits) watch: what has happened since, as it's shown; else as it stands
void PW_WorldsOpenScreen(bool32 watch)
{
    sWatch = watch;
    CleanupOverworldWindowsAndTilemaps();
    SetMainCallback2(CB2_OpenScreen);
}
