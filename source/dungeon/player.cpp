/**
 * @file player.cpp
 *
 * Implementation of player functionality, leveling, actions, creation, loading, etc.
 */
#include "all.h"
#include <time.h>

#include <QApplication>
#include <QMessageBox>

DEVILUTION_BEGIN_NAMESPACE

int mypnum = 0;
PlayerStruct players[MAX_PLRS];
/** The current player while processing the players. */
static BYTE gbGameLogicPnum;

/* Data related to the player-animation types. */
static const PlrAnimType PlrAnimTypes[NUM_PGTS] = {
	// clang-format off
	{ "ST", PGX_STAND },     // PGT_STAND_TOWN
	{ "AS", PGX_STAND },     // PGT_STAND_DUNGEON
	{ "WL", PGX_WALK },      // PGT_WALK_TOWN
	{ "AW", PGX_WALK },      // PGT_WALK_DUNGEON
	{ "AT", PGX_ATTACK },    // PGT_ATTACK
	{ "FM", PGX_FIRE },      // PGT_FIRE
	{ "LM", PGX_LIGHTNING }, // PGT_LIGHTNING
	{ "QM", PGX_MAGIC },     // PGT_MAGIC
	{ "BL", PGX_BLOCK },     // PGT_BLOCK
	{ "HT", PGX_GOTHIT },    // PGT_GOTHIT
	{ "DT", PGX_DEATH },     // PGT_DEATH
	// clang-format on
};
/**
 * Specifies the number of frames of each animation for each player class.
   STAND, WALK, ATTACK, SPELL, BLOCK, GOTHIT, DEATH
 */
static const BYTE PlrGFXAnimLens[NUM_CLASSES][NUM_PLR_ANIMS] = {
	// clang-format off
	{ 10, 8, 16, 20, 2, 6, 20 },
	{  8, 8, 18, 16, 4, 7, 20 },
	{  8, 8, 16, 12, 6, 8, 20 },
#ifdef HELLFIRE
	{  8, 8, 16, 18, 3, 6, 20 },
#endif
	// clang-format on
};
/** Specifies the frame of attack and spell animation for which the action is triggered, for each player class. */
static const BYTE PlrActFrames[NUM_CLASSES][NUM_WANIM_IDS] = {
	// clang-format off
	{ 10, 10, 10, 10, 12, 11, 10, 10, 12 },
	{ 11, 11, 11, 11,  8, 14, 11, 11, 12 },
	{ 13, 10, 13, 13, 17, 17, 13, 13, 13 },
#ifdef HELLFIRE
	{  8,  8, 13, 13, 15, 15, 13, 13,  9 },
#endif
	// clang-format on
};
static const BYTE PlrSplFrames[NUM_CLASSES] = {
	// clang-format off
	15,
	13,
	 9,
#ifdef HELLFIRE
	14,
#endif
	// clang-format on
};
/** Specifies the length of a frame for each animation (player_graphic_idx). */
const BYTE PlrAnimFrameLens[NUM_PGXS] = { 4, 1, 1, 1, 1, 1, 3, 1, 2 };

/** Maps from player_class to starting stat in strength. */
const int StrengthTbl[NUM_CLASSES] = {
	// clang-format off
	20,
	15,
	10,
#ifdef HELLFIRE
	20,
#endif
	// clang-format on
};
/** Maps from player_class to starting stat in magic. */
const int MagicTbl[NUM_CLASSES] = {
	// clang-format off
	10,
	20,
	30,
#ifdef HELLFIRE
	15,
#endif
	// clang-format on
};
/** Maps from player_class to starting stat in dexterity. */
const int DexterityTbl[NUM_CLASSES] = {
	// clang-format off
	20,
	25,
	20,
#ifdef HELLFIRE
	20,
#endif
	// clang-format on
};
/** Maps from player_class to starting stat in vitality. */
const int VitalityTbl[NUM_CLASSES] = {
	// clang-format off
	30,
	20,
	20,
#ifdef HELLFIRE
	25,
#endif
	// clang-format on
};
const BYTE Abilities[NUM_CLASSES] = {
	SPL_REPAIR, SPL_DISARM, SPL_RECHARGE,
#ifdef HELLFIRE
	SPL_WHITTLE,
#endif
};

/** Specifies the experience point limit of each player level. */
const unsigned PlrExpLvlsTbl[MAXCHARLEVEL + 1] = {
	0,
	2000,
	4620,
	8040,
	12489,
	18258,
	25712,
	35309,
	47622,
	63364,
	83419,
	108879,
	141086,
	181683,
	231075,
	313656,
	424067,
	571190,
	766569,
	1025154,
	1366227,
	1814568,
	2401895,
	3168651,
	4166200,
	5459523,
	7130496,
	9281874,
	12042092,
	15571031,
	20066900,
	25774405,
	32994399,
	42095202,
	53525811,
	67831218,
	85670061,
	107834823,
	135274799,
	169122009,
	210720231,
	261657253,
	323800420,
	399335440,
	490808349,
	601170414,
	733825617,
	892680222,
	1082908612,
	1310707109,
	1583495809
};

