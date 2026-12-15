#define _POSIX_C_SOURCE 200809L
#include <string.h>
#include <time.h>

#include "ai.h"
#include "ui.h"

int difficulty_at(const Table *t, int seat)
{
    return t->settings.expert_seat == seat + 1 ? EXPERT : t->settings.difficulty;
}

static int human(const Table *t, int i)
{
    return i == 0 && !t->settings.demo;
}

static int stopped(const Table *t)
{
    return !t->settings.demo && quitting();
}

static int strategic(int level)
{
    return level == EXPERT || level == TACTICAL;
}

// Timings are optional diagnostics only. They never stop a search or change
// the samples used to decide a move.
static Decision expert_turn(const Table *t, int i)
{
    Observation view;
    struct timespec before, after;
    if (t->settings.ai_stats) clock_gettime(CLOCK_MONOTONIC, &before);
    observe(t, i, &view);
    Decision d = search_move(&view, t->settings.rollouts);
    if (t->settings.ai_stats) {
        clock_gettime(CLOCK_MONOTONIC, &after);
        double milliseconds = (after.tv_sec - before.tv_sec) * 1000.0 +
                              (after.tv_nsec - before.tv_nsec) / 1e6;
        printf("Search P%d %s candidates=%d rollouts=%d ms=%.6f\n",
               i + 1, view.role == BUILDER ? "build" : "role",
               d.candidates, d.rollouts, milliseconds);
    }
    return d;
}

static void discard_down(Table *t, int i, int limit)
{
    Player *p = &t->player[i];
    int discarded = 0;
    while (p->hand.size > limit && !stopped(t)) {
        int id;
        if (human(t, i)) {
            show_table(t);
            printf("Discard %d more to keep %d cards.\n", p->hand.size - limit, limit);
            puts("Please choose one card to discard from your hand.");
            int number = choose_number(1, p->hand.size);
            if (number < 0) return;
            id = card_at(&p->hand, number - 1);
        } else if (strategic(difficulty_at(t, i))) {
            id = rank_card(p, &p->hand, 0);
        } else {
            id = empty_count(p) >= 3 ? getMin(&p->hand) : getMax(&p->hand);
        }
        move_card(&p->hand, &t->supply.discard, id);
        discarded++;
    }
    if (discarded) ui_record(t, i, "discarded %d to the hand limit", discarded);
}

void prepare_round(Table *t)
{
    t->step = 0;
    t->role = -2;
    t->leader = t->governor;
    t->leader_bonus = 0;
    memset(t->library_used, 0, sizeof(t->library_used));
    for (int role = 0; role < 5; role++) t->available[role] = 1;
    for (int i = 0; i < t->settings.players && !stopped(t); i++) {
        Player *p = &t->player[i];
        if (p->ability[CHAPEL] && p->hand.size) {
            int id = -1;
            if (human(t, i)) {
                show_table(t);
                puts("Please choose one card to put in chapel for 1 VP or press 0 to cancel.");
                int number = choose_number(0, p->hand.size);
                if (number > 0) id = card_at(&p->hand, number - 1);
            } else if (strategic(difficulty_at(t, i))) {
                if (p->hand.size > 1 || p->built >= 10) id = rank_card(p, &p->hand, 0);
            } else if (p->hand.size > 1) {
                id = p->built < 4 ? getMax(&p->hand) : getMin(&p->hand);
            }
            // The course variant recycles the physical card and records its VP.
            if (id >= 0 && move_card(&p->hand, &t->supply.discard, id)) {
                p->chapel++;
                ui_record(t, i, "donated to Chapel (+1 VP)");
            }
        }
        int limit = t->round == 1 ? 4 : (p->ability[TOWER] ? 12 : 7);
        discard_down(t, i, limit);
    }
    t->role = -1;
}

