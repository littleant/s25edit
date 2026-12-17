// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "Point.h"
#include "Rect.h"
#include "SdlSurface.h"
#include "gameData/DescIdx.h"
#include <libsiedler2/ArchivItem_Map_Header.h>
#include <SDL.h>
#include <array>
#include <string>
#include <vector>

// structure for display, cause SDL_Rect's datatypes are too small
using DisplayRectangle = RectBase<Sint32>;
using Point16 = Point<Sint16>;
using Point32 = Point<Sint32>;
using Extent16 = Point<Uint16>;

constexpr int positiveModulo(int value, int divisor)
{
    // C++ % can be negative for negative inputs; this always returns [0, divisor-1]
    return ((value % divisor) + divisor) % divisor;
}

/// Division rounding towards negative infinity (for positive divisors)
constexpr int floorDiv(int value, int divisor)
{
    return (value - positiveModulo(value, divisor)) / divisor;
}

struct TerrainDesc;

// define the mode to compile (if all is uncommented, the game will compile in normal mode
// in admin mode, there are some key combos to open debugger, resource viewer and so on
// #define _ADMINMODE

// callback parameters
enum
{
    // NOTE: we don't have a global WINDOW_QUIT_MESSAGE, cause if there were more than one window created by a callback
    // function
    //      we wouldn't know which window was closed by the user. so we need a specified quit-message for each window.

    // first call of a callback function
    INITIALIZING_CALL = -1,
    // a callback that is registered at the gameloop will be called from the gameloop with this value
    CALL_FROM_GAMELOOP = -2,
    // if user goes to main menu, all menubar callbacks will be called with MAP_QUIT
    MAP_QUIT = -3,
    // parameter for closing the debugger window
    DEBUGGER_QUIT = -4,
    // this will happen every time the user clicks anywhere on the window
    WINDOW_CLICKED_CALL = -5,
    // this window quit message is ONLY usable to call a callback function explicit with this value
    WINDOW_QUIT_MESSAGE = -6,
    // this will happen every time the window is resized
    WINDOW_RESIZED_CALL = -7
};

// Structure for Bobtype 5 (Palette)
struct bobPAL
{
    std::array<SDL_Color, 256> colors;
};

// Datatypes for the Map
// vector structure
struct vector
{
    float x, y, z;
};
struct IntVector
{
    Sint32 x, y, z;
};

/// Range of the vertex heights and the height of flat ground
constexpr Uint8 MIN_VERTEX_HEIGHT = 0x00;
constexpr Uint8 GROUND_VERTEX_HEIGHT = 0x0A;
constexpr Uint8 MAX_VERTEX_HEIGHT = 0x3C;
// point structure
struct MapNode
{
    Uint16 VertexX; /* number of the vertex on x-axis */
    Uint16 VertexY; /* number of the vertex on y-axis */
    Sint32 x;
    Sint32 y; /* calculated with section 1 */
    int z;    /* calculated with section 1 */
    Uint8 h;  /* section 1 */
    Sint32 i; /* calculated light values for new shading by SGE (a 16 bit integer shifted left 16 times --> fixed point
                 math for speed) */
    vector flatVector;
    vector normVector;
    Uint8 rsuTexture; /* section 2 */
    Uint8 usdTexture; /* section 3 */
    Uint8 road;       /* section 4 */
    Uint8 objectType; /* section 5 */
    Uint8 objectInfo; /* section 6 */
    Uint8 animal;     /* section 7 */
    Uint8 unknown1;   /* section 8 */
    Uint8 build;      /* building help of the game. Not stored in map files, they contain other values */
    Uint8 unknown2;   /* section 10 */
    Uint8 unknown3;   /* section 11 */
    Uint8 resource;   /* section 12 */
    Uint8 shading;    /* section 13 */

    /// Returns whether this node has an animal. A few maps contain higher values, which are meaningless leftovers.
    bool hasAnimal() const { return animal >= 0x01 && animal <= 0x06; }