/** Specifies the experience point limit of skill-level. */
const unsigned SkillExpLvlsTbl[MAXSPLLEVEL + 1] = {
	8040,
	25712,
	63364,
	141086,
	313656,
	766569,
	1814568,
	4166200,
	9281874,
	20066900,
	42095202,
	85670061,
	169122009,
	323800420,
	601170414,
	1082908612,
};

static void SetPlrAnims(int pnum)
{
	int pc, gn;

	dev_assert((unsigned)pnum < MAX_PLRS, "SetPlrAnims: illegal player %d", pnum);

	pc = plr._pClass;
	gn = plr._pgfxnum & 0xF;

	plr._pAFNum = PlrActFrames[pc][gn];
	plr._pSFNum = PlrSplFrames[pc];
}

/**
 * @param c plr_classes value
 */
void CreatePlayer(int pnum, const _uiheroinfo& heroinfo)
{
	int val, hp, mana;
	// int pnum = 0;

	memset(&plr, 0, sizeof(PlayerStruct));
	SetRndSeed(time(NULL));

	plr._pLevel = heroinfo.hiLevel;
	plr._pClass = heroinfo.hiClass;
	plr._pBuildType = heroinfo.hiBuild;
	//plr._pRank = heroinfo.hiRank;
	copy_cstr(plr._pName, heroinfo.hiName);

	val = heroinfo.hiStrength;
	//plr._pStrength = val;
	plr._pBaseStr = val;

	val = heroinfo.hiDexterity;
	//plr._pDexterity = val;
	plr._pBaseDex = val;

	val = heroinfo.hiVitality;
	//plr._pVitality = val;
	plr._pBaseVit = val;

	hp = val << (6 + 1);
	/*plr._pHitPoints = plr._pMaxHP =*/ plr._pHPBase = plr._pMaxHPBase = hp;

	val = heroinfo.hiMagic;
	//plr._pMagic = val;
	plr._pBaseMag = val;

	mana = val << (6 + 1);
	/*plr._pMana = plr._pMaxMana =*/ plr._pManaBase = plr._pMaxManaBase = mana;

	//plr._pNextExper = PlrExpLvlsTbl[1];
	plr._pLightRad = 10;

	//plr._pMainSkill = { { SPL_ATTACK, SPLFROM_ABILITY } , { SPL_WALK, SPLFROM_ABILITY } };
	//plr._pAltSkill = { { SPL_NULL, 0 } , SPL_NULL, 0 } };
	static_assert((int)SPL_NULL == 0, "CreatePlayer fails to initialize the skillhotkeys I.");
	static_assert(offsetof(PlayerStruct, _pAltSkillSwapKey) - offsetof(PlayerStruct, _pSkillHotKey) == sizeof(plr._pSkillHotKey) + sizeof(plr._pAltSkillHotKey) + sizeof(plr._pSkillSwapKey),
		"CreatePlayer fails to initialize the skillhotkeys II.");
	static_assert(offsetof(PlayerStruct, _pAltSkillHotKey) > offsetof(PlayerStruct, _pSkillHotKey) && offsetof(PlayerStruct, _pAltSkillHotKey) < offsetof(PlayerStruct, _pAltSkillSwapKey),
		"CreatePlayer fails to initialize the skillhotkeys III.");
	static_assert(offsetof(PlayerStruct, _pSkillSwapKey) > offsetof(PlayerStruct, _pSkillHotKey) && offsetof(PlayerStruct, _pSkillSwapKey) < offsetof(PlayerStruct, _pAltSkillSwapKey),
		"CreatePlayer fails to initialize the skillhotkeys IV.");
	memset(plr._pSkillHotKey, 0, offsetof(PlayerStruct, _pAltSkillSwapKey) - offsetof(PlayerStruct, _pSkillHotKey) + sizeof(plr._pAltSkillSwapKey));

	if (plr._pClass == PC_SORCERER) {
		plr._pSkillLvlBase[SPL_FIREBOLT] = 2;
		plr._pSkillExp[SPL_FIREBOLT] = SkillExpLvlsTbl[1];
		plr._pMemSkills = SPELL_MASK(SPL_FIREBOLT);
	}

	CreatePlrItems(pnum);

	// TODO: at the moment player is created and right after that unpack is called
	//  this makes the two calls below unnecessary, but CreatePlayer would be more
	//  complete if these are enabled...
	//InitPlayer(pnum);
	//CalcPlrInv(pnum, false);

	//SetRndSeed(0);
}

/*
 * Initialize player fields at startup(unpack).
 *  - calculate derived values
 */
