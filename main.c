#include <errno.h>
#include <string.h>
#include <unistd.h>

#include "rules.h"
#include "conio.h"

static const char *role_names[] = {"Builder", "Councillor", "Producer", "Prospector", "Trader"};

static int human(const Table *table, int index)
{
    return index == 0 && !table->settings.demo;
}

static int stopped(void)
{
    return feof(stdin) || ferror(stdin);
}

static void announce(Table *table, int index, const char *message)
{
    if (table->settings.demo) return;
    show_table(table);
    if (index == 0) printf("You: %s\n", message);
    else printf("CPU %d: %s\n", index, message);
    wait_key();
}

static void discard_down(Table *table, int index, int limit)
{
    Player *p = &table->player[index];
    while (p->hand.size > limit && !stopped()) {
        int id;
        if (human(table, index)) {
            show_table(table);
            printf("You need to discard down to %d cards.\n", limit);
            puts("Please choose one card to discard from your hand.");
            int number = choose_number(1, p->hand.size);
            if (number < 0) return;
            id = card_at(&p->hand, number - 1);
        } else {
            id = empty_count(p) >= 3 ? getMin(&p->hand) : getMax(&p->hand);
        }
        move_card(&p->hand, &table->supply.discard, id);
    }
}

static void prepare_round(Table *table)
{
    for (int role = 0; role < 5; role++) table->available[role] = 1;
    for (int i = 0; i < table->settings.players && !stopped(); i++) {
        Player *p = &table->player[i];
        if (p->ability[CHAPEL] && p->hand.size) {
            int id = -1;
            if (human(table, i)) {
                show_table(table);
                puts("Please choose one card to put in chapel or press 0 to cancel.");
                int number = choose_number(0, p->hand.size);
                if (number > 0) id = card_at(&p->hand, number - 1);
            } else if (p->hand.size > 1) {
                id = p->built < 4 ? getMax(&p->hand) : getMin(&p->hand);
            }
            // The original variant represents donations with points and
            // recycles the card. Permanently removing it can empty the deck.
            if (id >= 0 && move_card(&p->hand, &table->supply.discard, id)) p->chapel++;
        }
        int limit = table->round == 1 ? 4 : (p->ability[TOWER] ? 12 : 7);
        discard_down(table, i, limit);
    }
}

