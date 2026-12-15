#include <string.h>

#include "rules.h"

const uint8_t cost[CARD_TYPES] = {1,2,3,4,5,3,3,1,2,2,2,3,4,2,3,2,4,2,1,3,1,5,3,4,5,6,6,6,6};
const uint8_t points[CARD_TYPES] = {1,1,2,2,3,2,2,1,1,1,1,2,2,1,2,1,2,1,1,2,1,3,3,4,5,0,0,0,0};
const uint8_t prices[5][5] = {
    {1,1,1,2,2}, {1,1,2,2,2}, {1,1,2,2,3}, {1,2,2,2,3}, {1,2,2,3,3}
};

static const int32_t initial_deck[DECK_SIZE] = {
    INDIGO_PLANT,0,0,0,0,0,0,0,0,0,
    SUGAR_MILL,1,1,1,1,1,1,1,
    TOBACCO_STORAGE,2,2,2,2,2,2,2,
    COFFEE_ROASTER,3,3,3,3,3,3,3,
    SILVER_SMELTER,4,4,4,4,4,4,4,
    TOWER,5,5,
    CHAPEL,6,6,
    SMITHY,7,7,
    POOR_HOUSE,8,8,
    BLACK_MARKET,9,9,
    CRANE,10,10,
    CARPENTER,11,11,
    QUARRY,12,12,
    WELL,13,13,
    AQUEDUCT,14,14,
    MARKET_STAND,15,15,
    MARKET_HALL,16,16,
    TRADING_POST,17,17,
    ARCHIVE,18,18,
    PREFECTURE,19,19,
    GOLD_MINE,20,20,
    LIBRARY,21,21,
    STATUE,22,22,
    VICTORY_COLUMN,23,23,
    HERO,24,24,
    GUILD_HALL,25,
    CITY_HALL,26,
    TRIUMPHAL_ARCH,27,
    PALACE,28
};

static int valid_card(int id)
{
    return id >= 0 && id < CARD_TYPES;
}

// Reserve the opening plants only on the first deal. A discard pile of
// zero or one cards is already shuffled and must never spin waiting for a pair.
void shuffle(int32_t deck[], int32_t size, uint8_t reserved)
{
    for (int i = size - 1; i > reserved; i--) {
        int other = reserved + rand() % (i - reserved + 1);
        int32_t saved = deck[i];
        deck[i] = deck[other];
        deck[other] = saved;
    }
}

int draw_card(Supply *supply)
{
    if (supply->next == supply->size) {
        if (!supply->discard.size) return -1;
        supply->next = 0;
        supply->size = 0;
        for (sListNode *node = supply->discard.pHead; node; node = node->pNext) {
            supply->cards[supply->size++] = node->data;
        }
        delAllNode(&supply->discard);
        shuffle(supply->cards, supply->size, 0);
    }
    return supply->cards[supply->next++];
}

int deal(Supply *supply, sList *hand, int count)
{
    int drawn = 0;
    while (drawn < count) {
        int id = draw_card(supply);
        if (id == -1) break;
        addNode(hand, id);
        drawn++;
    }
    return drawn;
}

int card_at(const sList *list, int index)
{
    if (index < 0 || index >= list->size) return -1;
    const sListNode *node = list->pHead;
    while (index--) node = node->pNext;
    return node->data;
}

int move_card(sList *from, sList *to, int id)
{
    if (!valid_card(id) || delNode(from, id) != 0) return 0;
    addNode(to, id);
    return 1;
}

void move_all(sList *from, sList *to)
{
    if (from == to) return;
    while (from->pHead) move_card(from, to, from->pHead->data);
}

void init_table(Table *table, game_setting settings)
{
    *table = (Table){.settings = settings, .round = 1};
    Supply *supply = &table->supply;
    memcpy(supply->cards, initial_deck, sizeof(initial_deck));
    supply->size = DECK_SIZE;
    supply->next = settings.players;
    shuffle(supply->cards, supply->size, settings.players);
    table->market = rand() % 5;
    for (int i = 0; i < settings.players; i++) {
        Player *p = &table->player[i];
        for (int slot = 0; slot < MAX_BUILDINGS; slot++) {
            p->buildings[slot] = p->goods[slot] = -1;
        }
        p->buildings[0] = INDIGO_PLANT;
        p->ability[INDIGO_PLANT] = 1;
        p->built = 1;
        deal(supply, &p->hand, 5 + i);
    }
}

