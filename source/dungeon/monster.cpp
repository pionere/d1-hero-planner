/**
 * @file monster.cpp
 *
 * Implementation of monster functionality, AI, actions, spawning, loading, etc.
 */
#include "all.h"

#include <QApplication>

#include "../progressdialog.h"

/* Limit the number of (scattered) monster-types on the current level by the required resources (In CRYPT the values are not valid). */
static int monstimgtot;
/* Number of active monsters on the current level (minions are considered active). */
int nummonsters;
/* The data of the monsters on the current level. */
MonsterStruct monsters[MAXMONSTERS];
/* Monster types on the current level. */
MapMonData mapMonTypes[MAX_LVLMTYPES];
/* The number of monster types on the current level. */
int nummtypes;

/** 'leader' of monsters without leaders. */
static_assert(MAXMONSTERS <= UCHAR_MAX, "Leader of monsters are stored in a BYTE field.");
#define MON_NO_LEADER MAXMONSTERS

/** Light radius of unique monsters */
#define MON_LIGHTRAD 7

/** Maximum distance of the pack-monster from its leader. */
#define MON_PACK_DISTANCE 3

/** Number of the monsters in packs. */
#define MON_PACK_SIZE 9

/** Minimum tick delay between steps if the walk is not continuous. */
#define MON_WALK_DELAY 20

/** Maps from walking path step to facing direction. */
//const int8_t walk2dir[9] = { 0, DIR_NE, DIR_NW, DIR_SE, DIR_SW, DIR_N, DIR_E, DIR_S, DIR_W };

/** Maps from monster action to monster animation letter. */
static const char animletter[NUM_MON_ANIM] = { 'n', 'w', 'a', 'h', 'd', 's' };
/** Maps from direction to delta X-offset. */
const int offset_x[NUM_DIRS] = { 1, 0, -1, -1, -1, 0, 1, 1 };
/** Maps from direction to delta Y-offset. */
const int offset_y[NUM_DIRS] = { 1, 1, 1, 0, -1, -1, -1, 0 };