static int select_role(Table *table, int bonus)
{
    static const char *help[] = {
        "Everyone may build one building. The Builder pays one card less.",
        "Everyone keeps one of two cards. The Councillor draws three extra choices.",
        "Everyone may produce a good. The Producer may produce one more.",
        "Only the Prospector draws a card.",
        "Everyone may sell a good. The Trader may sell one more."
    };
    int *available = table->available;
    if (human(table, table->leader)) {
        while (!stopped()) {
            show_table(table);
            puts("Please choose a role:");
            int role = choose_number(1, 5) - 1;
            if (role < 0) return -1;
            if (!available[role]) {
                puts("That role has already been chosen.");
                continue;
            }
            printf("%s: %s\n", role_names[role], help[role]);
            puts("Do you want to choose this one? Press 'y' for yes.");
            if (getch() == 'y') return role;
        }
        return -1;
    }
    const Player *p = &table->player[table->leader];
    BuildPlan plan;
    int level = table->settings.difficulty;
    // Prefer a playable build over a permanently unavailable fifth choice.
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

static void choose_drawn(Table *table, int i, sList *drawn, int keep)
{
    Player *p = &table->player[i];
    for (int k = 0; k < keep && drawn->size; k++) {
        int id;
        if (human(table, i)) {
            show_table(table);
            print_hand(drawn, cost);
            puts("You need to select one of these cards:");
            int number = choose_number(1, drawn->size);
            if (number < 0) break;
            id = card_at(drawn, number - 1);
        } else {
            id = empty_count(p) >= 2 ? getMax(drawn) : getMin(drawn);
        }
        move_card(drawn, &p->hand, id);
    }
    move_all(drawn, &table->supply.discard);
}

static void council(Table *table, int i, int bonus)
{
    Player *p = &table->player[i];
    int draw = 2 + 3 * bonus, keep = 1 + !!p->ability[PREFECTURE];
    if (p->ability[ARCHIVE]) {
        int limit = p->hand.size + keep;
        deal(&table->supply, &p->hand, draw);
        discard_down(table, i, limit);
    } else {
        sList drawn = {0};
        deal(&table->supply, &drawn, draw);
        choose_drawn(table, i, &drawn, keep);
    }
}

static void mine(Table *table, int i)
{
    if (!table->player[i].ability[GOLD_MINE]) return;
    sList drawn = {0};
    deal(&table->supply, &drawn, 4);
    int success = mine_succeeds(&drawn);
    if (human(table, i)) {
        show_table(table);
        print_hand(&drawn, cost);
        puts(success ? "Gold mine: four distinct costs. Keep one card." : "Gold mine: no card gained.");
        wait_key();
    }
    choose_drawn(table, i, &drawn, success);
}

static int choose_slot(Table *table, int i, roles role)
{
    const Player *p = &table->player[i];
    if (human(table, i)) {
        show_table(table);
        if (role == PRODUCER) {
            puts("Choose one empty production building or press '0' to skip.");
        } else {
            const uint8_t *price = prices[table->market];
            printf("Indigo: %d  Sugar: %d  Tobacco: %d  Coffee: %d  Silver: %d\n",
                   price[0], price[1], price[2], price[3], price[4]);
            puts("Choose one building with goods to sell or press '0' to skip.");
        }
        return choose_number(0, p->built) - 1;
    }
    int best = -1;
    for (int slot = 0; slot < p->built; slot++) {
        int id = p->buildings[slot];
        if (id > SILVER_SMELTER || (role == PRODUCER) != (p->goods[slot] < 0)) continue;
        if (best < 0 || id > p->buildings[best]) best = slot;
    }
    return best;
}

static void resolve_goods(Table *table, int i, roles role, int bonus)
{
    Player *p = &table->player[i];
    int producing = role == PRODUCER;
    int allowed = action_limit(p, bonus, producing ? AQUEDUCT : TRADING_POST);
    if (!human(table, i) && table->settings.difficulty) allowed = 1;
    int count = 0;
    while (count < allowed && (producing ? empty_count(p) : goods_count(p))) {
        int slot = choose_slot(table, i, role);
        if (slot < 0) break;
        if (producing && table->supply.next == table->supply.size && !table->supply.discard.size)
            break;
        int done = producing ? make_good(p, &table->supply, slot)
                             : sell_good(p, &table->supply, slot, table->market);
        if (done) count++;
        else if (human(table, i)) announce(table, i, "Choose an eligible building.");
        else break;
    }
    int extra = deal(&table->supply, &p->hand, phase_reward(p, role, count));
    if (!table->settings.demo) {
        char message[96];
        snprintf(message, sizeof(message), "%s %d good(s). Bonus cards: %d.",
                 producing ? "Produced" : "Sold", count, extra);
        announce(table, i, message);
    }
}

static void resolve_phase(Table *table, roles role, int library_active)
{
    int players = table->settings.players;
    for (int offset = 0; offset < players && !stopped(); offset++) {
        int i = (table->leader + offset) % players;
        Player *p = &table->player[i];
        int bonus = privilege(p, i == table->leader, library_active);
        switch (role) {
        case BUILDER: {
            BuildPlan plan;
            int wants;
            if (human(table, i)) wants = choose_human_build(table, bonus, &plan);
            else if (table->settings.difficulty == 2 && !bonus) wants = 0;
            else wants = plan_cpu_build(p, bonus, table->settings.difficulty, &plan);
            int built = wants && apply_build(p, &table->supply, &plan, bonus);
            announce(table, i, built ? "Built a building." : "Skipped building.");
            break;
        }
        case COUNCILLOR:
            council(table, i, bonus);
            break;
        case PRODUCER:
        case TRADER:
            resolve_goods(table, i, role, bonus);
            break;
        case PROSPECTOR:
            if (bonus) {
                deal(&table->supply, &p->hand, bonus);
                announce(table, i, "Prospected.");
            }
            break;
        }
    }
    if (role == TRADER) table->market = (table->market + 1) % 5;
    if (role == PROSPECTOR) {
        for (int k = 0; k < players && !stopped(); k++)
            mine(table, (table->leader + k) % players);
    }
}

static void trace_phase(const Table *table, int role)
{
    printf("Round %d | Player %d | %s", table->round, table->leader + 1, role_names[role]);
    for (int i = 0; i < table->settings.players; i++) {
        const Player *p = &table->player[i];
        printf(" | P%d: %d buildings, %d cards, %d goods", i + 1,
               p->built, p->hand.size, goods_count(p));
    }
    puts("");
}

static int game(game_setting settings)
{
    Table table;
    init_table(&table, settings);
    int players = settings.players;
    int result = EXIT_SUCCESS;
    while (!stopped()) {
        prepare_round(&table);
        // With two players the governor picks twice, without a second Library bonus.
        int phases = players == 2 ? 3 : players;
        for (int k = 0; k < phases && !stopped(); k++) {
            table.leader = (table.governor + k) % players;
            int library_active = k < players;
            int role = select_role(&table, privilege(&table.player[table.leader], 1, library_active));
            if (role < 0) goto done;
            table.available[role] = 0;
            if (!human(&table, table.leader)) announce(&table, table.leader, role_names[role]);
            resolve_phase(&table, (roles)role, library_active);
            if (stopped()) goto done;
            if (!table_is_valid(&table)) {
                fputs("Inconsistent card or building counts.\n", stderr);
                result = EXIT_FAILURE;
                goto done;
            }
            if (settings.trace) trace_phase(&table, role);
            // Finish everyone's Builder action before checking every player.
            if (role == BUILDER) {
                for (int i = 0; i < players; i++) {
                    if (table.player[i].built >= MAX_BUILDINGS) {
                        end_game(&table);
                        goto done;
                    }
                }
            }
        }
        if (stopped()) break;
        if (!settings.demo) {
            show_table(&table);
            puts("This round ends. Press Esc to return to main menu or else to continue...");
            if (getch() == 27) break;
        } else if (table.round >= 1000) {
            fputs("Demo made no progress within 1000 rounds.\n", stderr);
            result = EXIT_FAILURE;
            break;
        }
        table.governor = (table.governor + 1) % players;
        table.round++;
    }
done:
    free_table(&table);
    return result;
}

static int parse_unsigned(const char *text, uint32_t *result)
{
    if (!text[0] || strspn(text, "0123456789") != strlen(text)) return 0;
    errno = 0;
    unsigned long value = strtoul(text, NULL, 10);
    if (errno || value > UINT32_MAX) return 0;
    *result = (uint32_t)value;
    return 1;
}

static void usage(FILE *stream)
{
    fputs("Usage: ./Sanjuan [--play | --demo [--trace]] [--players 2|3|4] [--seed UINT32]\n"
          "                 [--difficulty normal|easy|practice]\n"
          "No mode flag opens the menu. --play starts directly. --demo runs all seats as CPU.\n", stream);
}

int main(int argc, char **argv)
{
    game_setting settings = {.players = 4, .seed = (uint32_t)time(NULL)};
    int play = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) {
            usage(stdout);
            return 0;
        } else if (!strcmp(argv[i], "--demo")) {
            settings.demo = 1;
        } else if (!strcmp(argv[i], "--trace")) {
            settings.trace = 1;
        } else if (!strcmp(argv[i], "--play")) {
            play = 1;
        } else if (!strcmp(argv[i], "--players") && i + 1 < argc) {
            uint32_t count;
            if (!parse_unsigned(argv[++i], &count) || count < 2 || count > 4) goto invalid;
            settings.players = (uint8_t)count;
        } else if (!strcmp(argv[i], "--seed") && i + 1 < argc) {
            if (!parse_unsigned(argv[++i], &settings.seed)) goto invalid;
        } else if (!strcmp(argv[i], "--difficulty") && i + 1 < argc) {
            const char *value = argv[++i];
            if (!strcmp(value, "normal")) settings.difficulty = 0;
            else if (!strcmp(value, "easy")) settings.difficulty = 1;
            else if (!strcmp(value, "practice")) settings.difficulty = 2;
            else goto invalid;
        } else goto invalid;
    }
    if ((play && settings.demo) || (settings.trace && !settings.demo)) goto invalid;
    srand(settings.seed);
    if (settings.demo || play) {
        printf("Seed: %u | Players: %u\n", settings.seed, (unsigned)settings.players);
        return game(settings);
    }
    while (!stopped()) {
        main_menu();
        int key = getch();
        if (key == EOF || key == '0') break;
        if (key == '1' && game(settings) != EXIT_SUCCESS) return EXIT_FAILURE;
        if (key == '2') setting(&settings);
        if (key == '3') intro();
    }
    if (isatty(STDOUT_FILENO)) bye();
    return 0;
invalid:
    usage(stderr);
    return 2;
}