void free_table(Table *table)
{
    for (int i = 0; i < table->settings.players; i++) delAllNode(&table->player[i].hand);
    delAllNode(&table->supply.discard);
}

int goods_count(const Player *p)
{
    int count = 0;
    for (int i = 0; i < p->built; i++) count += p->goods[i] >= 0;
    return count;
}

int empty_count(const Player *p)
{
    int count = 0;
    for (int i = 0; i < p->built; i++)
        count += p->buildings[i] <= SILVER_SMELTER && p->goods[i] == -1;
    return count;
}

int privilege(const Player *p, int leader, int library_active)
{
    return leader ? 1 + (library_active && p->ability[LIBRARY]) : 0;
}

int action_limit(const Player *p, int bonus, card extra)
{
    return 1 + bonus + (p->ability[extra] != 0);
}

int building_cost(const Player *p, int building, int bonus, int replacement)
{
    if (!valid_card(building) || replacement < -1 || replacement >= p->built) return -1;
    if (building >= TOWER && p->ability[building]) return -1;
    if (replacement == -1 && p->built >= MAX_BUILDINGS) return -1;
    int due = cost[building] - bonus;
    due -= p->ability[building < TOWER ? SMITHY : QUARRY] != 0;
    if (replacement >= 0) {
        if (!p->ability[CRANE]) return -1;
        due -= cost[p->buildings[replacement]];
    }
    return due < 0 ? 0 : due;
}

static void discard_good(Player *p, Supply *supply, int slot)
{
    addNode(&supply->discard, p->goods[slot]);
    p->goods[slot] = -1;
}

int apply_build(Player *p, Supply *supply, const BuildPlan *plan, int bonus)
{
    int building = plan->building, replace = plan->replacement;
    int due = building_cost(p, building, bonus, replace);
    if (due < 0 || plan->paid < 0 || plan->paid > 6 || plan->goods_used < 0 ||
        plan->goods_used > 2 || plan->paid + plan->goods_used != due ||
        (plan->goods_used && !p->ability[BLACK_MARKET])) return 0;
    int copies[CARD_TYPES] = {0};
    for (sListNode *node = p->hand.pHead; node; node = node->pNext) copies[node->data]++;
    if (--copies[building] < 0) return 0;
    for (int i = 0; i < plan->paid; i++) {
        int id = plan->cards[i];
        if (!valid_card(id) || --copies[id] < 0) return 0;
    }
    for (int i = 0; i < plan->goods_used; i++) {
        int slot = plan->goods[i];
        if (slot < 0 || slot >= p->built || p->goods[slot] == -1 ||
            (i && plan->goods[0] == slot)) return 0;
    }

    // Never mutate a hand, good or building until all choices are valid.
    delNode(&p->hand, building);
    for (int i = 0; i < plan->paid; i++)
        move_card(&p->hand, &supply->discard, plan->cards[i]);
    for (int i = 0; i < plan->goods_used; i++) discard_good(p, supply, plan->goods[i]);
    int slot = replace;
    if (slot == -1) {
        slot = p->built++;
    } else {
        int old = p->buildings[slot];
        p->ability[old]--;
        addNode(&supply->discard, old);
        if (p->goods[slot] >= 0) discard_good(p, supply, slot);
    }
    p->buildings[slot] = building;
    p->ability[building]++;
    if (p->ability[CARPENTER] && building >= TOWER && building != CARPENTER)
        deal(supply, &p->hand, 1);
    if (p->ability[POOR_HOUSE] && building != POOR_HOUSE && p->hand.size <= 1)
        deal(supply, &p->hand, 1);
    return 1;
}

int plan_cpu_build(const Player *p, int bonus, int difficulty, BuildPlan *plan)
{
    int best = -1, value = -1;
    int usable_goods = p->ability[BLACK_MARKET] ? goods_count(p) : 0;
    if (usable_goods > 2) usable_goods = 2;
    int prefer_factory = empty_count(p) + goods_count(p) < 2;
    for (sListNode *node = p->hand.pHead; node; node = node->pNext) {
        int id = node->data;
        int due = building_cost(p, id, bonus, -1);
        if (due < 0 || due > p->hand.size - 1 + usable_goods) continue;
        int score = difficulty ? 6 - due : points[id] + (id >= TOWER);
        if (!difficulty && prefer_factory && id <= SILVER_SMELTER) score += 10;
        if (score > value) {
            best = id;
            value = score;
        }
    }
    if (best < 0) return 0;
    *plan = (BuildPlan){.building = best, .replacement = -1};
    int due = building_cost(p, best, bonus, -1);
    for (int i = 0; i < p->built && due >= p->hand.size; i++) {
        if (p->goods[i] >= 0) {
            plan->goods[plan->goods_used++] = i;
            due--;
        }
    }
    int skipped = 0;
    for (sListNode *node = p->hand.pHead; node && plan->paid < due; node = node->pNext) {
        if (!skipped && node->data == best) skipped = 1;
        else plan->cards[plan->paid++] = node->data;
    }
    return 1;
}