    operator IntVector() const
    {
        IntVector result;
        result.x = x;
        result.y = y;
        result.z = z;
        return result;
    }
};
// map types
enum MapType
{
    MAP_GREENLAND = 0x00,
    MAP_WASTELAND = 0x01,
    MAP_WINTERLAND = 0x02
};
// map strutcture
struct bobMAP
{
    /// Header of the map file. The landscape, the size and the players are only updated when saving
    libsiedler2::ArchivItem_Map_Header header;
    Uint16 height;
    Sint32 height_pixel;
    Uint16 width;
    Sint32 width_pixel;
    MapType type;
    std::vector<MapNode> vertex;
    MapNode& getVertex(unsigned x, unsigned y) { return vertex[y * width + x]; }
    MapNode& getVertex(Point32 pos) { return vertex[pos.y * width + pos.x]; }
    const MapNode& getVertex(unsigned x, unsigned y) const { return vertex[y * width + x]; }
    const MapNode& getVertex(Point32 pos) const { return vertex[pos.y * width + pos.x]; }
    std::vector<DescIdx<TerrainDesc>> s2IdToTerrain;
    // Initializes or updates the vertex indices and coordinates
    void initVertexCoords();
    /// Updates x,y,z positions (e.g. after height change)
    void updateVertexCoords();
    /// Returns the position closest to `ref` that shows the same point of the repeated map as `pos`.
    Point32 nearestCopy(Point32 pos, Point32 ref) const;
};
// structure to save vertex coordinates
struct cursorPoint : public Point32
{
    bool active;
    bool fill_rsu;
    bool fill_usd;
};

// IMPORTANT: for enumerating the contents of loaded files put the constants in the right order here.
//           if the order of file loading changes, so change the constants in the same way!
//           (these are the array-indices for an array of BobtypeBMP-Structures)

// enumeration for BobtypePAL (palettes)
enum
{
    RESOURCE_PALETTE = 0,
    IO_PALETTE
};

// font alignment (after all used by CFont and other objects using CFont)
enum class FontAlign
{
    Left = 0,
    Middle,
    Right
};

enum class FontColor
{
    Blue,
    Red,
    Orange,
    Green,
    MintGreen,
    Yellow,
    BrightRed,
};

/// Font sizes with the same numbers as in the file with the fonts
enum class FontSize
{
    Small,
    Medium,
    Large
};

// First color number of each player color in the palette
enum
{
    PLAYER_BLUE = 0x80,
    PLAYER_RED = 0x88,
    PLAYER_ORANGE = 0x04,
    PLAYER_GREEN = 0x85,
    PLAYER_MINTGREEN = 0x94,
    PLAYER_YELLOW = 0x01,
    PLAYER_RED_BRIGHT = 0x10
};

/// Files of the original game that contain pictures
enum PictureFile : int
{
    // 0 is no file
    FILE_SETUP997 = 1,
    FILE_SETUP010,
    FILE_SETUP011,
    FILE_SETUP013,
    FILE_EDITRES,
    FILE_EDITIO,
    FILE_EDITBOB,
    FILE_TEX5,
    FILE_TEX6,
    FILE_TEX7,
    FILE_MIS0BOBS,
    FILE_MIS1BOBS,
    FILE_MIS2BOBS,
    FILE_MIS3BOBS,
    FILE_MIS4BOBS,
    FILE_MIS5BOBS,
    // MAP00, MAP01 or MAP02, depending on the landscape of the map
    FILE_MAP,
    NUM_PICTURE_FILES
};
constexpr int MAX_PICTURES_PER_FILE = 10000;

/// Address of a picture by its file and its number in the file (as in RTTR)
constexpr int makePicture(PictureFile file, int number)
{
    return file * MAX_PICTURES_PER_FILE + number;
}

/// Pictures
enum
{
    SPLASHSCREEN_LOADING_S2SCREEN = makePicture(FILE_SETUP997, 0),
    SPLASHSCREEN_MAINMENU = makePicture(FILE_SETUP010, 0),
    SPLASHSCREEN_SUBMENU1 = makePicture(FILE_SETUP011, 0),
    SPLASHSCREEN_SUBMENU3 = makePicture(FILE_SETUP013, 0),

