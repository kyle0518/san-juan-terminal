#include <limits.h>
#include <string.h>

#include "ai.h"

void observe(const Table *t, int seat, Observation *v)
{
    memset(v, 0, sizeof(*v));
    v->actor = seat;
    v->players = t->settings.players;
    v->leader = t->leader;
    v->governor = t->governor;
    v->round = t->round;
    v->step = t->step;
    v->role = t->role;
    v->leader_bonus = t->leader_bonus;
    v->market = t->market;
    v->supply_size = t->supply.size - t->supply.next;
    v->discard_size = t->supply.discard.size;
    memcpy(v->available, t->available, sizeof(v->available));
    memcpy(v->library_used, t->library_used, sizeof(v->library_used));
    for (int i = 0; i < v->players; i++) {
        const Player *p = &t->player[i];
        PublicTown *town = &v->town[i];
        town->hand_size = p->hand.size;
        town->chapel = p->chapel;
        town->built = p->built;
        for (int j = 0; j < p->built; j++) {
            town->buildings[j] = p->buildings[j];
            town->occupied[j] = p->goods[j] >= 0;
        }
    }
    int k = 0;
    for (const sListNode *n = t->player[seat].hand.pHead; n; n = n->pNext)
        v->hand[k++] = n->data;
}

// Sample without replacement. Even the identities of our own face-down goods
// and the sorted discard pile are unknown. Never shuffle the live supply.
int sample_world(const Observation *v, uint32_t seed, Table *w)
{
    *w = (Table){.settings = {.demo = 1, .players = v->players, .difficulty = TACTICAL},
                 .leader = v->leader, .governor = v->governor, .round = v->round,
                 .step = v->step, .role = v->role, .leader_bonus = v->leader_bonus,
                 .market = v->market};
    memcpy(w->available, v->available, sizeof(w->available));
    memcpy(w->library_used, v->library_used, sizeof(w->library_used));
    int counts[CARD_TYPES], unknown = v->discard_size + v->supply_size;
    deck_inventory(counts);
    for (int i = 0; i < v->players; i++) {
        const PublicTown *town = &v->town[i];
        if (i != v->actor) unknown += town->hand_size;
        for (int j = 0; j < town->built; j++) {
            if (--counts[town->buildings[j]] < 0) return 0;
            unknown += town->occupied[j];
        }
    }
    for (int i = 0; i < v->town[v->actor].hand_size; i++)
        if (--counts[v->hand[i]] < 0) return 0;

    int32_t unseen[DECK_SIZE];
    int total = 0;
    for (int id = 0; id < CARD_TYPES; id++)
        for (int n = 0; n < counts[id]; n++) unseen[total++] = id;
    if (unknown != total) return 0;
    sample_shuffle(unseen, total, &seed);
    w->supply.simulation_rng = seed;
    for (int i = 0; i < v->players; i++) {
        const PublicTown *town = &v->town[i];
        Player *p = &w->player[i];
        p->built = town->built;
        p->chapel = town->chapel;
        for (int j = 0; j < MAX_BUILDINGS; j++) {
            p->buildings[j] = p->goods[j] = -1;
            if (j >= p->built) continue;
            p->buildings[j] = town->buildings[j];
            p->ability[p->buildings[j]]++;
            if (town->occupied[j]) p->goods[j] = unseen[--total];
        }
        for (int j = 0; j < town->hand_size; j++)
            addNode(&p->hand, i == v->actor ? v->hand[j] : unseen[--total]);
    }
    for (int j = 0; j < v->discard_size; j++)
        addNode(&w->supply.discard, unseen[--total]);
    w->supply.size = total;
    memcpy(w->supply.cards, unseen, total * sizeof(*unseen));
    return 1;
}

static int factories(const Player *p)
{
    int n = 0;
    for (int id = INDIGO_PLANT; id <= SILVER_SMELTER; id++) n += p->ability[id];
    return n;
}

// Retention priority, not a claim about optimal card values. Engine buildings
// matter early; scoring cards and monuments are useful when they already fit.
static int retention(const Player *p, int id)
{
    if (id >= TOWER && p->ability[id]) return -20;
    int n = factories(p);
    int early = MAX_BUILDINGS - p->built;
    int monuments = p->ability[STATUE] + p->ability[VICTORY_COLUMN] + p->ability[HERO];
    switch (id) {
    case GUILD_HALL: return 10 + 19 * n;
    case CITY_HALL: return 12 + 10 * (p->built - n + 1);
    case TRIUMPHAL_ARCH: return 5 + 27 * monuments;
    case PALACE: return 5 + 10 * (score_breakdown(p).total / 4);
    case CHAPEL: return 15 + early * 6;
    case POOR_HOUSE:
    case CARPENTER:
    case QUARRY: return 15 + early * 4;
    case LIBRARY:
    case PREFECTURE:
    case MARKET_HALL: return 12 + early * 3;
    case STATUE:
    case HERO:
    case VICTORY_COLUMN: return 9 * points[id] + 25 * !!p->ability[TRIUMPHAL_ARCH];
    case BLACK_MARKET:
    case SMITHY: return 5 + 2 * early;
    default:
        if (id <= SILVER_SMELTER) return 7 * points[id] + 18 * (n < 2) + 16 * !!p->ability[GUILD_HALL];
        return 5 * points[id] + 2 * (cost[id] <= 2);
    }
}