int make_good(Player *p, Supply *supply, int index)
{
    if (index < 0 || index >= p->built || p->goods[index] >= 0 ||
        p->buildings[index] > SILVER_SMELTER) return 0;
    p->goods[index] = draw_card(supply);
    return p->goods[index] >= 0;
}

int sell_good(Player *p, Supply *supply, int index, int market)
{
    if (market < 0 || market >= 5 || index < 0 || index >= p->built ||
        p->goods[index] < 0 || p->buildings[index] > SILVER_SMELTER) return 0;
    int price = prices[market][p->buildings[index]];
    discard_good(p, supply, index);
    deal(supply, &p->hand, price);
    return 1;
}

int phase_reward(const Player *p, roles role, int count)
{
    if (role == PRODUCER) return p->ability[WELL] && count >= 2;
    if (role == TRADER)
        return (p->ability[MARKET_HALL] && count >= 1) + (p->ability[MARKET_STAND] && count >= 2);
    return 0;
}

int mine_succeeds(const sList *drawn)
{
    if (drawn->size != 4) return 0;
    unsigned seen = 0;
    for (sListNode *n = drawn->pHead; n; n = n->pNext) {
        unsigned bit = 1u << cost[n->data];
        if (seen & bit) return 0;
        seen |= bit;
    }
    return 1;
}

unsigned winner_mask(const Table *table)
{
    unsigned winners = 0, top = 0;
    int reserves = -1;
    for (int i = 0; i < table->settings.players; i++) {
        const Player *p = &table->player[i];
        unsigned score = count_points(p->buildings, p->ability, p->chapel);
        int tiebreak = p->hand.size + goods_count(p);
        if (score > top || (score == top && tiebreak > reserves)) {
            top = score;
            reserves = tiebreak;
            winners = 1u << i;
        } else if (score == top && tiebreak == reserves) {
            winners |= 1u << i;
        }
    }
    return winners;
}

static int subtract_list(int *remaining, const sList *list)
{
    const sListNode *tail = NULL;
    int size = 0;
    for (const sListNode *n = list->pHead; n; n = n->pNext) {
        if (++size > DECK_SIZE || !valid_card(n->data)) return 0;
        remaining[n->data]--;
        tail = n;
    }
    return size == list->size && tail == list->pTail;
}

// A lost card and a duplicated one can cancel in a total. Check each type
// after a complete phase, not partway through a temporary draw.
int table_is_valid(const Table *table)
{
    const Supply *s = &table->supply;
    if (s->next < 0 || s->next > s->size || s->size > DECK_SIZE) return 0;
    int remaining[CARD_TYPES] = {0};
    for (int i = 0; i < DECK_SIZE; i++) remaining[initial_deck[i]]++;
    for (int i = s->next; i < s->size; i++) {
        if (!valid_card(s->cards[i])) return 0;
        remaining[s->cards[i]]--;
    }
    if (!subtract_list(remaining, &s->discard)) return 0;
    for (int i = 0; i < table->settings.players; i++) {
        const Player *p = &table->player[i];
        if (p->built < 1 || p->built > MAX_BUILDINGS || !subtract_list(remaining, &p->hand))
            return 0;
        int8_t counts[CARD_TYPES] = {0};
        for (int slot = 0; slot < p->built; slot++) {
            int id = p->buildings[slot];
            if (!valid_card(id) || (id >= TOWER && counts[id])) return 0;
            counts[id]++;
            remaining[id]--;
            if (p->goods[slot] != -1) {
                if (!valid_card(p->goods[slot]) || id >= TOWER) return 0;
                remaining[p->goods[slot]]--;
            }
        }
        if (memcmp(counts, p->ability, sizeof(counts))) return 0;
    }
    for (int i = 0; i < CARD_TYPES; i++) if (remaining[i]) return 0;
    return 1;
}