static void InitMonsterGFX(int midx)
{
#if 0
	MapMonData* cmon;
	const MonFileData* mfdata;
	int mtype, anim, i;
	char strBuff[DATA_ARCHIVE_MAX_PATH];
	BYTE* celBuf;

	cmon = &mapMonTypes[midx];
	mfdata = &monfiledata[cmon->cmFileNum];
	cmon->cmAFNum = mfdata->moAFNum;
	cmon->cmAFNum2 = mfdata->moAFNum2;

	mtype = cmon->cmType;
	auto& monAnims = cmon->cmAnims;
	// static_assert(lengthof(animletter) == lengthof(monsterdata[0].maFrames), "");
	for (anim = 0; anim < NUM_MON_ANIM; anim++) {
		monAnims[anim].maFrames = monAnims[anim].maFrameLen = mfdata->moAnimFrameLen[anim];
		if (mfdata->moAnimFrameLen[anim] > 0) {
			snprintf(strBuff, sizeof(strBuff), mfdata->moGfxFile, animletter[anim]);

			celBuf = LoadFileInMem(strBuff);
			assert(cmon->cmAnimData[anim] == NULL);
			cmon->cmAnimData[anim] = celBuf;

			LoadFrameGroups(celBuf, const_cast<const BYTE*(&)[8]>(monAnims[anim].maAnimData));
			auto animLen = LOAD_LE32(monAnims[anim].maAnimData[0]);
			for (i = 1; i < lengthof(monAnims[anim].maAnimData); i++) {
				if (LOAD_LE32(monAnims[anim].maAnimData[i]) != animLen) {
					// overwrite unidirectional/incomplete animations
					monAnims[anim].maAnimData[i] = monAnims[anim].maAnimData[0];
				}
			}
			monAnims[anim].maFrames = animLen;
#if !USE_PATCH
			if (cmon->cmFileNum == MOFILE_ACID && anim == MA_DEATH) {
				monAnims[anim].maFrames = 24 - 8;
			}
			if (cmon->cmFileNum == MOFILE_MAGMA && anim == MA_WALK) {
				monAnims[anim].maFrames = 14 - 4;
			}
			if (cmon->cmFileNum == MOFILE_SCAV && anim == MA_GOTHIT) {
				monAnims[anim].maFrames =  8 - 2;
			}
			if (cmon->cmFileNum == MOFILE_SKING && anim == MA_SPECIAL) {
				monAnims[anim].maFrames = 12 - 6;
			}
			if (cmon->cmFileNum == MOFILE_SKING && anim == MA_WALK) {
				monAnims[anim].maFrames =  8 - 2;
			}
			if (cmon->cmFileNum == MOFILE_SNAKE && anim == MA_GOTHIT) {
				monAnims[anim].maFrames =  6 - 1;
			}
			if (cmon->cmFileNum == MOFILE_SKELBW && anim == MA_DEATH) {
				monAnims[anim].maFrames = 16 - 3;
			}
#ifdef HELLFIRE
			if (cmon->cmFileNum == MOFILE_UNRAV && anim == MA_ATTACK) {
				monAnims[anim].maFrames = 18 - 6;
			}
#endif
#endif
		}
	}
	if (cmon->cmType >= MT_UNIQUE_FIRST) {
		int minionType = uniqMonData[cmon->cmType - MT_UNIQUE_FIRST].muType;
		if (minionType != MT_INVALID)
			InitMonsterTRN(monAnims, monsterdata[minionType].mTransFile);
	}
	InitMonsterTRN(monAnims, monsterdata[cmon->cmType].mTransFile);
	// assert(monAnims[MA_WALK].maFrameLen == 1);
	i = monAnims[MA_WALK].maFrames * GAME_CORE_SPEED;
	cmon->cmMaxVelo = i != 0 ? DUN_WIDTH / i : 0;
	// assert(monAnims[0].maFrameLen != 0);
	cmon->cmAnimWidth = Cl2Width(monAnims[0].maAnimData[0]);

	InitMonsterMis(cmon->cmType, cmon->cmAI);
#endif
}

static void InitMonsterStats(int midx)
{
	MapMonData* cmon;
	const MonsterData* mdata;
	unsigned baseLvl, monLvl;

	cmon = &mapMonTypes[midx];

	mdata = &monsterdata[cmon->cmType];

	cmon->cmName = mdata->mName;
	cmon->cmFileNum = mdata->moFileNum;
	cmon->cmSelFlag = mdata->mSelFlag;
	cmon->cmAI = mdata->mAI;
	cmon->cmFlags = mdata->mFlags;
	cmon->cmHit = mdata->mHit;
	cmon->cmMinDamage = mdata->mMinDamage;
	cmon->cmMaxDamage = mdata->mMaxDamage;
	cmon->cmHit2 = mdata->mHit2;
	cmon->cmMinDamage2 = mdata->mMinDamage2;
	cmon->cmMaxDamage2 = mdata->mMaxDamage2;
	cmon->cmMagic = mdata->mMagic;
	cmon->cmArmorClass = mdata->mArmorClass;
	cmon->cmEvasion = mdata->mEvasion;
	cmon->cmMagicRes = mdata->mMagicRes;
	cmon->cmExp = mdata->mExp;
	cmon->cmMinHP = mdata->mMinHP;
	cmon->cmMaxHP = mdata->mMaxHP;

	monLvl = currLvl._dLevel;
	cmon->cmAI.aiInt += monLvl / 16;

	cmon->cmHit += monLvl * 5 / 2;
	cmon->cmHit2 += monLvl * 5 / 2;
	cmon->cmMagic += monLvl * 5 / 2;
	cmon->cmEvasion += monLvl * 5 / 2;
	cmon->cmArmorClass += monLvl * 5 / 2;

	baseLvl = MON_BASE_LEVEL;
	cmon->cmLevel = monLvl;
	cmon->cmMinHP = monLvl * cmon->cmMinHP / baseLvl;
	cmon->cmMaxHP = monLvl * cmon->cmMaxHP / baseLvl;
	cmon->cmExp = monLvl * cmon->cmExp / baseLvl;
	cmon->cmMinDamage = monLvl * cmon->cmMinDamage / baseLvl;
	cmon->cmMaxDamage = monLvl * cmon->cmMaxDamage / baseLvl;
	cmon->cmMinDamage2 = monLvl * cmon->cmMinDamage2 / baseLvl;
	cmon->cmMaxDamage2 = monLvl * cmon->cmMaxDamage2 / baseLvl;

	if (gnDifficulty == DIFF_HELL) {
		cmon->cmMagicRes = monsterdata[cmon->cmType].mMagicRes2;
	}

	int mpl = currLvl._dLevelPlyrs;
	// assert(mpl != 0);
	mpl++;
	cmon->cmMinHP = (cmon->cmMinHP * mpl) >> 1;
	cmon->cmMaxHP = (cmon->cmMaxHP * mpl) >> 1;
	cmon->cmExp = (cmon->cmExp * mpl) >> 1;
}
#if 0
static bool IsSkel(int mt)
{
	return (mt >= MT_WSKELAX && mt <= MT_XSKELAX)
	    || (mt >= MT_WSKELBW && mt <= MT_XSKELBW)
	    || (mt >= MT_WSKELSD && mt <= MT_XSKELSD);
}