    MAINFRAME_640_480 = makePicture(FILE_EDITRES, 4),
    SPLITFRAME_LEFT_640_480,
    SPLITFRAME_RIGHT_640_480,
    MAINFRAME_800_600,
    SPLITFRAME_LEFT_800_600,
    SPLITFRAME_RIGHT_800_600,
    MAINFRAME_1024_768,
    SPLITFRAME_LEFT_1024_768,
    SPLITFRAME_RIGHT_1024_768,
    MAINFRAME_LEFT_1280_1024,
    MAINFRAME_RIGHT_1280_1024,
    SPLITFRAME_LEFT_1280_1024,
    SPLITFRAME_RIGHT_1280_1024,
    STATUE_UP_LEFT,
    STATUE_UP_RIGHT,
    STATUE_DOWN_LEFT,
    STATUE_DOWN_RIGHT,
    SPLITFRAME_ADDITIONAL_LEFT_640_480,
    SPLITFRAME_ADDITIONAL_RIGHT_640_480,
    SPLITFRAME_ADDITIONAL_LEFT_800_600,
    SPLITFRAME_ADDITIONAL_RIGHT_800_600,
    SPLITFRAME_ADDITIONAL_LEFT_1024_768,
    SPLITFRAME_ADDITIONAL_RIGHT_1024_768,
    SPLITFRAME_ADDITIONAL_LEFT_1280_1024,
    SPLITFRAME_ADDITIONAL_RIGHT_1280_1024,
    MENUBAR,
    CURSOR,
    CURSOR_CLICKED,
    CROSS,
    MOON,
    CIRCLE_HIGH_GREY,
    CIRCLE_FLAT_GREY,
    WINDOW_LEFT_UPPER_CORNER,
    WINDOW_RIGHT_UPPER_CORNER,
    WINDOW_LEFT_FRAME,
    WINDOW_RIGHT_FRAME,
    WINDOW_LOWER_FRAME,
    WINDOW_BACKGROUND,
    WINDOW_UPPER_FRAME,
    WINDOW_UPPER_FRAME_MARKED,
    WINDOW_UPPER_FRAME_CLICKED,
    WINDOW_CORNER_RECTANGLE,
    WINDOW_BUTTON_RESIZE,
    WINDOW_BUTTON_CLOSE,
    WINDOW_BUTTON_MINIMIZE,
    WINDOW_CORNER_RECTANGLE_2, // unknown function
    WINDOW_BUTTON_RESIZE_CLICKED,
    WINDOW_BUTTON_CLOSE_CLICKED,
    WINDOW_BUTTON_MINIMIZE_CLICKED,
    WINDOW_CORNER_RECTANGLE_3, // unknown function
    WINDOW_BUTTON_RESIZE_MARKED,
    WINDOW_BUTTON_CLOSE_MARKED,
    WINDOW_BUTTON_MINIMIZE_MARKED,