void InitPlayer(int pnum)
{
	dev_assert((unsigned)pnum < MAX_PLRS, "InitPlayer: illegal player %d", pnum);
	
	// calculate derived values
	CalculateGold(pnum);

	plr._pNextExper = PlrExpLvlsTbl[plr._pLevel];
}

static std::pair<int, int> PlrAnimAdd(int pnum, int step)
{
	unsigned animFrame = plr._pAnimFrameNum;
	unsigned prevFrame = animFrame, lastFrame;
	animFrame += step;
	lastFrame = animFrame;
	// check for overflow
	if ((animFrame >> PLR_ANIM_SHIFT) > plr._pAnimLen) {
		animFrame -= plr._pAnimLen << PLR_ANIM_SHIFT;
	}
	plr._pAnimFrameNum = animFrame;
	prevFrame >>= PLR_ANIM_SHIFT;
	lastFrame >>= PLR_ANIM_SHIFT;
	// return the affected frame range (ignoring overflow)
	return std::pair<int, int>(prevFrame, lastFrame);
}

static void NewPlrAnim(int pnum, unsigned animIdx) //, int dir)
{
	PlrAnimStruct* anim;

	anim = &plr._pAnims[animIdx];

	// plr._pdir = dir;
	// plr._pAnimData = anim->paAnimData[dir];
	plr._pAnimLen = anim->paFrames;
	plr._pAnimFrameNum = (1 << PLR_ANIM_SHIFT) + (1 << PLR_ANIM_SHIFT) / 2; // start with 1.5 frame for better rounding
	// plr._pAnimWidth = anim->paAnimWidth;
	// plr._pAnimXOffset = (anim->paAnimWidth - TILE_WIDTH) >> 1;
}

static void StartWalk(int pnum, int dir)
{
	int animlen, vel, xvel, yvel;

	vel = plr._pMaxVelo;

	xvel = offset_x[dir] * vel;
	yvel = offset_y[dir] * vel;

	animlen = DUN_WIDTH / vel;
	// if (offset_x[dir] * offset_y[dir] != 0) {
	if (!(dir & 1)) {
		xvel = xvel * 181 / 256;
		yvel = yvel * 181 / 256;
		animlen = ((unsigned)animlen * 362 + 128) / 256;
	}
	plr._pVar2 = xvel * animlen; // WALK_XDIST
	plr._pVar3 = yvel * animlen; // WALK_YDIST
#if 0
	// make the first step (to keep it in sync with MonStartWalk)
	plr._ppos.x += xvel;
	plr._ppos.y += yvel;
#endif
	plr._pVar6 = plr._pVar4 = xvel; // WALK_XVEL_MAX, WALK_XVEL : velocity of the player in the X-direction
	plr._pVar7 = plr._pVar5 = yvel; // WALK_YVEL_MAX, WALK_YVEL : velocity of the player in the Y-direction
#if 0
	plr._pVar8 = (unsigned)vel / ((DUN_WIDTH * PlrAnimFrameLens[PGX_WALK] / PLR_WALK_ANIMLEN) >> PLR_ANIM_SHIFT); // WALK_ANIM_ADD
#endif
	// plr._pmode = PM_WALK;

	NewPlrAnim(pnum, PGX_WALK); //, dir);
}

static void PlrChangeOffset(int pnum)
{
	int xoff = plr._pVar4; // WALK_XVEL
	int yoff = plr._pVar5; // WALK_YVEL
#if 0
	plr._ppos.x += xoff;
	plr._ppos.y += yoff;
#endif
	plr._pVar2 -= xoff; // WALK_XDIST
	plr._pVar3 -= yoff; // WALK_YDIST
#if 0
	plr._pVar4 = plr._pVar6; // WALK_XVEL <- WALK_XVEL_MAX
	plr._pVar5 = plr._pVar7; // WALK_YVEL <- WALK_YVEL_MAX

	UpdateScrollInfo(pnum);

	ChangeLightXY(plr._plid, plr._ppos);
	ChangeVisionXY(plr._pvid, plr._ppos);
#endif
}

static bool PlrDoWalk(int pnum)
{
#if 0
	std::pair<int, int> frameRange = PlrAnimAdd(pnum, plr._pVar8); // WALK_ANIM_ADD
	for (int i = frameRange.first + 1; i <= frameRange.second; i++) {
		if ((i & 3) == 3) {
			PlayWalkSfx(pnum);
			break;
		}
	}
#endif
	PlrChangeOffset(pnum);

	if (plr._pVar2 != 0 || plr._pVar3 != 0) { // WALK_XDIST, WALK_YDIST
		return false;
	}
	return true;
#if 0
	PlrPlace(pnum, plr._ppos);

	if (plr._pDestAction != ACTION_NONE) {
		// assert(plr._pmode == PM_WALK);
		plr._pVar1 = PM_WALK; // STAND_PREV_MODE
		plr._pmode = PM_STAND;
	} else {
		//PlrStartStand(pnum);
		StartStand(pnum);
		//ClearPlrPVars(pnum);
	}
#endif
}