static bool IsGoat(int mt)
{
	return (mt >= MT_NGOATMC && mt <= MT_GGOATMC)
	    || (mt >= MT_NGOATBW && mt <= MT_GGOATBW);
}
#endif
static int AddMonsterType(int type, BOOL scatter)
{
	int i;

	for (i = 0; i < nummtypes && mapMonTypes[i].cmType != type; i++)
		;

	if (i == nummtypes) {
		nummtypes++;
		assert(nummtypes <= MAX_LVLMTYPES);
#if 0
		if (IsGoat(type)) {
			mapGoatTypes[numGoatTypes] = i;
			numGoatTypes++;
		}
		if (IsSkel(type)) {
			mapSkelTypes[numSkelTypes] = i;
			numSkelTypes++;
		}
#endif
		mapMonTypes[i].cmType = type;
		mapMonTypes[i].cmPlaceScatter = FALSE;
		InitMonsterStats(i); // init stats first because InitMonsterGFX depends on it (cmFileNum)
		InitMonsterGFX(i);
//		InitMonsterSFX(i);
	}

	if (scatter && !mapMonTypes[i].cmPlaceScatter) {
		mapMonTypes[i].cmPlaceScatter = TRUE;
		monstimgtot -= monfiledata[monsterdata[type].moFileNum].moImage;
	}

	return i;
}

void InitLvlMonsters()
{
	int i;

	nummtypes = 0;

	// reset monsters
	for (i = 0; i < MAXMONSTERS; i++) {
		monsters[i]._mmode = MM_UNUSED;
		// reset _mMTidx value to simplify SyncMonsterAnim (loadsave.cpp)
		monsters[i]._mMTidx = 0;
		// reset _muniqtype value to simplify SyncMonsterAnim (loadsave.cpp)
		// reset _mlid value to simplify SyncMonstersLight (loadsave.cpp), DeltaLoadLevel, SummonMonster and InitTownerInfo (towner.cpp)
		monsters[i]._muniqtype = 0;
		monsters[i]._muniqanim = 0;
		monsters[i]._mNameColor = COL_WHITE;
		monsters[i]._mlid = NO_LIGHT;
		// reset _mleaderflag value to simplify GroupUnity
		// monsters[i]._mleader = MON_NO_LEADER;
		// monsters[i]._mleaderflag = MLEADER_NONE;
		// monsters[i]._mpacksize = 0;
		// monsters[i]._mvid = NO_VISION;
	}
}

