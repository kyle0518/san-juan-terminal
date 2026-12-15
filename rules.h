#pragma once

#include "header.h"

enum { DECK_SIZE = 110, MAX_PLAYERS = 4, MAX_BUILDINGS = 12, CARD_TYPES = PALACE + 1 };

typedef struct {
    int32_t cards[DECK_SIZE];
    int32_t size, next;
    sList discard;
    uint32_t simulation_rng; // nonzero only inside an independent sampled world
} Supply;

typedef struct {
    sList hand;
    int32_t buildings[MAX_BUILDINGS], goods[MAX_BUILDINGS];
    int8_t ability[CARD_TYPES];
    int32_t built, chapel;
} Player;

typedef struct {
    game_setting settings;
    Player player[MAX_PLAYERS];
    Supply supply;
    int available[5];
    int governor, leader, market, round;
    int step, role, leader_bonus;
    int library_used[MAX_PLAYERS];
} Table;

// Plan the entire payment before moving a card. -1 means no replacement.
typedef struct {
    int building, replacement;
    int goods[2], goods_used;
    int cards[6], paid;
} BuildPlan;

extern const uint8_t cost[CARD_TYPES];
extern const uint8_t points[CARD_TYPES];
extern const uint8_t prices[5][5];
typedef struct {
    int printed, chapel, guild, city, arch, palace, total;
} Score;

Score score_breakdown(const Player *player);
void deck_inventory(int counts[CARD_TYPES]);
void sample_shuffle(int32_t *cards, int count, uint32_t *state);
int can_afford(const Player *p, int id, int bonus, int replace);
int eligible_good(const Player *p, int slot, roles role);
int finished(const Table *table);
int library_available(const Table *table);
void init_table(Table *table, game_setting settings);
void free_table(Table *table);
int draw_card(Supply *supply);
int deal(Supply *supply, sList *hand, int count);
int move_card(sList *from, sList *to, int id);
void move_all(sList *from, sList *to);
int card_at(const sList *list, int index);
int goods_count(const Player *p);
int empty_count(const Player *p);
int privilege(const Player *p, int leader, int library_active);
int action_limit(const Player *p, int bonus, card extra);
int building_cost(const Player *p, int building, int bonus, int replacement);
int apply_build(Player *p, Supply *supply, const BuildPlan *plan, int bonus);
int plan_cpu_build(const Player *p, int bonus, int difficulty, BuildPlan *plan);
int make_good(Player *p, Supply *supply, int index);
int sell_good(Player *p, Supply *supply, int index, int market);
int phase_reward(const Player *p, roles role, int count);
int mine_succeeds(const sList *drawn);
unsigned winner_mask(const Table *table);
int table_is_valid(const Table *table);