int GetWalkSpeedInTicks(int pnum)
{
	gbGameLogicProgress = GLP_NONE;
	gbGameLogicPnum = pnum;

	SetPlrAnims(pnum);

	StartWalk(pnum, DIR_S);

	int result = 0;
	while (true) {
		if (!PlrDoWalk(pnum)) {
			result++;
			continue;
		}
		break;
	}
	return result;
}

static void StartAttack(int pnum)
{
	int sn, ss;

	sn = plr._pDestParam3;
	ss = plr._pIBaseAttackSpeed;
	if (sn == SPL_WHIPLASH) {
		ss += 3;
		if (ss > 4)
			ss = 4;
	} else if (sn == SPL_WALLOP) {
		ss -= 3;
	}

	// plr._pmode = PM_ATTACK;
	plr._pVar4 = (32 + ss * 3) * (1 << PLR_ANIM_SHIFT) / (PlrAnimFrameLens[PGX_ATTACK] * 32); // ATTACK_ANIM_ADD
	// plr._pVar5 = sn; // ATTACK_SKILL
	plr._pVar7 = 0;  // ATTACK_ACTION_PROGRESS : 'flags' of sfx and hit

	NewPlrAnim(pnum, PGX_ATTACK); //, dir);
}

static bool PlrDoAttack(int pnum)
{
	unsigned animFrame = PlrAnimAdd(pnum, plr._pVar4).second; // ATTACK_ANIM_ADD
	return animFrame > plr._pAnimLen;
#if 0
	if (animFrame < plr._pAFNum - 1)
		return;

	if (plr._pVar7 == 0) { // ATTACK_ACTION_PROGRESS
		plr._pVar7 = 1;
		PlaySfxLocN(PS_SWING, plr._ppos, 2);
	}
	if (animFrame == plr._pAFNum - 1) {
		return;
	}
	if (plr._pVar7 == 1) {
		plr._pVar7 = 2;
		PlrTryHit(pnum);

		// return early if the weapon is lost or triggered a got-hit/death animation
		if (plr._pmode != PM_ATTACK) {
			return;
		}
	}
	if (animFrame <= plr._pAnimLen) {
		if (animFrame > plr._pAFNum
		 && (plr._pDestAction == ACTION_ATTACK
		  || plr._pDestAction == ACTION_ATTACKMON
		  || plr._pDestAction == ACTION_ATTACKPLR
		  || (plr._pDestAction == ACTION_OPERATE && objects[plr._pDestParam4]._oBreak != OBM_UNBREAKABLE))) {
			// assert(plr._pmode == PM_ATTACK);
			plr._pVar1 = PM_ATTACK; // STAND_PREV_MODE
			plr._pmode = PM_STAND;
		}
	} else {
		//PlrStartStand(pnum);
		StartStand(pnum);
		//ClearPlrPVars(pnum);
	}
#endif
}

int GetAttackSpeedInTicks(int pnum, int sn)
{
	gbGameLogicProgress = GLP_NONE;
	gbGameLogicPnum = pnum;

	SetPlrAnims(pnum);

	plr._pDestParam3 = sn;

	StartAttack(pnum);

	int result = 0;
	while (true) {
		if (!PlrDoAttack(pnum)) {
			result++;
			continue;
		}
		break;
	}
	return result;
}

static void StartSpell(int pnum)
{
	int animIdx, ss;
	const SpellData* sd;

	ss = plr._pIBaseCastSpeed;

	plr._pVar4 = (32 + ss * 3) * (1 << PLR_ANIM_SHIFT) / (PlrAnimFrameLens[PGX_MAGIC] * 32); // SPELL_ANIM_ADD
	plr._pVar5 = plr._pDestParam3; // SPELL_NUM : the spell to be cast
	// plr._pVar6 = plr._pDestParam4; // SPELL_LEVEL
	plr._pVar7 = FALSE;            // SPELL_ACTION_PROGRESS : 'flag' of cast
	// plr._pmode = PM_SPELL;

	sd = &spelldata[plr._pVar5]; // SPELL_NUM
	animIdx = PGX_FIRE + sd->sType - STYPE_FIRE;

	NewPlrAnim(pnum, animIdx); //, plr._pdir);
}