int rank_card(const Player *p, const sList *options, int keep)
{
    int counts[CARD_TYPES] = {0};
    for (const sListNode *n = p->hand.pHead; n; n = n->pNext) counts[n->data]++;
    int best = -1, high = INT_MIN;
    for (const sListNode *n = options->pHead; n; n = n->pNext) {
        int id = n->data;
        int value = retention(p, id);
        if (id >= TOWER && counts[id] > !keep) value = -25;
        if (!keep) value = -value;
        if (value > high) {
            best = id;
            high = value;
        }
    }
    return best;
}

// Use one deterministic payment per (building, site). Save valuable cards,
// spend low-value goods before expensive ones and never pay with the building.
static void payment(const Player *p, int market, int due, BuildPlan *b)
{
    int count[CARD_TYPES] = {0};
    for (const sListNode *n = p->hand.pHead; n; n = n->pNext) count[n->data]++;
    count[b->building]--;
    while (due-- > 0) {
        int pay = -1, low = INT_MAX;
        for (int id = 0; id < CARD_TYPES; id++) if (count[id]) {
            int value = retention(p, id);
            if (id >= TOWER && (count[id] > 1 || id == b->building)) value = -25;
            if (value < low) {
                pay = id;
                low = value;
            }
        }
        int good = -1;
        if (p->ability[BLACK_MARKET] && b->goods_used < 2) {
            for (int k = 0; k < p->built; k++) {
                if (p->goods[k] < 0 || (b->goods_used && b->goods[0] == k)) continue;
                int value = k == b->replacement ? -30 : prices[market][p->buildings[k]] * 7;
                if (value < low) {
                    good = k;
                    low = value;
                }
            }
        }
        if (good >= 0) b->goods[b->goods_used++] = good;
        else {
            b->cards[b->paid++] = pay;
            count[pay]--;
        }
    }
}

static int engine_value(const Player *p)
{
    const int8_t *a = p->ability;
    int n = factories(p);
    return (n >= 2) * 11 + (n >= 3) * 3 + 2 * a[SMITHY] +
           9 * a[CARPENTER] + 9 * a[QUARRY] + 8 * a[POOR_HOUSE] +
           10 * a[CHAPEL] + 4 * a[LIBRARY] + 6 * a[PREFECTURE] +
           5 * a[MARKET_HALL] + 2 * a[WELL] + 2 * a[BLACK_MARKET] +
           2 * a[MARKET_STAND] + 2 * a[AQUEDUCT] + 3 * a[TRADING_POST];
}

static int build_priority(const Player *p, BuildPlan plan)
{
    Player after = *p; // only change inline building counters on the preview
    int slot = plan.replacement;
    if (slot < 0) slot = after.built++;
    else after.ability[after.buildings[slot]]--;
    after.buildings[slot] = plan.building;
    after.ability[plan.building]++;
    int delta = score_breakdown(&after).total - score_breakdown(p).total;
    int utility = 100 * delta + (engine_value(&after) - engine_value(p)) * (12 - p->built);
    utility -= 28 * plan.paid + 18 * plan.goods_used;
    if (plan.replacement >= 0) utility -= 75;
    if (plan.building >= TOWER && plan.building != CARPENTER && after.ability[CARPENTER])
        utility += 25;
    if (after.built == MAX_BUILDINGS) utility += 70;
    return utility;
}

enum { BUILD_LIMIT = 8, MAX_CHOICES = 10 };
typedef struct { BuildPlan plan; int priority; } Ranked;

// Rank new sites and Crane replacements before spending rollouts. Limit the
// search width, not the number of legal plans presented to a human player.
static int shortlist(const Player *p, int bonus, int market, Ranked out[BUILD_LIMIT])
{
    int n = 0, previous = -1;
    for (const sListNode *node = p->hand.pHead; node; node = node->pNext) {
        int id = node->data;
        if (id == previous) continue; // hands are sorted
        previous = id;
        int end = p->ability[CRANE] ? p->built : 0;
        for (int site = -1; site < end; site++) {
            if (site >= 0 && p->buildings[site] == id) continue;
            if (!can_afford(p, id, bonus, site)) continue;
            BuildPlan plan = {.building = id, .replacement = site};
            payment(p, market, building_cost(p, id, bonus, site), &plan);
            int priority = build_priority(p, plan);
            int pos = n;
            while (pos && out[pos - 1].priority < priority) {
                if (pos < BUILD_LIMIT) out[pos] = out[pos - 1];
                pos--;
            }
            if (pos < BUILD_LIMIT) {
                out[pos] = (Ranked){plan, priority};
                if (n < BUILD_LIMIT) n++;
            }
        }
    }
    return n;
}

int tactical_build(const Player *p, int bonus, int market, BuildPlan *out)
{
    Ranked best[BUILD_LIMIT];
    if (!shortlist(p, bonus, market, best) || best[0].priority < 0) return 0;
    *out = best[0].plan;
    return 1;
}

