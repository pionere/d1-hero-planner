/**
 * @file monster.h
 *
 * Interface of monster functionality, AI, actions, spawning, loading, etc.
 */
#ifndef __MONSTER_H__
#define __MONSTER_H__

#define OPPOSITE(x) (((x) + 4) & 7)

extern MonsterStruct monsters[MAXMONSTERS];
extern MapMonData mapMonTypes[MAX_LVLMTYPES];
// extern int nummtypes;

void SetMonsterPos(int mnum, POS32 pos);

void InitUniqMonster(int type, int numplrs, int level, bool minion);
void InitLvlMonster(int type, int numplrs, int level);

// void InitLvlMonsters();
// void GetLevelMTypes();
// void InitMonster(int mnum, int dir, int mtidx, int x, int y);

/* data */

extern const int offset_x[NUM_DIRS];
extern const int offset_y[NUM_DIRS];

#endif /* __MONSTER_H__ */