    BUTTON_GREY_BRIGHT = makePicture(FILE_EDITIO, 0),
    BUTTON_GREY_DARK,
    BUTTON_RED1_BRIGHT,
    BUTTON_RED1_DARK,
    BUTTON_GREEN1_BRIGHT,
    BUTTON_GREEN1_DARK,
    BUTTON_GREEN2_BRIGHT,
    BUTTON_GREEN2_DARK,
    BUTTON_RED2_BRIGHT,
    BUTTON_RED2_DARK,
    BUTTON_STONE_BRIGHT,
    BUTTON_STONE_DARK,
    BUTTON_GREY_BACKGROUND,
    BUTTON_RED1_BACKGROUND,
    BUTTON_GREEN1_BACKGROUND,
    BUTTON_GREEN2_BACKGROUND,
    BUTTON_RED2_BACKGROUND,
    BUTTON_STONE_BACKGROUND,
    MENUBAR_BUILDHELP,
    PICTURE_SHOW_POLITICAL_EDGES,
    CIRCLE_BANG,
    MENUBAR_BUGKILL,
    PICTURE_SMALL_ARROW_UP,
    PICTURE_SMALL_ARROW_DOWN,
    PICTURE_SMALL_CIRCLE,
    PICTURE_TROWEL,
    MENUBAR_COMPUTER,
    MENUBAR_LOUPE,
    PICTURE_SMALL_TICK,
    PICTURE_SMALL_CROSS,
    MENUBAR_MINIMAP,
    PICTURE_SMALL_ARROW_LEFT,
    PICTURE_SMALL_ARROW_RIGHT,
    PICTURE_LETTER_I,
    PICTURE_GREENLAND_TEXTURE_SNOW,
    PICTURE_GREENLAND_TEXTURE_STEPPE,
    PICTURE_GREENLAND_TEXTURE_SWAMP,
    PICTURE_GREENLAND_TEXTURE_FLOWER,
    PICTURE_GREENLAND_TEXTURE_MINING1,
    PICTURE_GREENLAND_TEXTURE_MINING2,
    PICTURE_GREENLAND_TEXTURE_MINING3,
    PICTURE_GREENLAND_TEXTURE_MINING4,
    PICTURE_GREENLAND_TEXTURE_STEPPE_MEADOW1,
    PICTURE_GREENLAND_TEXTURE_MEADOW1,
    PICTURE_GREENLAND_TEXTURE_MEADOW2,
    PICTURE_GREENLAND_TEXTURE_MEADOW3,
    PICTURE_GREENLAND_TEXTURE_STEPPE_MEADOW2,
    PICTURE_GREENLAND_TEXTURE_MINING_MEADOW,
    PICTURE_GREENLAND_TEXTURE_WATER,
    PICTURE_GREENLAND_TEXTURE_LAVA,
    PICTURE_GREENLAND_TEXTURE_MEADOW_MIXED,
    PICTURE_WASTELAND_TEXTURE_SNOW,
    PICTURE_WASTELAND_TEXTURE_STEPPE,
    PICTURE_WASTELAND_TEXTURE_SWAMP,
    PICTURE_WASTELAND_TEXTURE_FLOWER,
    PICTURE_WASTELAND_TEXTURE_MINING1,
    PICTURE_WASTELAND_TEXTURE_MINING2,
    PICTURE_WASTELAND_TEXTURE_MINING3,
    PICTURE_WASTELAND_TEXTURE_MINING4,
    PICTURE_WASTELAND_TEXTURE_STEPPE_MEADOW1,
    PICTURE_WASTELAND_TEXTURE_MEADOW1,
    PICTURE_WASTELAND_TEXTURE_MEADOW2,
    PICTURE_WASTELAND_TEXTURE_MEADOW3,
    PICTURE_WASTELAND_TEXTURE_STEPPE_MEADOW2,
    PICTURE_WASTELAND_TEXTURE_MINING_MEADOW,
    PICTURE_WASTELAND_TEXTURE_WATER,
    PICTURE_WASTELAND_TEXTURE_LAVA,
    PICTURE_WINTERLAND_TEXTURE_SNOW,
    PICTURE_WINTERLAND_TEXTURE_STEPPE,
    PICTURE_WINTERLAND_TEXTURE_SWAMP,
    PICTURE_WINTERLAND_TEXTURE_FLOWER,
    PICTURE_WINTERLAND_TEXTURE_MINING1,
    PICTURE_WINTERLAND_TEXTURE_MINING2,
    PICTURE_WINTERLAND_TEXTURE_MINING3,
    PICTURE_WINTERLAND_TEXTURE_MINING4,
    PICTURE_WINTERLAND_TEXTURE_STEPPE_MEADOW1,
    PICTURE_WINTERLAND_TEXTURE_MEADOW1,
    PICTURE_WINTERLAND_TEXTURE_MEADOW2,
    PICTURE_WINTERLAND_TEXTURE_MEADOW3,
    PICTURE_WINTERLAND_TEXTURE_STEPPE_MEADOW2,
    PICTURE_WINTERLAND_TEXTURE_MINING_MEADOW,
    PICTURE_WINTERLAND_TEXTURE_WATER,
    PICTURE_WINTERLAND_TEXTURE_LAVA,
    PICTURE_WINTERLAND_TEXTURE_MEADOW_MIXED,
    PICTURE_TREE_CYPRESS,
    PICTURE_TREE_PINE,
    PICTURE_TREE_PALM2,
    PICTURE_TREE_PINEAPPLE,
    PICTURE_TREE_FIR,
    PICTURE_TREE_OAK,
    PICTURE_TREE_BIRCH,
    PICTURE_TREE_CHERRY,
    PICTURE_TREE_PALM1,
    PICTURE_TREE_FLAPHAT,
    PICTURE_TREE_SPIDER,
    PICTURE_TREE_WOOD_MIXED,
    PICTURE_TREE_PALM_MIXED,
    PICTURE_SQUARE_CIRCLE1,
    PICTURE_SQUARE_CIRCLE2,
    PICTURE_SQUARE_CIRCLE3,
    PICTURE_SQUARE_CIRCLE4,
    PICTURE_RESOURCE_GOLD,
    PICTURE_RESOURCE_ORE,
    PICTURE_RESOURCE_COAL,
    PICTURE_RESOURCE_GRANITE,
    MENUBAR_TREE = makePicture(FILE_EDITIO, 113),
    MENUBAR_RESOURCE,
    MENUBAR_TEXTURE,
    MENUBAR_HEIGHT,
    MENUBAR_PLAYER,
    MENUBAR_LANDSCAPE,
    MENUBAR_ANIMAL,
    MENUBAR_NEWWORLD,
    PICTURE_EYE_CROSS,
    MENUBAR_COMPUTER_DOUBLE_ENTRY,
    PICTURE_LANDSCAPE_GRANITE = makePicture(FILE_EDITIO, 126),
    PICTURE_LANDSCAPE_TREE_DEAD,
    PICTURE_LANDSCAPE_STONE,
    PICTURE_LANDSCAPE_CACTUS,
    PICTURE_LANDSCAPE_PEBBLE,
    PICTURE_LANDSCAPE_BUSH,
    PICTURE_LANDSCAPE_SHRUB,
    PICTURE_LANDSCAPE_BONE,
    PICTURE_LANDSCAPE_MUSHROOM,
    PICTURE_LANDSCAPE_STALAGMITE,
    PICTURE_LANDSCAPE_GRANITE_WINTER,
    PICTURE_LANDSCAPE_TREE_DEAD_WINTER,
    PICTURE_LANDSCAPE_STONE_WINTER,
    PICTURE_LANDSCAPE_PEBBLE_WINTER,
    PICTURE_LANDSCAPE_BONE_WINTER,
    PICTURE_LANDSCAPE_MUSHROOM_WINTER,
    PICTURE_ANIMAL_BEAR,
    PICTURE_ANIMAL_RABBIT,
    PICTURE_ANIMAL_FOX,
    PICTURE_ANIMAL_STAG,
    PICTURE_ANIMAL_ROE,
    PICTURE_ANIMAL_DUCK,
    PICTURE_ANIMAL_SHEEP,