RoleChoice tactical_role(const Table *t)
{
    const Player *p = &t->player[t->leader];
    int use = library_available(t);
    int role = -1;
    const int *available = t->available;
    BuildPlan plan;
    if (available[BUILDER] && tactical_build(p, 1 + use, t->market, &plan))
        role = BUILDER;
    else if (available[TRADER] && goods_count(p)) role = TRADER;
    else if (available[PRODUCER] && empty_count(p) >= 2) role = PRODUCER;
    else if (available[COUNCILLOR] && (p->ability[PREFECTURE] || p->hand.size >= 4))
        role = COUNCILLOR;
    else if (available[PROSPECTOR]) role = PROSPECTOR;
    else if (available[COUNCILLOR]) role = COUNCILLOR;
    else if (available[PRODUCER] && empty_count(p)) role = PRODUCER;
    else for (int i = 0; i < 5; i++) if (available[i]) { role = i; break; }
    return (RoleChoice){role, use};
}

// Position value in hundredths of a VP, with resource and engine weights
// tapering as the first town approaches twelve. Terminal ties use real rules.
static int value(const Table *w, int actor)
{
    int left = MAX_BUILDINGS, own = 0, opponent = INT_MIN;
    for (int i = 0; i < w->settings.players; i++) {
        int remaining = MAX_BUILDINGS - w->player[i].built;
        if (remaining < left) left = remaining;
    }
    if (left > 7) left = 7;
    for (int i = 0; i < w->settings.players; i++) {
        const Player *p = &w->player[i];
        int score = score_breakdown(p).total * 100;
        int resources = p->hand.size > 8 ? 8 : p->hand.size;
        for (int j = 0; j < p->built; j++) if (p->goods[j] >= 0)
            resources += prices[w->market][p->buildings[j]];
        score += left * (5 * resources + engine_value(p));
        if (i == actor) own = score;
        else if (score > opponent) opponent = score;
    }
    if (!left) {
        unsigned mask = winner_mask(w);
        if (mask == (1u << actor)) return 6000 + own - opponent;
        if (mask & (1u << actor)) return 2000;
        return -6000 + own - opponent;
    }
    return own - opponent;
}

static int rollout(Table *world, int actor, const Decision *candidate)
{
    if (world->role == BUILDER) {
        int offset = (actor + world->settings.players - world->leader) % world->settings.players;
        if (candidate->plan.building >= 0 &&
            !apply_build(&world->player[actor], &world->supply, &candidate->plan,
                         actor == world->leader ? world->leader_bonus : 0)) abort();
        resolve_from(world, offset + 1); // earlier players have already built
    } else {
        if (!begin_phase(world, candidate->choice)) abort();
        resolve_from(world, 0);
    }
    int horizon = 2 * (world->settings.players == 2 ? 3 : world->settings.players);
    for (int step = 0; step < horizon && !finished(world); step++) {
        next_leader(world);
        if (!begin_phase(world, tactical_role(world))) abort();
        resolve_from(world, 0);
    }
    return value(world, actor);
}

Decision search_move(const Observation *v, int samples)
{
    Decision options[MAX_CHOICES] = {0};
    int n = 0;
    if (v->role == BUILDER) {
        Table preview;
        if (!sample_world(v, 1, &preview)) abort();
        Ranked plans[BUILD_LIMIT];
        int bonus = v->actor == v->leader ? v->leader_bonus : 0;
        n = shortlist(&preview.player[v->actor], bonus, v->market, plans);
        for (int j = 0; j < n; j++) options[j].plan = plans[j].plan;
        options[n++].plan.building = -1; // include passing
        free_table(&preview);
    } else {
        int library = 0;
        for (int j = 0; j < v->town[v->actor].built; j++)
            library |= v->town[v->actor].buildings[j] == LIBRARY;
        library = library && !v->library_used[v->actor];
        for (int role = 0; role < 5; role++) if (v->available[role]) {
            options[n++].choice = (RoleChoice){role, library};
            if (library && v->players == 2 && !v->step)
                options[n++].choice = (RoleChoice){role, 0};
        }
    }
    if (n < 1 || samples < 1 || samples > MAX_ROLLOUTS) abort();
    int best = 0;
    int64_t total[MAX_CHOICES] = {0};
    if (n > 1) {
        // Pair every candidate with the same worlds. No deal seed or clock
        // participates; the observation and budget fully specify a decision.
        uint32_t base = (uint32_t)v->round * 0x9e3779b9u + v->actor * 37u +
                        v->step * 103u + (v->role == BUILDER ? 1051u : 0u);
        for (int j = 0; j < n; j++) {
            for (int k = 0; k < samples; k++) {
                Table w;
                if (!sample_world(v, base + 0x85ebca6bu * (k + 1u), &w)) abort();
                total[j] += rollout(&w, v->actor, &options[j]);
                free_table(&w);
            }
            if (total[j] > total[best]) best = j;
        }
    }
    Decision result = options[best];
    result.candidates = n;
    result.rollouts = n > 1 ? n * samples : 0;
    return result;
}