static bool PlrDoSpell(int pnum)
{
	unsigned animFrame = PlrAnimAdd(pnum, plr._pVar4).second; // SPELL_ANIM_ADD
	return animFrame > plr._pAnimLen;
#if 0
	if (animFrame < plr._pSFNum)
		return false;
    return true;
	if (!plr._pVar7) { // SPELL_ACTION_PROGRESS
		plr._pVar7 = TRUE;
		const POS32 dp = { plr._pVar1, plr._pVar2 }; // SPELL_TARGET_X, SPELL_TARGET_Y
		AddMissile(plr._ppos, dp, plr._pdir,
			spelldata[plr._pVar5].sMissile, MST_PLAYER, pnum, plr._pVar6); // SPELL_NUM, SPELL_LEVEL
		// return early if the player is teleported or triggered a (charge) animation
		if (plr._pmode != PM_SPELL) {
			return;
		}
	}
	if (animFrame <= plr._pAnimLen) {
		if (animFrame > plr._pSFNum
		 && (plr._pDestAction == ACTION_SPELL
		  || plr._pDestAction == ACTION_SPELLMON
		  || plr._pDestAction == ACTION_SPELLPLR)) {
			// assert(plr._pmode == PM_SPELL);
			plr._pVar1 = PM_SPELL; // STAND_PREV_MODE
			plr._pmode = PM_STAND;
		}
	} else {
		//PlrStartStand(pnum);
		StartStand(pnum);
		//ClearPlrPVars(pnum);
	}
#endif
}

int GetCastSpeedInTicks(int pnum, int sn)
{
	gbGameLogicProgress = GLP_NONE;
	gbGameLogicPnum = pnum;

	SetPlrAnims(pnum);

	plr._pDestParam3 = sn;

	StartSpell(pnum);

	int result = 0;
	while (true) {
		if (!PlrDoSpell(pnum)) {
			result++;
			continue;
		}
		break;
	}
	return result;
}

static void PlrStartGetHit(int pnum) // , int dir)
{
	int ss;

	NewPlrAnim(pnum, PGX_GOTHIT); //, dir);

	ss = plr._pIRecoverySpeed;

	// plr._pmode = PM_GOTHIT;
	plr._pVar4 = (64 + ss * 11) * (1 << PLR_ANIM_SHIFT) / (PlrAnimFrameLens[PGX_GOTHIT] * 64); // GOTHIT_ANIM_ADD
	plr._pVar8 = 0; // GOTHIT_TICK
}

static bool PlrDoGotHit(int pnum)
{
	unsigned animFrame = PlrAnimAdd(pnum, plr._pVar4).second; // GOTHIT_ANIM_ADD
	return animFrame > plr._pAnimLen;
#if 0
	if (animFrame <= plr._pAnimLen)
		return;
	//PlrStartStand(pnum);
	StartStand(pnum);
	//ClearPlrPVars(pnum);
	if (random_(3, 4) != 0) {
		ArmorDur(pnum);
	}
#endif
}

int GetRecoverySpeedInTicks(int pnum)
{
	gbGameLogicProgress = GLP_NONE;
	gbGameLogicPnum = pnum;

	SetPlrAnims(pnum);

	PlrStartGetHit(pnum);

	int result = 0;
	while (true) {
		if (!PlrDoGotHit(pnum)) {
			result++;
			continue;
		}
		break;
	}
	return result;
}

int GetChargeSpeed(int pnum)
{
	int result = 2;
	if (plr._pIWalkSpeed != 0) {
		if (plr._pIWalkSpeed == 3) {
			// ISPL_FASTESTWALK
			result = 4;
		} else {
			// (ISPL_FASTERWALK | ISPL_FASTWALK)
			result = 3;
		}
	}
	return result;
}

