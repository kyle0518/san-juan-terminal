// Public rules tests use tiny constructed positions, not the terminal UI.
#include <assert.h>
#include <string.h>
#include "ai.h"

static Player blank(void)
{
    Player p = {0};
    for (int i = 0; i < MAX_BUILDINGS; i++) p.buildings[i] = p.goods[i] = -1;
    return p;
}

static void give(Player *p, int id)
{
    p->buildings[p->built++] = id;
    p->ability[id]++;
}

static void test_supply(void)
{
    Table t;
    init_table(&t, (game_setting){.players = 4});
    assert(table_is_valid(&t));
    for (int i = 0; i < 4; i++) {
        assert(t.player[i].hand.size == 5 + i);
        assert(empty_count(&t.player[i]) == 1);
        assert(t.player[i].buildings[0] == INDIGO_PLANT);
    }
    t.player[3].ability[INDIGO_PLANT] = 0;
    assert(!table_is_valid(&t));
    free_table(&t);

    int32_t cards[] = {0, 0, 1, 2, 3};
    shuffle(cards, 5, 2);
    assert(cards[0] == 0 && cards[1] == 0);
    assert(cards[2] + cards[3] + cards[4] == 6);
    Supply supply = {0};
    assert(draw_card(&supply) == -1);
    addNode(&supply.discard, HERO);
    assert(draw_card(&supply) == HERO);
    assert(draw_card(&supply) == -1);
    assert(!supply.discard.pHead && !supply.discard.pTail && supply.discard.size == 0);
}

static void test_draws_and_mining(void)
{
    sList drawn = {0}, discard = {0};
    addNode(&drawn, INDIGO_PLANT);
    addNode(&drawn, SUGAR_MILL);
    addNode(&drawn, TOBACCO_STORAGE);
    addNode(&drawn, COFFEE_ROASTER);
    assert(mine_succeeds(&drawn));
    assert(card_at(&drawn, 0) == COFFEE_ROASTER);
    assert(card_at(&drawn, 3) == INDIGO_PLANT);
    assert(card_at(&drawn, 4) == -1);
    // Sorted by card id, these costs are 1, 3, 2, 1. Check every pair.
    assert(move_card(&drawn, &discard, COFFEE_ROASTER));
    addNode(&drawn, SMITHY);
    assert(!mine_succeeds(&drawn));
    delNode(&drawn, INDIGO_PLANT);
    addNode(&drawn, POOR_HOUSE);
    // Costs 2, 1, 3, 2 also repeat; exercise a non-adjacent duplicate.
    delNode(&drawn, TOBACCO_STORAGE);
    addNode(&drawn, CARPENTER);
    assert(!mine_succeeds(&drawn));
    move_all(&drawn, &discard);
    assert(drawn.size == 0 && !drawn.pHead && !drawn.pTail);
    assert(discard.size == 5);
    assert(card_at(&discard, 0) == CARPENTER);
    assert(card_at(&discard, 4) == SUGAR_MILL);
    delAllNode(&discard);
}

static void test_build_transactions(void)
{
    Player p = blank();
    Supply supply = {0};
    give(&p, INDIGO_PLANT);
    give(&p, SMITHY);
    addNode(&p.hand, INDIGO_PLANT);
    assert(building_cost(&p, INDIGO_PLANT, 2, -1) == 0);
    assert(building_cost(&p, SMITHY, 0, -1) == -1);
    BuildPlan plan;
    assert(plan_cpu_build(&p, 1, 0, &plan));
    assert(apply_build(&p, &supply, &plan, 1));
    assert(p.hand.size == 0 && p.built == 3 && p.ability[INDIGO_PLANT] == 2);
    assert(!plan_cpu_build(&p, 1, 0, &plan));

    give(&p, BLACK_MARKET);
    give(&p, CRANE);
    p.goods[0] = TOWER;
    p.goods[2] = HERO;
    addNode(&p.hand, CARPENTER);
    plan = (BuildPlan){.building = CARPENTER, .replacement = 0,
                       .goods_used = 2, .goods = {2, 2}};
    assert(!apply_build(&p, &supply, &plan, 0)); // no double spending
    assert(p.built == 5 && p.hand.size == 1 && goods_count(&p) == 2 && !supply.discard.size);
    plan.goods[1] = 0;
    assert(apply_build(&p, &supply, &plan, 0));
    assert(p.built == 5 && p.ability[INDIGO_PLANT] == 1 && p.ability[CARPENTER]);
    assert(goods_count(&p) == 0 && empty_count(&p) == 1);
    assert(supply.discard.size == 3 && !p.hand.size);

    addNode(&p.hand, TOWER);
    addNode(&p.hand, CHAPEL);
    plan = (BuildPlan){.building = TOWER, .replacement = -1, .paid = 2,
                       .cards = {TOWER, CHAPEL}};
    assert(!apply_build(&p, &supply, &plan, 1)); // building is not also payment
    assert(p.hand.size == 2 && p.built == 5);
    addNode(&p.hand, CHAPEL);
    plan.cards[0] = CHAPEL;
    assert(apply_build(&p, &supply, &plan, 1));
    assert(p.built == 6 && p.ability[TOWER] && p.hand.size == 1); // carpenter bonus
    delAllNode(&p.hand);
    delAllNode(&supply.discard);
}

