// Public rules tests use tiny constructed positions, not the terminal UI.
#include <assert.h>
#include <string.h>
#include "rules.h"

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

int main(void)
{
    test_supply();
    test_draws_and_mining();
    test_build_transactions();
    test_phase_resolution();
    test_scores_and_ties();
    puts("5 rules groups passed");
    return 0;
}