void GetMonByPlrDamage(int pnum, int sn, int sl, const MonsterStruct *mon, int *mindam, int *maxdam)
{
	int mind, maxd, damsl, dambl, dampc;
	bool tmac;

	mind = 0;
	maxd = 0;
	tmac = (plr._pIFlags & ISPL_PENETRATE_PHYS) != 0;
	damsl = plr._pISlMaxDam;
	if (damsl != 0) {
		maxd += CalcMonsterDam(mon->_mMagicRes, MISR_SLASH, damsl, tmac);
		mind += CalcMonsterDam(mon->_mMagicRes, MISR_SLASH, plr._pISlMinDam, tmac);
	}
	dambl = plr._pIBlMaxDam;
	if (dambl != 0) {
		maxd += CalcMonsterDam(mon->_mMagicRes, MISR_BLUNT, dambl, tmac);
		mind += CalcMonsterDam(mon->_mMagicRes, MISR_BLUNT, plr._pIBlMinDam, tmac);
	}
	dampc = plr._pIPcMaxDam;
	if (dampc != 0) {
		maxd += CalcMonsterDam(mon->_mMagicRes, MISR_PUNCTURE, dampc, tmac);
		mind += CalcMonsterDam(mon->_mMagicRes, MISR_PUNCTURE, plr._pIPcMinDam, tmac);
	}

	// tmp = sn == SPL_SWIPE ? 800 : 200;
	// if (random_low(6, tmp) < plr._pICritChance) {
	//	dam <<= 1;
	// }

	switch (sn) {
	case SPL_ATTACK:
		break;
	case SPL_SWIPE:
		mind = (mind * (48 + sl)) >> 6;
		maxd = (maxd * (48 + sl)) >> 6;
		break;
	case SPL_WALLOP:
		mind = (mind * (112 + sl)) >> 6;
		maxd = (maxd * (112 + sl)) >> 6;
		break;
	case SPL_WHIPLASH:
		mind = (mind * (24 + sl)) >> 6;
		maxd = (maxd * (24 + sl)) >> 6;
		break;
	default:
		QMessageBox::critical(nullptr, "Error", QApplication::tr("Unhandled h2h skill %1 in GetMonByPlrDamage.").arg(sn));
		ASSUME_UNREACHABLE
		break;
	}
#if 0
	if (plr._pILifeSteal != 0) {
		skdam = (dam * plr._pILifeSteal) >> 7;
		PlrIncHp(pnum, skdam);
	}
	if (plr._pIManaSteal != 0) {
		skdam = (dam * plr._pIManaSteal) >> 7;
		PlrIncMana(pnum, skdam);
	}
#endif
	int fdam = plr._pIFMaxDam;
	if (fdam != 0) {
		maxd += CalcMonsterDam(mon->_mMagicRes, MISR_FIRE, fdam, false);
		mind += CalcMonsterDam(mon->_mMagicRes, MISR_FIRE, plr._pIFMinDam, false);
	}
	int ldam = plr._pILMaxDam;
	if (ldam != 0) {
		maxd += CalcMonsterDam(mon->_mMagicRes, MISR_LIGHTNING, ldam, false);
		mind += CalcMonsterDam(mon->_mMagicRes, MISR_LIGHTNING, plr._pILMinDam, false);
	}
	int mdam = plr._pIMMaxDam;
	if (mdam != 0) {
		maxd += CalcMonsterDam(mon->_mMagicRes, MISR_MAGIC, mdam, false);
		mind += CalcMonsterDam(mon->_mMagicRes, MISR_MAGIC, plr._pIMMinDam, false);
	}
	int adam = plr._pIAMaxDam;
	if (adam != 0) {
		maxd += CalcMonsterDam(mon->_mMagicRes, MISR_ACID, adam, false);
		mind += CalcMonsterDam(mon->_mMagicRes, MISR_ACID, plr._pIAMinDam, false);
	}

	// dam += AddElementalExplosion(fdam, ldam, mdam, adam, true, mnum);

	mind >>= 6;
	maxd >>= 6;

	*mindam = mind;
	*maxdam = maxd;
}

void GetPlrByPlrDamage(int offp, int sn, int sl, int pnum, int *mindam, int *maxdam)
{
	int mind, maxd, damsl, dambl, dampc;

	mind = 0;
	maxd = 0;
	damsl = plx(offp)._pISlMaxDam;
	if (damsl != 0) {
		maxd += CalcPlrDam(pnum, MISR_SLASH, damsl);
		mind += CalcPlrDam(pnum, MISR_SLASH, plx(offp)._pISlMinDam);
	}
	dambl = plx(offp)._pIBlMaxDam;
	if (dambl != 0) {
		maxd += CalcPlrDam(pnum, MISR_BLUNT, dambl);
		mind += CalcPlrDam(pnum, MISR_BLUNT, plx(offp)._pIBlMinDam);
	}
	dampc = plx(offp)._pIPcMaxDam;
	if (dampc != 0) {
		maxd += CalcPlrDam(pnum, MISR_PUNCTURE, dampc);
		mind += CalcPlrDam(pnum, MISR_PUNCTURE, plx(offp)._pIPcMinDam);
	}

	// tmp = sn == SPL_SWIPE ? 800 : 200;
	// if (random_low(6, tmp) < plx(offp)._pICritChance) {
	// 	dam <<= 1;
	// }

	switch (sn) {
	case SPL_ATTACK:
		break;
	case SPL_SWIPE:
		mind = (mind * (48 + sl)) >> 6;
		maxd = (maxd * (48 + sl)) >> 6;
		break;
	case SPL_WALLOP:
		mind = (mind * (112 + sl)) >> 6;
		maxd = (maxd * (112 + sl)) >> 6;
		break;
	case SPL_WHIPLASH:
		mind = (mind * (24 + sl)) >> 6;
		maxd = (maxd * (24 + sl)) >> 6;
		break;
	default:
        QMessageBox::critical(nullptr, "Error", QApplication::tr("Unhandled h2h skill %1 in GetPlrByPlrDamage.").arg(sn));
		ASSUME_UNREACHABLE
		break;
	}

	mind -= plr._pIAbsPhyHit;
	maxd -= plr._pIAbsPhyHit;
	if (mind < 0)
		mind = 0;
	if (maxd < 0)
		maxd = 0;
	mind -= plr._pIAbsAnyHit;
	maxd -= plr._pIAbsAnyHit;
	// if (dam > 0 && plx(offp)._pILifeSteal != 0) {
	//	PlrIncHp(offp, (dam * plx(offp)._pILifeSteal) >> 7);
	// }

	int fdam = plx(offp)._pIFMaxDam;
	if (fdam != 0) {
		maxd += CalcPlrDam(pnum, MISR_FIRE, fdam);
		mind += CalcPlrDam(pnum, MISR_FIRE, plx(offp)._pIFMinDam);
	}
	int ldam = plx(offp)._pILMaxDam;
	if (ldam != 0) {
		maxd += CalcPlrDam(pnum, MISR_LIGHTNING, ldam);
		mind += CalcPlrDam(pnum, MISR_LIGHTNING, plx(offp)._pILMinDam);
	}
	int mdam = plx(offp)._pIMMaxDam;
	if (mdam != 0) {
		maxd += CalcPlrDam(pnum, MISR_LIGHTNING, mdam);
		mind += CalcPlrDam(pnum, MISR_LIGHTNING, plx(offp)._pIMMinDam);
	}
	int adam = plx(offp)._pIAMaxDam;
	if (adam != 0) {
		maxd += CalcPlrDam(pnum, MISR_ACID, adam);
		mind += CalcPlrDam(pnum, MISR_ACID, plx(offp)._pIAMinDam);
	}
	//if ((fdam | ldam | mdam | adam) != 0) {
	//	dam += AddElementalExplosion(fdam, ldam, mdam, adam, false, pnum);
	//}
	if (mind <= 0) {
		mind = 1;
	}
	if (maxd <= 0) {
		maxd = 1;
	}

	mind >>= 6;
	maxd >>= 6;

	*mindam = mind;
	*maxdam = maxd;
}