    CURSOR_SYMBOL_SCISSORS = makePicture(FILE_EDITBOB, 1),
    CURSOR_SYMBOL_TREE,
    CURSOR_SYMBOL_ARROW_UP,
    CURSOR_SYMBOL_ARROW_DOWN,
    CURSOR_SYMBOL_TEXTURE,
    CURSOR_SYMBOL_LANDSCAPE,
    CURSOR_SYMBOL_FLAG,
    CURSOR_SYMBOL_PICKAXE_MINUS,
    CURSOR_SYMBOL_PICKAXE_PLUS,
    CURSOR_SYMBOL_ANIMAL,
    FLAG_BLUE_DARK,
    FLAG_YELLOW,
    FLAG_RED,
    FLAG_BLUE_BRIGHT,
    FLAG_GREEN_DARK,
    FLAG_GREEN_BRIGHT,
    FLAG_ORANGE,
    PICTURE_SMALL_BEAR,
    PICTURE_SMALL_RABBIT,
    PICTURE_SMALL_FOX,
    PICTURE_SMALL_STAG,
    PICTURE_SMALL_DEER,
    PICTURE_SMALL_DUCK,
    PICTURE_SMALL_SHEEP,

    TILESET_GREENLAND_8BPP = makePicture(FILE_TEX5, 0),
    TILESET_GREENLAND_32BPP,

    TILESET_WASTELAND_8BPP = makePicture(FILE_TEX6, 0),
    TILESET_WASTELAND_32BPP,

    TILESET_WINTERLAND_8BPP = makePicture(FILE_TEX7, 0),
    TILESET_WINTERLAND_32BPP,

    MIS0BOBS_SHIP = makePicture(FILE_MIS0BOBS, 0),
    MIS0BOBS_TENT = makePicture(FILE_MIS0BOBS, 6),