static void test_phase_resolution(void)
{
    Player p = blank();
    Supply supply = {.size = 20};
    give(&p, INDIGO_PLANT);
    give(&p, SILVER_SMELTER);
    give(&p, LIBRARY);
    give(&p, AQUEDUCT);
    give(&p, TRADING_POST);
    give(&p, WELL);
    give(&p, MARKET_STAND);
    give(&p, MARKET_HALL);
    assert(privilege(&p, 0, 1) == 0);
    assert(privilege(&p, 1, 0) == 1);
    assert(privilege(&p, 1, 1) == 2);
    assert(action_limit(&p, 0, AQUEDUCT) == 2);
    assert(action_limit(&p, 2, TRADING_POST) == 4);
    assert(make_good(&p, &supply, 0));
    assert(!make_good(&p, &supply, 0));
    assert(!make_good(&p, &supply, 2));
    assert(make_good(&p, &supply, 1));
    assert(phase_reward(&p, PRODUCER, 2) == 1);
    assert(phase_reward(&p, PRODUCER, 1) == 0);
    assert(sell_good(&p, &supply, 1, 4));
    assert(!sell_good(&p, &supply, 1, 4));
    assert(sell_good(&p, &supply, 0, 4));
    assert(supply.discard.size == 2 && p.hand.size == 4 && empty_count(&p) == 2);
    assert(phase_reward(&p, TRADER, 0) == 0);
    assert(phase_reward(&p, TRADER, 1) == 1);
    assert(phase_reward(&p, TRADER, 2) == 2);
    assert(phase_reward(&p, TRADER, 3) == 2);
    delAllNode(&p.hand);
    delAllNode(&supply.discard);
}

static void test_scores_and_ties(void)
{
    Table table = {.settings = {.players = 3}};
    for (int i = 0; i < 3; i++) {
        table.player[i] = blank();
        give(&table.player[i], INDIGO_PLANT);
    }
    assert(winner_mask(&table) == 7);
    addNode(&table.player[2].hand, HERO);
    assert(winner_mask(&table) == 4);
    table.player[1].goods[0] = TOWER;
    assert(winner_mask(&table) == 6);
    table.player[0].chapel = 1;
    assert(winner_mask(&table) == 1);
    Player *p = &table.player[0];
    give(p, STATUE);
    give(p, VICTORY_COLUMN);
    give(p, HERO);
    give(p, TRIUMPHAL_ARCH);
    give(p, CITY_HALL);
    give(p, GUILD_HALL);
    give(p, PALACE);
    // Printed points 13 + chapel 1 + arch 8 + city 7 + guild 2 + palace 7.
    assert(count_points(p->buildings, p->ability, p->chapel) == 38);
    free_table(&table);
}

static void test_library_and_shared_phases(void)
{
    Table t = {.settings = {.players = 2, .demo = 1}, .round = 2};
    for (int i = 0; i < 2; i++) {
        t.player[i] = blank();
        give(&t.player[i], INDIGO_PLANT);
    }
    Player *owner = &t.player[0];
    give(owner, LIBRARY);
    give(owner, PREFECTURE);
    give(owner, ARCHIVE);
    t.supply.size = 30;
    prepare_round(&t);
    assert(library_available(&t));
    assert(begin_phase(&t, (RoleChoice){COUNCILLOR, 0})); // save for pick three
    resolve_from(&t, 0);
    assert(owner->hand.size == 2 && t.player[1].hand.size == 1);
    assert(t.supply.next == 7 && t.supply.discard.size == 4);
    next_leader(&t);
    assert(t.leader == 1 && !library_available(&t));
    assert(!begin_phase(&t, (RoleChoice){COUNCILLOR, 0}));
    assert(!begin_phase(&t, (RoleChoice){PRODUCER, 1}));
    assert(begin_phase(&t, (RoleChoice){PRODUCER, 0}));
    resolve_from(&t, 0);
    next_leader(&t);
    assert(t.leader == 0 && library_available(&t));
    assert(begin_phase(&t, (RoleChoice){PROSPECTOR, 1}));
    resolve_from(&t, 0);
    assert(owner->hand.size == 4 && !library_available(&t));
    next_leader(&t);
    assert(t.governor == 1 && t.round == 3 && !t.library_used[0]);
    free_table(&t);
}