static int basic_role(const Table *t, int level)
{
    const int *available = t->available;
    const Player *p = &t->player[t->leader];
    BuildPlan plan;
    int bonus = privilege(p, 1, library_available(t));
    if (available[BUILDER] && plan_cpu_build(p, bonus, level, &plan)) return BUILDER;
    if (!level && available[TRADER] && goods_count(p)) return TRADER;
    if (!level && available[PRODUCER] && (empty_count(p) >= 2 || (empty_count(p) && !p->hand.size)))
        return PRODUCER;
    if (available[PROSPECTOR]) return PROSPECTOR;
    if (available[COUNCILLOR]) return COUNCILLOR;
    if (available[TRADER] && goods_count(p)) return TRADER;
    if (available[PRODUCER] && empty_count(p)) return PRODUCER;
    for (int i = 0; i < 5; i++) if (available[i]) return i;
    return -1;
}

RoleChoice select_role(Table *t)
{
    int level = difficulty_at(t, t->leader);
    int use = library_available(t);
    if (human(t, t->leader)) {
        int role = choose_human_role(t);
        if (role >= 0 && use && t->settings.players == 2 && !t->step)
            use = ui_confirm("Library: double now? [y] now  [n] save for your next role");
        return (RoleChoice){role, use};
    }
    if (level == EXPERT) return expert_turn(t, t->leader).choice;
    if (level == TACTICAL) return tactical_role(t);
    return (RoleChoice){basic_role(t, level), use};
}

int begin_phase(Table *t, RoleChoice choice)
{
    int role = choice.role;
    if (role < 0 || role >= 5 || !t->available[role] ||
        (choice.double_privilege && !library_available(t))) return 0;
    t->role = role;
    t->available[role] = 0;
    t->leader_bonus = privilege(&t->player[t->leader], 1, choice.double_privilege);
    if (choice.double_privilege) t->library_used[t->leader] = 1;
    ui_record(t, t->leader, "chose %s%s", role_names[role],
              choice.double_privilege ? " (Library)" : "");
    return 1;
}

static void choose_drawn(Table *t, int i, sList *drawn, int keep)
{
    Player *p = &t->player[i];
    for (int k = 0; k < keep && drawn->size && !stopped(t); k++) {
        int id;
        if (human(t, i)) {
            show_table(t);
            show_drawn(drawn, keep - k);
            puts("You need to select one of these cards:");
            int number = choose_number(1, drawn->size);
            if (number < 0) break;
            id = card_at(drawn, number - 1);
        } else if (strategic(difficulty_at(t, i))) {
            id = rank_card(p, drawn, 1);
        } else {
            id = empty_count(p) >= 2 ? getMax(drawn) : getMin(drawn);
        }
        move_card(drawn, &p->hand, id);
    }
    move_all(drawn, &t->supply.discard);
}

static void council(Table *t, int i, int bonus)
{
    Player *p = &t->player[i];
    int draw = 2 + 3 * bonus, keep = 1 + !!p->ability[PREFECTURE];
    int before = p->hand.size;
    if (p->ability[ARCHIVE]) {
        deal(&t->supply, &p->hand, draw);
        discard_down(t, i, before + keep);
    } else {
        sList drawn = {0};
        deal(&t->supply, &drawn, draw);
        choose_drawn(t, i, &drawn, keep);
    }
    ui_record(t, i, "Councillor: +%d card(s)%s", p->hand.size - before,
              p->ability[ARCHIVE] ? " (Archive)" : "");
}

static void mine(Table *t, int i)
{
    if (!t->player[i].ability[GOLD_MINE]) return;
    sList drawn = {0};
    deal(&t->supply, &drawn, 4);
    int success = mine_succeeds(&drawn);
    if (human(t, i)) {
        show_table(t);
        show_drawn(&drawn, success);
        puts(success ? "Gold mine: four different costs. Keep one." : "Gold mine: no card gained.");
        wait_key();
    }
    choose_drawn(t, i, &drawn, success);
    ui_record(t, i, "Gold mine: %s", success ? "kept a card" : "no match");
}

