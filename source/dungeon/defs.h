/**
 * @file defs.h
 *
 * Global definitions and Macros.
 */
#ifndef _DEFS_H
#define _DEFS_H

//#undef DEV_MODE
#define DEV_MODE 1
#define HELLFIRE 1

#define DEVILUTION_BEGIN_NAMESPACE
#define DEVILUTION_END_NAMESPACE


#define INV_SLOT_SIZE_PX 28

#define SwapLE16(X) qToLittleEndian((quint16)(X))
#define SwapLE32(X) qToLittleEndian((quint32)(X))
#define SwapLE64(X) qToLittleEndian((quint64)(X))

// MAXDUN = DSIZE + 2 * DBORDER
// DSIZE = 2 * DMAX
#define DMAXX                    48
#define DMAXY                    48
#define DBORDERX                 16
#define DBORDERY                 16
#define DSIZEX                   96
#define DSIZEY                   96
#define MAXDUNX                  128
#define MAXDUNY                  128
/** The maximum size of the theme rooms (tiles) */
#define MAXTHEMESIZE             10
/** The size of the quads in hell. */
static_assert(DMAXX % 2 == 0, "DRLG_L4 constructs the dungeon by mirroring a quarter block -> requires to have a dungeon with even width.");
#define L4BLOCKX (DMAXX / 2)
static_assert(DMAXY % 2 == 0, "DRLG_L4 constructs the dungeon by mirroring a quarter block -> requires to have a dungeon with even height.");
#define L4BLOCKY (DMAXY / 2)

// must be unsigned to generate unsigned comparisons with pnum
#define MAX_PLRS                 4
#define MAX_MINIONS              MAX_PLRS

// the maxiumum number of monster-types per level (base scattered types + reserved for setpieces + [reserved for minions | unique monster])
#define MAX_LVLMTYPES            (7 + 4 + 4)
// controller to restrict the number of scattered monster-types on a level
#define MAX_LVLMIMAGE            3600
// the maximum number of unique monster on a level
#define MAX_LVLMUNIQS            8

#ifdef HELLFIRE
#define MAXTRIGGERS              7
#else
#define MAXTRIGGERS              5
#endif

#define DEAD_MULTI              0xFF
#define MAXITEMS                127
#define ITEM_NONE               0xFF
#define ITEM_VALID(x) ((int8_t)x >= 0)
#define MAXBELTITEMS            8
//#define MAXLIGHTS               32
#define MAXLIGHTS               0
#define MAXMISSILES             125
#define MIS_MULTI               0xFF
#define MAXMONSTERS             200
#define MON_NONE                0xFF
#define MON_VALID(x) (x >= 0)
#define MAXOBJECTS              127
#define OBJ_NONE                0xFF
#define OBJ_VALID(x) ((int8_t)x >= 0)
#define MAXTHEMES               16
#define MAXTILES                255
#define MAXSUBTILES             1023
#define MAXVISION               (MAX_PLRS + MAX_MINIONS)
#define MAXCHARLEVEL            50
#define MAXSPLLEVEL             15
#ifdef HELLFIRE
#define BASESTAFFCHARGES        18
#else
#define BASESTAFFCHARGES        40
#endif

#define MAXCAMPAIGNLVL          60
#define MAXCAMPAIGNSIZE         16

// number of inventory grid cells
#define NUM_INV_GRID_ELEM       40

// Item indestructible durability
#define DUR_INDESTRUCTIBLE      255

// from diablo 2 beta
#define MAXRESIST               75
#define PLR_MIN_VISRAD          10

#define GOLD_SMALL_LIMIT        1000
#define GOLD_MEDIUM_LIMIT       2500
#define GOLD_MAX_LIMIT          5000

#define PLR_NAME_LEN            16

#define MAXPATHNODES            256

#define MAX_PATH_LENGTH         23

// Diablo uses a 256 color palette
// Entry 0-127 (0x00-0x7F) are level specific
// Entry 128-255 (0x80-0xFF) are global
#define NUM_COLORS        256

// standard palette for all levels
// 8 or 16 shades per color
// example (dark blue): PAL16_BLUE+14, PAL8_BLUE+7
// example (light red): PAL16_RED+2, PAL8_RED
// example (orange): PAL16_ORANGE+8, PAL8_ORANGE+4
#define PAL8_BLUE         128
#define PAL8_RED          136
#define PAL8_YELLOW       144
#define PAL8_ORANGE       152
#define PAL16_BEIGE       160
#define PAL16_BLUE        176
#define PAL16_YELLOW      192
#define PAL16_ORANGE      208
#define PAL16_RED         224
#define PAL16_GRAY        240