    MIS1BOBS_STONE1 = makePicture(FILE_MIS1BOBS, 0),
    MIS1BOBS_STONE2 = makePicture(FILE_MIS1BOBS, 2),
    MIS1BOBS_STONE3 = makePicture(FILE_MIS1BOBS, 4),
    MIS1BOBS_STONE4 = makePicture(FILE_MIS1BOBS, 6),
    MIS1BOBS_STONE5 = makePicture(FILE_MIS1BOBS, 8),
    MIS1BOBS_STONE6 = makePicture(FILE_MIS1BOBS, 10),
    MIS1BOBS_STONE7 = makePicture(FILE_MIS1BOBS, 12),
    MIS1BOBS_TREE1 = makePicture(FILE_MIS1BOBS, 20),
    MIS1BOBS_TREE2 = makePicture(FILE_MIS1BOBS, 22),
    MIS1BOBS_SKELETON = makePicture(FILE_MIS1BOBS, 30),

    MIS2BOBS_TENT = makePicture(FILE_MIS2BOBS, 0),
    MIS2BOBS_GUARDHOUSE = makePicture(FILE_MIS2BOBS, 2),
    MIS2BOBS_GUARDTOWER = makePicture(FILE_MIS2BOBS, 4),
    MIS2BOBS_FORTRESS = makePicture(FILE_MIS2BOBS, 6),
    MIS2BOBS_PUPPY = makePicture(FILE_MIS2BOBS, 8),

    MIS3BOBS_VIKING = makePicture(FILE_MIS3BOBS, 0),

    MIS4BOBS_SCROLLS = makePicture(FILE_MIS4BOBS, 0),

    MIS5BOBS_SKELETON1 = makePicture(FILE_MIS5BOBS, 0),
    MIS5BOBS_SKELETON2 = makePicture(FILE_MIS5BOBS, 2),
    MIS5BOBS_CAVE = makePicture(FILE_MIS5BOBS, 4),
    MIS5BOBS_VIKING = makePicture(FILE_MIS5BOBS, 6),

    MAPPIC_ARROWCROSS_YELLOW = makePicture(FILE_MAP, 20),
    MAPPIC_CIRCLE_YELLOW,
    MAPPIC_ARROWCROSS_RED,
    MAPPIC_ARROWCROSS_ORANGE,
    MAPPIC_ARROWCROSS_RED_FLAG = makePicture(FILE_MAP, 40),
    MAPPIC_ARROWCROSS_RED_MINE,
    MAPPIC_ARROWCROSS_RED_HOUSE_SMALL,
    MAPPIC_ARROWCROSS_RED_HOUSE_MIDDLE,
    MAPPIC_ARROWCROSS_RED_HOUSE_BIG,
    MAPPIC_ARROWCROSS_RED_HOUSE_HARBOUR,
    MAPPIC_PAPER_RED_CROSS,
    MAPPIC_FLAG = makePicture(FILE_MAP, 50),
    MAPPIC_HOUSE_SMALL,
    MAPPIC_HOUSE_MIDDLE,
    MAPPIC_HOUSE_BIG,
    MAPPIC_MINE,
    MAPPIC_HOUSE_HARBOUR,
    MAPPIC_TREE_PINE = makePicture(FILE_MAP, 200),
    MAPPIC_TREE_BIRCH = makePicture(FILE_MAP, 215),
    MAPPIC_TREE_OAK = makePicture(FILE_MAP, 230),
    MAPPIC_TREE_PALM1 = makePicture(FILE_MAP, 245),
    MAPPIC_TREE_PALM2 = makePicture(FILE_MAP, 260),
    MAPPIC_TREE_PINEAPPLE = makePicture(FILE_MAP, 275),
    MAPPIC_TREE_CYPRESS = makePicture(FILE_MAP, 290),
    MAPPIC_TREE_CHERRY = makePicture(FILE_MAP, 305),
    MAPPIC_TREE_FIR = makePicture(FILE_MAP, 320),
    MAPPIC_MUSHROOM1 = makePicture(FILE_MAP, 500),
    MAPPIC_MUSHROOM2,
    MAPPIC_STONE1,
    MAPPIC_STONE2,
    MAPPIC_STONE3,
    MAPPIC_TREE_TRUNK_DEAD,
    MAPPIC_TREE_DEAD,
    MAPPIC_BONE1,
    MAPPIC_BONE2,
    MAPPIC_FLOWERS,
    MAPPIC_BUSH1,
    MAPPIC_ROCK4,
    MAPPIC_CACTUS1,
    MAPPIC_CACTUS2,
    MAPPIC_SHRUB1,
    MAPPIC_SHRUB2,
    MAPPIC_GRANITE_1_1,
    MAPPIC_GRANITE_1_2,
    MAPPIC_GRANITE_1_3,
    MAPPIC_GRANITE_1_4,
    MAPPIC_GRANITE_1_5,
    MAPPIC_GRANITE_1_6,
    MAPPIC_GRANITE_2_1,
    MAPPIC_GRANITE_2_2,
    MAPPIC_GRANITE_2_3,
    MAPPIC_GRANITE_2_4,
    MAPPIC_GRANITE_2_5,
    MAPPIC_GRANITE_2_6,
    MAPPIC_UNKNOWN_PICTURE = makePicture(FILE_MAP, 531),
    MAPPIC_FIELD_1_1,
    MAPPIC_FIELD_1_2,
    MAPPIC_FIELD_1_3,
    MAPPIC_FIELD_1_4,
    MAPPIC_FIELD_1_5,
    MAPPIC_FIELD_2_1,
    MAPPIC_FIELD_2_2,
    MAPPIC_FIELD_2_3,
    MAPPIC_FIELD_2_4,
    MAPPIC_FIELD_2_5,
    MAPPIC_BUSH2,
    MAPPIC_BUSH3,
    MAPPIC_BUSH4,
    MAPPIC_SHRUB3,
    MAPPIC_SHRUB4,
    MAPPIC_BONE3,
    MAPPIC_BONE4,
    MAPPIC_MUSHROOM3 = makePicture(FILE_MAP, 550),
    MAPPIC_STONE4,
    MAPPIC_STONE5,
    MAPPIC_PEBBLE1,
    MAPPIC_PEBBLE2,
    MAPPIC_PEBBLE3,
    MAPPIC_SHRUB5,
    MAPPIC_SHRUB6,
    MAPPIC_SHRUB7,
    MAPPIC_SNOWMAN,
    MAPPIC_DOOR,
};

