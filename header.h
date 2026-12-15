#pragma once
#include<stdio.h>
#include<stdint.h>
#include<stdlib.h>
#include<time.h>

enum Difficulty { NORMAL, EASY, PRACTICE, EXPERT, TACTICAL, LEVELS };
enum { DEFAULT_ROLLOUTS = 12, MAX_ROLLOUTS = 64 };

typedef struct {
    uint8_t difficulty, players, demo, trace;
    uint8_t expert_seat, rollouts, ai_stats;
    uint32_t seed;
} game_setting;

typedef struct _sList
{
    int32_t             size;
    
    struct _sListNode   *pHead;
    struct _sListNode   *pTail;
} sList;

typedef struct _sListNode
{
    int32_t             data;
    struct _sListNode   *pNext;
} sListNode;
typedef enum Card
{
	INDIGO_PLANT,
	SUGAR_MILL,
	TOBACCO_STORAGE,
	COFFEE_ROASTER,
	SILVER_SMELTER,
	TOWER,
	CHAPEL,
	SMITHY,
	POOR_HOUSE,
	BLACK_MARKET,
	CRANE,
	CARPENTER,
	QUARRY,
	WELL,
	AQUEDUCT,
	MARKET_STAND,
	MARKET_HALL,
	TRADING_POST,
	ARCHIVE,
	PREFECTURE,
	GOLD_MINE,
	LIBRARY,
	STATUE,
	VICTORY_COLUMN,
	HERO,
	GUILD_HALL,
	CITY_HALL,
	TRIUMPHAL_ARCH,
	PALACE
}card;

typedef enum Roles
{
	BUILDER,
	COUNCILLOR,
	PRODUCER,
	PROSPECTOR,
	TRADER,
	
}roles;

int32_t initList( sList *pList );
void delAllNode(sList *pList);
int32_t addNode(sList *pList, int32_t val);
int32_t getMax(sList *pList);
int32_t getMin(sList *pList);
int32_t delNode( sList *pList, int32_t val );
int32_t getListSize( sList *pList );
int32_t printList( sList *pList );

void clear_screen(void);
void wait_key(void);
void main_menu(void);
void setting(game_setting *);
void intro(void);
void bye(void);
void shuffle(int32_t [], int32_t, uint8_t);
uint32_t count_points(const int32_t *, const int8_t *, int32_t);
void print_hand(const sList *, const uint8_t *);