static void resolve_goods(Table *t, int i, roles role, int bonus)
{
    Player *p = &t->player[i];
    int producing = role == PRODUCER, before = p->hand.size;
    int allowed = action_limit(p, bonus, producing ? AQUEDUCT : TRADING_POST);
    int level = difficulty_at(t, i);
    if (!human(t, i) && (level == EASY || level == PRACTICE)) allowed = 1;
    int count = 0;
    while (count < allowed && !stopped(t) && (producing ? empty_count(p) : goods_count(p))) {
        if (producing && t->supply.next == t->supply.size && !t->supply.discard.size) break;
        int slot = -1;
        if (human(t, i)) {
            slot = choose_human_good(t, role, allowed - count);
        } else {
            for (int j = 0; j < p->built; j++) {
                if (!eligible_good(p, j, role)) continue;
                if (slot < 0 || p->buildings[j] > p->buildings[slot]) slot = j;
            }
        }
        if (slot < 0) break;
        int done = producing ? make_good(p, &t->supply, slot)
                             : sell_good(p, &t->supply, slot, t->market);
        if (!done) break;
        count++;
    }
    int extra = deal(&t->supply, &p->hand, phase_reward(p, role, count));
    ui_record(t, i, "%s %d good(s), drew %d card(s) including %d bonus",
              producing ? "produced" : "sold", count, p->hand.size - before, extra);
}

static void resolve_build(Table *t, int i, int bonus)
{
    Player *p = &t->player[i];
    int level = difficulty_at(t, i);
    BuildPlan plan;
    int wants;
    if (human(t, i)) {
        wants = choose_human_build(t, bonus, &plan);
    } else if (level == EXPERT) {
        plan = expert_turn(t, i).plan;
        wants = plan.building >= 0;
    } else if (level == TACTICAL) {
        wants = tactical_build(p, bonus, t->market, &plan);
    } else {
        wants = (level != PRACTICE || bonus) && plan_cpu_build(p, bonus, level, &plan);
    }
    if (stopped(t)) return;
    if (!wants) {
        ui_record(t, i, "passed on building");
        return;
    }
    int old = plan.replacement < 0 ? -1 : p->buildings[plan.replacement];
    int before = p->hand.size;
    if (!apply_build(p, &t->supply, &plan, bonus)) {
        fputs("Invalid build plan generated.\n", stderr);
        exit(EXIT_FAILURE);
    }
    int extra = p->hand.size - before + plan.paid + 1;
    ui_record(t, i, "built %s%s%s; paid %d card(s), %d good(s); drew %d",
              card_names[plan.building], old < 0 ? "" : " over ",
              old < 0 ? "" : card_names[old], plan.paid, plan.goods_used, extra);
}

void resolve_from(Table *t, int offset)
{
    int players = t->settings.players;
    for (; offset < players && !stopped(t); offset++) {
        int i = (t->leader + offset) % players;
        Player *p = &t->player[i];
        int bonus = i == t->leader ? t->leader_bonus : 0;
        switch (t->role) {
        case BUILDER: resolve_build(t, i, bonus); break;
        case COUNCILLOR: council(t, i, bonus); break;
        case PRODUCER:
        case TRADER: resolve_goods(t, i, (roles)t->role, bonus); break;
        case PROSPECTOR:
            if (bonus) {
                int n = deal(&t->supply, &p->hand, bonus);
                ui_record(t, i, "prospected for %d card(s)", n);
            }
            break;
        }
    }
    if (t->role == TRADER) t->market = (t->market + 1) % 5;
    if (t->role == PROSPECTOR) {
        for (int k = 0; k < players && !stopped(t); k++) mine(t, (t->leader + k) % players);
    }
}

int last_choice(const Table *t)
{
    return t->step + 1 == (t->settings.players == 2 ? 3 : t->settings.players);
}

void next_leader(Table *t)
{
    if (last_choice(t)) {
        t->governor = (t->governor + 1) % t->settings.players;
        t->round++;
        prepare_round(t);
    } else {
        t->step++;
        t->leader = (t->governor + t->step) % t->settings.players;
        t->role = -1;
        t->leader_bonus = 0;
    }
}