void IncreasePlrStr(int pnum)
{
	int dv, v;

	dev_assert((unsigned)pnum < MAX_PLRS, "IncreasePlrStr: illegal player %d", pnum);
	if (plr._pStatPts <= 0)
		return;
	plr._pStatPts--;
	// calculate the delta
	dv = plr._pBaseStr - StrengthTbl[plr._pClass];

	dv *= 2;
	v = plr._pBuildType._pbStr;

	if (v != 0 && dv % v != 0)
		dv++; // value was rounded down last time -> increment it to round up now

	dv += v;
	// str = base strength + (bt.str * inc) / 2
	v = StrengthTbl[plr._pClass] + dv / 2u;

	//plr._pStrength = v;
	plr._pBaseStr = v;

	CalcPlrInv(pnum, true);
}

void IncreasePlrMag(int pnum)
{
	int dv, v, ms;

	dev_assert((unsigned)pnum < MAX_PLRS, "IncreasePlrMag: illegal player %d", pnum);
	if (plr._pStatPts <= 0)
		return;
	plr._pStatPts--;
	// calculate the delta
	dv = plr._pBaseMag - MagicTbl[plr._pClass];

	dv *= 2;
	v = plr._pBuildType._pbMag;

	if (v != 0 && dv % v != 0)
		dv++; // value was rounded down last time -> increment it to round up now

	dv += v;
	// mag = base magic + (bt.mag * inc) / 2
	v = MagicTbl[plr._pClass] + dv / 2u;

	//plr._pMagic = v;
	dv = v - plr._pBaseMag;
	plr._pBaseMag = v;

	ms = dv << (6 + 1);

	plr._pMaxManaBase += ms;
	//plr._pMaxMana += ms;
	//if (!(plr._pIFlags & ISPL_NOMANA)) {
		plr._pManaBase += ms;
		//plr._pMana += ms;
	//}

	CalcPlrInv(pnum, true);
}

void IncreasePlrDex(int pnum)
{
	int dv, v;

	dev_assert((unsigned)pnum < MAX_PLRS, "IncreasePlrDex: illegal player %d", pnum);
	if (plr._pStatPts <= 0)
		return;
	plr._pStatPts--;
	// calculate the delta
	dv = plr._pBaseDex - DexterityTbl[plr._pClass];

	dv *= 2;
	v = plr._pBuildType._pbDex;

	if (v != 0 && dv % v != 0)
		dv++; // value was rounded down last time -> increment it to round up now

	dv += v;
	// dex = base dexterity + (bt.dex * inc) / 2
	v = DexterityTbl[plr._pClass] + dv / 2u;

	//plr._pDexterity = v;
	plr._pBaseDex = v;

	CalcPlrInv(pnum, true);
}

void IncreasePlrVit(int pnum)
{
	int dv, v, ms;

	dev_assert((unsigned)pnum < MAX_PLRS, "IncreasePlrVit: illegal player %d", pnum);
	if (plr._pStatPts <= 0)
		return;
	plr._pStatPts--;
	// calculate the delta
	dv = plr._pBaseVit - VitalityTbl[plr._pClass];

	dv *= 2;
	v = plr._pBuildType._pbVit;

	if (v != 0 && dv % v != 0)
		dv++; // value was rounded down last time -> increment it to round up now

	dv += v;
	// vit = base vitality + (bt.vit * inc) / 2
	v = VitalityTbl[plr._pClass] + dv / 2u;

	//plr._pVitality = v;
	dv = v - plr._pBaseVit;
	plr._pBaseVit = v;

	ms = dv << (6 + 1);

	plr._pHPBase += ms;
	plr._pMaxHPBase += ms;
	//plr._pHitPoints += ms;
	//plr._pMaxHP += ms;

	CalcPlrInv(pnum, true);
}