// enumeration for BobtypePAL (palettes for the pics)
enum
{
    PAL_RESOURCE = 0,
    PAL_EDITBOB,
    PAL_MAPxx,
    PAL_xBBM
};

// Button-Colors (after all used by CButton and other Objects using CButton)
enum
{
    BUTTON_GREY = BUTTON_GREY_BRIGHT,
    BUTTON_RED1 = BUTTON_RED1_BRIGHT,
    BUTTON_GREEN1 = BUTTON_GREEN1_BRIGHT,
    BUTTON_GREEN2 = BUTTON_GREEN2_BRIGHT,
    BUTTON_RED2 = BUTTON_RED2_BRIGHT,
    BUTTON_STONE = BUTTON_STONE_BRIGHT
};

// some necessary data for CWindow
// background color
enum
{
    WINDOW_NOTHING = -1,
    WINDOW_GREEN1 = WINDOW_BACKGROUND,
    WINDOW_GREEN2 = BUTTON_GREEN1_DARK,
    WINDOW_GREEN3 = BUTTON_GREEN1_BRIGHT,
    WINDOW_GREEN4 = BUTTON_GREEN1_BACKGROUND,
    WINDOW_GREEN5 = BUTTON_GREEN2_DARK,
    WINDOW_GREEN6 = BUTTON_GREEN2_BRIGHT,
    WINDOW_GREEN7 = BUTTON_GREEN2_BACKGROUND,
    WINDOW_GREY1 = BUTTON_GREY_DARK,
    WINDOW_GREY2 = BUTTON_GREY_BRIGHT,
    WINDOW_GREY3 = BUTTON_GREY_BACKGROUND,
    WINDOW_RED1 = BUTTON_RED1_DARK,
    WINDOW_RED2 = BUTTON_RED1_BRIGHT,
    WINDOW_RED3 = BUTTON_RED1_BACKGROUND,
    WINDOW_RED4 = BUTTON_RED2_DARK,
    WINDOW_RED5 = BUTTON_RED2_BRIGHT,
    WINDOW_RED6 = BUTTON_RED2_BACKGROUND,
    WINDOW_STONE1 = BUTTON_STONE_DARK,
    WINDOW_STONE2 = BUTTON_STONE_BRIGHT,
    WINDOW_STONE3 = BUTTON_STONE_BACKGROUND
};
// flags
enum
{
    WINDOW_MOVE = 1,
    WINDOW_CLOSE = 2,
    WINDOW_MINIMIZE = 4,
    WINDOW_RESIZE = 8
};