static void InitMonster(int mnum, int dir, int mtidx, POS32 pos)
{
	MapMonData* cmon = &mapMonTypes[mtidx];
	MonsterStruct* mon = &monsters[mnum];

	mon->_mMTidx = mtidx;
	mon->_mdir = dir;
	SetMonsterPos(mnum, pos);
	mon->_mType = cmon->cmType;
//	mon->_mFileNum = cmon->cmFileNum;
	mon->_mLevel = cmon->cmLevel;
	mon->_mSelFlag = cmon->cmSelFlag;
	mon->_mName = cmon->cmName;
	mon->_mAI = cmon->cmAI; // aiType, aiInt, aiParam1, aiParam2
	mon->_mBaseFlags = cmon->cmFlags;
	mon->_mHit = cmon->cmHit;
	mon->_mMinDamage = cmon->cmMinDamage;
	mon->_mMaxDamage = cmon->cmMaxDamage;
	mon->_mHit2 = cmon->cmHit2;
	mon->_mMinDamage2 = cmon->cmMinDamage2;
	mon->_mMaxDamage2 = cmon->cmMaxDamage2;
	mon->_mMagic = cmon->cmMagic;
	mon->_mArmorClass = cmon->cmArmorClass;
	mon->_mEvasion = cmon->cmEvasion;
	mon->_mMagicRes = cmon->cmMagicRes;
	mon->_mExp = cmon->cmExp;
#if 0
	mon->_mAFNum = cmon->cmAFNum;
	mon->_mAFNum2 = cmon->cmAFNum2;
	mon->_mAFLen = cmon->cmAFLen;
	mon->_mAFLen2 = cmon->cmAFLen2;
	mon->_mMaxVelo = cmon->cmMaxVelo;
	mon->_mAnimWidth = cmon->cmAnimWidth;
	mon->_mAnimXOffset = cmon->cmXOffset;*/
	static_assert(offsetof(MapMonData, cmAnimWidth) > offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance I.");
	static_assert(((offsetof(MapMonData, cmAnimWidth) - offsetof(MapMonData, cmType) + sizeof(cmon->cmAnimWidth)) % 4) == 0, "InitMonster uses DWORD-memcpy to optimize performance III.");
	static_assert(offsetof(MonsterStruct, _mFileNum) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmFileNum) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance IV.");
	static_assert(offsetof(MonsterStruct, _mLevel) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmLevel) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance Va.");
	static_assert(offsetof(MonsterStruct, _mSelFlag) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmSelFlag) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance Vb.");
	static_assert(offsetof(MonsterStruct, _mName) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmName) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance IIIb.");
	static_assert(offsetof(MonsterStruct, _mAI) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmAI) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance VI.");
	static_assert(offsetof(MonsterStruct, _mBaseFlags) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmFlags) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance VII.");
	static_assert(offsetof(MonsterStruct, _mHit) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmHit) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance VIII.");
	static_assert(offsetof(MonsterStruct, _mMinDamage) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmMinDamage) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance IX.");
	static_assert(offsetof(MonsterStruct, _mMaxDamage) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmMaxDamage) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance X.");
	static_assert(offsetof(MonsterStruct, _mHit2) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmHit2) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XI.");
	static_assert(offsetof(MonsterStruct, _mMinDamage2) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmMinDamage2) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XII.");
	static_assert(offsetof(MonsterStruct, _mMaxDamage2) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmMaxDamage2) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XIII.");
	static_assert(offsetof(MonsterStruct, _mMagic) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmMagic) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XIV.");
	static_assert(offsetof(MonsterStruct, _mArmorClass) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmArmorClass) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XVI.");
	static_assert(offsetof(MonsterStruct, _mEvasion) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmEvasion) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XVII.");
	static_assert(offsetof(MonsterStruct, _mMagicRes) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmMagicRes) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XVIII.");
	static_assert(offsetof(MonsterStruct, _mExp) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmExp) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XX.");
	static_assert(offsetof(MonsterStruct, _mAFNum) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmAFNum) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XXIVa.");
	static_assert(offsetof(MonsterStruct, _mAFNum2) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmAFNum2) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XXIVb.");
	static_assert(offsetof(MonsterStruct, _mAFLen) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmAFLen) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XXVa.");
	static_assert(offsetof(MonsterStruct, _mAFLen2) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmAFLen2) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XXVb.");
	static_assert(offsetof(MonsterStruct, _mAnimWidth) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmAnimWidth) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XXII.");
	// static_assert(offsetof(MonsterStruct, _mAnimXOffset) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmXOffset) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XXIII.");
	memcpy(&mon->_mType, &cmon->cmType, offsetof(MapMonData, cmAnimWidth) - offsetof(MapMonData, cmType) + sizeof(cmon->cmAnimWidth));
	mon->_mFlags = mon->_mBaseFlags;
	mon->_mhitpoints = mon->_mmaxhp = RandRange(cmon->cmMinHP, cmon->cmMaxHP) << 6;
	mon->_mAnims = cmon->cmAnims;
	mon->_mAnimData = cmon->cmAnims[MA_STAND].maAnimData[dir];
	mon->_mAnimFrameLen = cmon->cmAnims[MA_STAND].maFrameLen;
	mon->_mAnimCnt = random_low(88, mon->_mAnimFrameLen);
#else
	mon->_mmaxhp = cmon->cmMaxHP;
    mon->_mhitpoints = cmon->cmMinHP;
	// RandRange(cmon->cmMinHP, cmon->cmMaxHP) << 6;
	// random_low(88, 1);
#endif
	mon->_mAnimLen = cmon->cmAnims[MA_STAND].maFrames;
	// mon->_mAnimFrame = mon->_mAnimLen == 0 ? 1 : RandRangeLow(1, mon->_mAnimLen);
	mon->_mmode = MM_STAND;
#if 0
	mon->_mVar1 = MM_STAND;           // STAND_PREV_MODE
	mon->_mVar2 = MON_WALK_DELAY + 1; // STAND_TICK
	//mon->_mVar3 = 0;	-- should be set before use
	//mon->_mVar4 = 0;
	//mon->_mVar5 = 0;
	//mon->_mVar6 = 0;
	//mon->_mVar7 = 0;
	//mon->_mVar8 = 0;
	mon->_msquelch = 0;
	//mon->_mMType = 0;	-- should be set before use
	//mon->_mMLevel = 0;
	mon->_mgoal = MGOAL_NORMAL;
	//mon->_mgoalvar1 = 0;	-- should be set before use
	//mon->_mgoalvar2 = 0;
	//mon->_mgoalvar3 = 0;
	mon->_menemy = 0;
	//mon->_menemyx = 0;
	//mon->_menemyy = 0;
	//mon->_mListener = 0;
	//mon->_mDelFlag = FALSE;
	mon->_mlastx = 0; // should be set before use (except for stone-rune)
	mon->_mlasty = 0;
#endif
	// mon->_mRndSeed = NextRndSeed();
	// mon->_mAISeed = -- should be set before use

	mon->_muniqtype = 0;
	mon->_muniqanim = 0;
	mon->_mNameColor = COL_WHITE;
	mon->_mlid = NO_LIGHT;

	mon->_mleader = MON_NO_LEADER;
	mon->_mleaderflag = MLEADER_NONE;
	mon->_mpacksize = 0;
	mon->_mvid = NO_VISION;

	if (mon->_mType >= MT_UNIQUE_FIRST) {
		mon->_muniqtype = mon->_mType - MT_UNIQUE_FIRST + 1;
		mon->_mNameColor = COL_GOLD;

		const UniqMonData* uniqm = &uniqMonData[mon->_mType - MT_UNIQUE_FIRST];
		if (uniqm->mtalkmsg != TEXT_NONE) {
			mon->_mgoal = MGOAL_TALKING;
			mon->_mgoalvar1 = FALSE;           // TALK_INQUIRING
			mon->_mgoalvar2 = uniqm->mtalkmsg; // TALK_MESSAGE
		}
#if 0
		static_assert(MAX_LIGHT_RAD >= MON_LIGHTRAD, "Light-radius of unique monsters are too high.");
		if (uniqm->mUnqFlags & UMF_LIGHT) {
			mon->_mlid = AddLight(mon->_mpos, MON_LIGHTRAD);
		}
#endif
	}
}

static int PlaceMonster(int mtidx, int x, int y)
{
    int mnum = MAX_MINIONS + 1;
    InitMonster(mnum, 0, mtidx, { x, y });
    return mnum;
}

static void PlaceGroup(int mtidx, int num, int leaderf, int leader)
{
    int xp = 0, yp = 0, mnum;

    mnum = PlaceMonster(mtidx, xp, yp);
    if (leaderf) {
        // assert(leaderf & UMF_GROUP);
        monsters[mnum]._mNameColor = COL_BLUE;
        monsters[mnum]._mmaxhp *= 2;
        monsters[mnum]._mhitpoints = monsters[mnum]._mmaxhp;
        monsters[mnum]._mAI.aiInt = monsters[leader]._mAI.aiInt;

        if (leaderf & UMF_LEADER) {
            monsters[mnum]._mleader = leader;
            monsters[mnum]._mleaderflag = MLEADER_PRESENT;
            monsters[mnum]._mAI = monsters[leader]._mAI;
			//if (monsters[mnum]._mAI.aiType != AI_GARG)
			//	monsters[mnum]._mBaseFlags = monsters[mnum]._mFlags = monsters[mnum]._mBaseFlags & ~MFLAG_GARG_STONE;
        }
    }
}

void SetMonsterPos(int mnum, POS32 pos)
{
	MonsterStruct* mon;

	mon = &monsters[mnum];
	mon->_mpos = pos;
	mon->_mx = (unsigned)pos.x / DUN_WIDTH;
	mon->_my = (unsigned)pos.y / DUN_WIDTH;
}

static int InitBaseMonster(int type, int numplrs, int level)
{
    int mnum = MAX_MINIONS;
    int mtidx = 0;
    monstimgtot = MAX_LVLMIMAGE;
    nummtypes = 0;
    currLvl._dLevelPlyrs = numplrs;
/*    if (gnDifficulty == DIFF_NIGHTMARE) {
        level += NIGHTMARE_LEVEL_BONUS;
    } else if (gnDifficulty == DIFF_HELL) {
        level += HELL_LEVEL_BONUS;
    }*/
    currLvl._dLevel = level;
    mtidx = AddMonsterType(type, FALSE);
    InitMonster(mnum, 0, mtidx, { 0, 0 });
    return mnum;
}

void InitLvlMonster(int type, int numplrs, int level)
{
    InitBaseMonster(type, numplrs, level);
}

void InitUniqMonster(int uniqindex, int numplrs, int level, bool minion)
{
    int mnum = InitBaseMonster(MT_UNIQUE_FIRST + uniqindex, numplrs, level);
    unsigned flags = uniqMonData[uniqindex].mUnqFlags;
    if (minion) {
        int mtidx = AddMonsterType(uniqMonData[uniqindex].muType, FALSE);
        PlaceGroup(mtidx, MON_PACK_SIZE - 1, flags, mnum);
        memcpy(&monsters[mnum], &monsters[mnum + 1], sizeof(MonsterStruct));
    }
}