void DecreasePlrMaxHp(int pnum)
{
	int tmp;
	dev_assert((unsigned)pnum < MAX_PLRS, "DecreasePlrMaxHp: illegal player %d", pnum);
	if (plr._pMaxHPBase > (1 << 6) && plr._pMaxHP > (1 << 6)) {
		tmp = plr._pMaxHP - (1 << 6);
		plr._pMaxHP = tmp;
		if (plr._pHitPoints > tmp) {
			plr._pHitPoints = tmp;
		}
		tmp = plr._pMaxHPBase - (1 << 6);
		plr._pMaxHPBase = tmp;
		if (plr._pHPBase > tmp) {
			plr._pHPBase = tmp;
		}
	}
}

void RestorePlrHpVit(int pnum)
{
	int hp;

	dev_assert((unsigned)pnum < MAX_PLRS, "RestorePlrHpVit: illegal player %d", pnum);
	// base hp
	hp = plr._pBaseVit << (6 + 1);

	// check the delta
	hp -= plr._pMaxHPBase;
	assert(hp >= 0);

	// restore the lost hp
	plr._pMaxHPBase += hp;
	//plr._pMaxHP += hp;

	// fill hp
	plr._pHPBase = plr._pMaxHPBase;
	//PlrFillHp(pnum);

	CalcPlrInv(pnum, true);
}

void DecreasePlrStr(int pnum)
{
	int dv, v;

	// calculate the delta
	dv = plr._pBaseStr - StrengthTbl[plr._pClass];
	if (dv <= 0)
		return;

	dv *= 2;
	v = plr._pBuildType._pbStr;

	if (v != 0 && dv % v != 0)
		dv++; // value was rounded down last time -> increment it to round up now

	dv -= v;
	// vit = base strength + (bt.str * inc) / 2
	v = StrengthTbl[plr._pClass] + dv / 2u;

	//plr._pStrength = v;
	plr._pBaseStr = v;

	plr._pStatPts++;

	CalcPlrInv(pnum, true);
}

void DecreasePlrMag(int pnum)
{
	int dv, v, ms;

	// calculate the delta
	dv = plr._pBaseMag - MagicTbl[plr._pClass];
	if (dv <= 0)
		return;

	dv *= 2;
	v = plr._pBuildType._pbMag;

	if (v != 0 && dv % v != 0)
		dv++; // value was rounded down last time -> increment it to round up now

	dv -= v;
	// vit = base magic + (bt.mag * inc) / 2
	v = MagicTbl[plr._pClass] + dv / 2u;


	//plr._pMagic = v;
	dv = v - plr._pBaseMag;
	plr._pBaseMag = v;

	plr._pStatPts++;

	ms = dv << (6 + 1);

	plr._pMaxManaBase -= ms;
	//plr._pMaxMana -= ms;
	//if (!(plr._pIFlags & ISPL_NOMANA)) {
		plr._pManaBase -= ms;
		//plr._pMana -= ms;
	//}

	CalcPlrInv(pnum, true);
}

void DecreasePlrDex(int pnum)
{
	int dv, v;

	// calculate the delta
	dv = plr._pBaseDex - DexterityTbl[plr._pClass];
	if (dv <= 0)
		return;

	dv *= 2;
	v = plr._pBuildType._pbDex;

	if (v != 0 && dv % v != 0)
		dv++; // value was rounded down last time -> increment it to round up now

	dv -= v;
	// vit = base dexterity + (bt.dex * inc) / 2
	v = DexterityTbl[plr._pClass] + dv / 2u;

	//plr._pDexterity = v;
	plr._pBaseDex = v;

	plr._pStatPts++;

	CalcPlrInv(pnum, true);
}

void DecreasePlrVit(int pnum)
{
	int dv, v, ms;

	// calculate the delta
	dv = plr._pBaseVit - VitalityTbl[plr._pClass];
	if (dv <= 0)
		return;

	dv *= 2;
	v = plr._pBuildType._pbVit;

	if (v != 0 && dv % v != 0)
		dv++; // value was rounded down last time -> increment it to round up now

	dv -= v;
	// vit = base vitality + (bt.vit * inc) / 2
	v = VitalityTbl[plr._pClass] + dv / 2u;


	//plr._pVitality = v;
	dv = v - plr._pBaseVit;
	plr._pBaseVit = v;

	plr._pStatPts++;

	ms = dv << (6 + 1);

	plr._pHPBase -= ms;
	plr._pMaxHPBase -= ms;
	//plr._pHitPoints += ms;
	//plr._pMaxHP += ms;

	CalcPlrInv(pnum, true);
}


DEVILUTION_END_NAMESPACE