// modes for editor (what will happen if user clicks somewhere on the map in editor mode)
enum
{
    EDITOR_MODE_CUT = 0,
    EDITOR_MODE_TREE,
    EDITOR_MODE_HEIGHT_RAISE,
    EDITOR_MODE_HEIGHT_REDUCE,
    EDITOR_MODE_HEIGHT_PLANE,
    EDITOR_MODE_HEIGHT_MAKE_BIG_HOUSE,
    EDITOR_MODE_TEXTURE,
    EDITOR_MODE_TEXTURE_MAKE_HARBOUR,
    EDITOR_MODE_LANDSCAPE,
    EDITOR_MODE_FLAG,
    EDITOR_MODE_FLAG_DELETE,
    EDITOR_MODE_RESOURCE_RAISE,
    EDITOR_MODE_RESOURCE_REDUCE,
    EDITOR_MODE_ANIMAL
};

// maximum range for the cursor in editor mode (user can increase or decrease by pressing '+' or '-') --> Must be >= 0.
constexpr auto MAX_CHANGE_SECTION = 10;

// maximum values for global arrays
// maximum pics
// maximum palettes
constexpr auto MAXBOBPAL = 100;

// maximum players for a map
constexpr auto MAXPLAYERS = 16;
// maximum map size
constexpr auto MAXMAPWIDTH = 1024;
constexpr auto MAXMAPHEIGHT = 1024;

enum TriangleTerrainType
{
    TRIANGLE_TEXTURE_STEPPE_MEADOW1 = 0x00,
    TRIANGLE_TEXTURE_STEPPE_MEADOW1_HARBOUR = 0x40,
    TRIANGLE_TEXTURE_MINING1 = 0x01,
    TRIANGLE_TEXTURE_SNOW = 0x02,
    TRIANGLE_TEXTURE_SWAMP = 0x03,
    TRIANGLE_TEXTURE_STEPPE = 0x04,
    TRIANGLE_TEXTURE_WATER = 0x05,
    TRIANGLE_TEXTURE_WATER_ = 0x06,
    TRIANGLE_TEXTURE_STEPPE_ = 0x07,
    TRIANGLE_TEXTURE_MEADOW1 = 0x08,
    TRIANGLE_TEXTURE_MEADOW1_HARBOUR = 0x48,
    TRIANGLE_TEXTURE_MEADOW2 = 0x09,
    TRIANGLE_TEXTURE_MEADOW2_HARBOUR = 0x49,
    TRIANGLE_TEXTURE_MEADOW3 = 0x0A,
    TRIANGLE_TEXTURE_MEADOW3_HARBOUR = 0x4A,
    TRIANGLE_TEXTURE_MINING2 = 0x0B,
    TRIANGLE_TEXTURE_MINING3 = 0x0C,
    TRIANGLE_TEXTURE_MINING4 = 0x0D,
    TRIANGLE_TEXTURE_STEPPE_MEADOW2 = 0x0E,
    TRIANGLE_TEXTURE_STEPPE_MEADOW2_HARBOUR = 0x4E,
    TRIANGLE_TEXTURE_FLOWER = 0x0F,
    TRIANGLE_TEXTURE_FLOWER_HARBOUR = 0x4F,
    TRIANGLE_TEXTURE_LAVA = 0x10,
    TRIANGLE_TEXTURE_COLOR = 0x11,
    TRIANGLE_TEXTURE_MINING_MEADOW = 0x12,
    TRIANGLE_TEXTURE_MINING_MEADOW_HARBOUR = 0x52,
    TRIANGLE_TEXTURE_WATER__ = 0x13,
    TRIANGLE_TEXTURE_STEPPE__ = 0x80,
    TRIANGLE_TEXTURE_STEPPE___ = 0x84,
    TRIANGLE_TEXTURE_MEADOW_MIXED =
      0xBF, // this will not be written to map-files, it is only a indicator for mixed meadow in editor mode
    TRIANGLE_TEXTURE_MEADOW_MIXED_HARBOUR =
      0xFF, // this will not be written to map-files, it is only a indicator for mixed meadow in editor mode
};