#define NIGHTMARE_LEVEL_BONUS   16
#define HELL_LEVEL_BONUS        32

#define POS_IN_RECT(x, y, rx, ry, rw, rh) \
    ((x) >= (rx)                          \
    && (x) < (rx + rw)                    \
    && (y) >= (ry)                        \
    && (y) < (ry + rh))

#define IN_DUNGEON_AREA(x, y) \
    (x >= 0                   \
    && x < MAXDUNX            \
    && y >= 0                 \
    && y < MAXDUNY)

#ifndef TRUE
#define TRUE true
#endif
#ifndef FALSE
#define FALSE false
#endif

#ifdef _MSC_VER
#define ASSUME_UNREACHABLE __assume(0);
#elif defined(__clang__)
#define ASSUME_UNREACHABLE __builtin_unreachable();
#elif defined(__GNUC__)
#if ((__GNUC__ * 100) + __GNUC_MINOR__) >= 405
#define ASSUME_UNREACHABLE __builtin_unreachable();
#else
#define ASSUME_UNREACHABLE assert(0);
#endif
#endif

#if DEBUG_MODE || DEV_MODE
#undef ASSUME_UNREACHABLE
#define ASSUME_UNREACHABLE assert(0);
#endif

#if DEBUG_MODE || DEV_MODE
//#define dev_assert(exp, msg, ...) (void)((exp) || (app_fatal(msg, __VA_ARGS__), 0))
#define dev_assert(exp, msg, ...) assert(exp)
#else
#define dev_assert(exp, msg, ...) ((void)0)
#endif

#if INET_MODE
#define net_assert(x) assert(x)
#else
#define net_assert(x) do { } while(0)
#endif

#if defined(_MSC_VER)
#define DIAG_PRAGMA(x)                                            __pragma(warning(x))
#define DISABLE_WARNING(gcc_unused, clang_unused, msvc_errorcode) DIAG_PRAGMA(push) DIAG_PRAGMA(disable:##msvc_errorcode)
#define ENABLE_WARNING(gcc_unused, clang_unused, msvc_errorcode)  DIAG_PRAGMA(pop)
//#define DISABLE_WARNING(gcc_unused,clang_unused,msvc_errorcode) __pragma(warning(suppress: msvc_errorcode))
//#define ENABLE_WARNING(gcc_unused,clang_unused,msvc_unused) ((void)0)
#else
#define DIAG_STR(s)              #s
#define DIAG_JOINSTR(x, y)       DIAG_STR(x ## y)
#define DO_DIAG_PRAGMA(x)        _Pragma(#x)
#define DIAG_PRAGMA(compiler, x) DO_DIAG_PRAGMA(compiler diagnostic x)
#if defined(__clang__)
# define DISABLE_WARNING(gcc_unused, clang_option, msvc_unused) DIAG_PRAGMA(clang, push) DIAG_PRAGMA(clang, ignored DIAG_JOINSTR(-W, clang_option))
# define ENABLE_WARNING(gcc_unused, clang_option, msvc_unused)  DIAG_PRAGMA(clang, pop)
#elif defined(__GNUC__)
#if ((__GNUC__ * 100) + __GNUC_MINOR__) >= 406
# define DISABLE_WARNING(gcc_option, clang_unused, msvc_unused) DIAG_PRAGMA(GCC, push) DIAG_PRAGMA(GCC, ignored DIAG_JOINSTR(-W, gcc_option))
# define ENABLE_WARNING(gcc_option, clang_unused, msvc_unused)  DIAG_PRAGMA(GCC, pop)
#else
# define DISABLE_WARNING(gcc_option, clang_unused, msvc_unused) DIAG_PRAGMA(GCC, ignored DIAG_JOINSTR(-W, gcc_option))
# define ENABLE_WARNING(gcc_option, clang_option, msvc_unused)  DIAG_PRAGMA(GCC, warning DIAG_JOINSTR(-W, gcc_option))
#endif
#else
#define DISABLE_WARNING(gcc_unused, clang_unused, msvc_unused) ;
#define ENABLE_WARNING(gcc_unused, clang_unused, msvc_unused)  ;
#endif
#endif

#endif /* _DEFS_H */