static void test_crane_and_rewards(void)
{
    Player p = blank();
    Supply supply = {.size = 10};
    give(&p, CRANE);
    give(&p, CHAPEL);
    give(&p, CARPENTER);
    give(&p, POOR_HOUSE);
    p.chapel = 3;
    addNode(&p.hand, HERO);
    BuildPlan plan = {.building = HERO, .replacement = 0};
    assert(building_cost(&p, HERO, 2, 0) < 0);
    assert(!apply_build(&p, &supply, &plan, 2)); // cannot replace the Crane
    plan.replacement = 1;
    assert(apply_build(&p, &supply, &plan, 2));
    assert(p.hand.size == 2 && p.built == 4); // first Carpenter, then Poor house
    assert(p.ability[HERO] && !p.ability[CHAPEL] && score_breakdown(&p).chapel == 3);
    assert(!can_afford(&p, HERO, 1, -1));
    assert(!eligible_good(&p, 1, PRODUCER));
    delAllNode(&p.hand);
    delAllNode(&supply.discard);
}

static void test_information_boundary(void)
{
    Table t;
    srand(123);
    init_table(&t, (game_setting){.players = 4, .demo = 1});
    prepare_round(&t);
    assert(make_good(&t.player[0], &t.supply, 0));
    assert(make_good(&t.player[2], &t.supply, 0));
    assert(table_is_valid(&t));
    Observation original, altered;
    observe(&t, 0, &original);
    srand(91);
    int expected_random = rand();
    srand(91);
    Decision before = search_move(&original, 4);
    assert(before.candidates == 5 && before.rollouts == 20);

    // Rearrange an opponent's hand, both face-down goods, the discard pile
    // and unseen future draws. Keep the public state and our own hand fixed.
    int32_t *hidden[] = {&t.player[1].hand.pHead->data, &t.player[0].goods[0],
                         &t.player[2].goods[0], &t.supply.discard.pHead->data};
    for (int i = 0; i < 4; i++) {
        int k = t.supply.next + i;
        while (k < t.supply.size && t.supply.cards[k] == *hidden[i]) k++;
        assert(k < t.supply.size);
        int tmp = *hidden[i];
        *hidden[i] = t.supply.cards[k];
        t.supply.cards[k] = tmp;
    }
    t.settings.seed = 999;
    assert(table_is_valid(&t));
    observe(&t, 0, &altered);
    assert(!memcmp(&original, &altered, sizeof(original)));
    Decision after = search_move(&altered, 4);
    assert(before.choice.role == after.choice.role);
    assert(before.choice.double_privilege == after.choice.double_privilege);
    for (int seed = 1; seed <= 32; seed++) {
        Table sample;
        assert(sample_world(&altered, seed, &sample));
        assert(table_is_valid(&sample));
        Observation reconstructed;
        observe(&sample, 0, &reconstructed);
        assert(!memcmp(&original, &reconstructed, sizeof(original)));
        free_table(&sample);
    }
    assert(begin_phase(&t, (RoleChoice){BUILDER, 0}));
    observe(&t, 0, &original);
    before = search_move(&original, 4);
    if (before.plan.building >= 0)
        assert(apply_build(&t.player[0], &t.supply, &before.plan, 1));
    assert(table_is_valid(&t));
    assert(rand() == expected_random); // simulation must not perturb real deals
    free_table(&t);
}

static void test_winning_build(void)
{
    Table t = {.settings = {.players = 2, .demo = 1}, .round = 15,
               .role = BUILDER, .leader_bonus = 1};
    t.player[0] = blank();
    t.player[1] = blank();
    Player *p = &t.player[0];
    for (int i = 0; i < 11; i++) give(p, i % 5);
    give(&t.player[1], INDIGO_PLANT);
    // Guild hall scores 22 VP immediately here. A cheap twelfth building
    // also wins, but by much less. A score-aware choice should spend the hand.
    int hand[] = {GUILD_HALL, TOWER, CHAPEL, GOLD_MINE, ARCHIVE, BLACK_MARKET};
    int remaining[CARD_TYPES];
    deck_inventory(remaining);
    for (int i = 0; i < 2; i++)
        for (int j = 0; j < t.player[i].built; j++) remaining[t.player[i].buildings[j]]--;
    for (int i = 0; i < 6; i++) {
        addNode(&p->hand, hand[i]);
        remaining[hand[i]]--;
    }
    for (int id = 0; id < CARD_TYPES; id++)
        for (int n = 0; n < remaining[id]; n++) t.supply.cards[t.supply.size++] = id;
    for (int i = 1; i < 5; i++) t.available[i] = 1;
    assert(table_is_valid(&t));
    Observation view;
    observe(&t, 0, &view);
    Decision d = search_move(&view, 4);
    assert(d.plan.building == GUILD_HALL && d.plan.paid == 5);
    assert(apply_build(p, &t.supply, &d.plan, 1));
    assert(finished(&t) && score_breakdown(p).guild == 22 && winner_mask(&t) == 1);
    assert(table_is_valid(&t));
    free_table(&t);
}

int main(void)
{
    test_supply();
    test_draws_and_mining();
    test_build_transactions();
    test_phase_resolution();
    test_scores_and_ties();
    test_library_and_shared_phases();
    test_crane_and_rewards();
    test_information_boundary();
    test_winning_build();
    puts("9 rules and search groups passed");
    return 0;
}
