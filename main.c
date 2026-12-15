#include <errno.h>
#include <string.h>
#include <unistd.h>

#include "conio.h"
#include "engine.h"
#include "ui.h"

static void trace_phase(const Table *t)
{
    printf("Round %d | Player %d | %s%s", t->round, t->leader + 1, role_names[t->role],
           t->leader_bonus == 2 ? " + Library" : "");
    for (int i = 0; i < t->settings.players; i++) {
        const Player *p = &t->player[i];
        printf(" | P%d: %d buildings, %d cards, %d goods, %d VP", i + 1,
               p->built, p->hand.size, goods_count(p), score_breakdown(p).total);
    }
    puts("");
}

static int game(game_setting settings)
{
    Table table;
    init_table(&table, settings);
    if (!settings.demo) ui_begin(&table);
    int result = EXIT_SUCCESS;
    prepare_round(&table);
    while (settings.demo || !quitting()) {
        RoleChoice choice = select_role(&table);
        if (!settings.demo && quitting()) break;
        if (!begin_phase(&table, choice)) {
            fputs("The chosen role or privilege is not available.\n", stderr);
            result = EXIT_FAILURE;
            break;
        }
        resolve_from(&table, 0);
        if (!settings.demo && quitting()) break;
        if (!table_is_valid(&table)) {
            fputs("Inconsistent card or building counts.\n", stderr);
            result = EXIT_FAILURE;
            break;
        }
        if (settings.trace) trace_phase(&table);
        if (finished(&table)) {
            end_game(&table);
            break;
        }
        if (last_choice(&table)) {
            if (!settings.demo && !ui_round_end()) break;
            if (settings.demo && table.round >= 1000) {
                fputs("Demo made no progress within 1000 rounds.\n", stderr);
                result = EXIT_FAILURE;
                break;
            }
        }
        next_leader(&table);
    }
    if (!settings.demo) ui_end();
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
          "                 [--difficulty normal|easy|practice|tactical|expert]\n"
          "                 [--rollouts 1..64] [--expert-seat N] [--ai-stats]\n"
          "No mode opens the menu. --play starts directly. --demo runs all seats as CPU.\n"
          "Expert searches 12 sampled worlds per candidate by default.\n"
          "--expert-seat N: demo only, one Expert vs the selected non-Expert level.\n"
          "--ai-stats: demo with Expert only; adds nondeterministic decision timings.\n"
          "During play press ? for help, ! for history, = for scores, Q to leave.\n", stream);
}

int main(int argc, char **argv)
{
    game_setting settings = {.players = 4, .seed = (uint32_t)time(NULL),
                             .rollouts = DEFAULT_ROLLOUTS};
    int play = 0;
    for (int i = 1; i < argc; i++) {
        uint32_t count;
        if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) {
            usage(stdout);
            return 0;
        } else if (!strcmp(argv[i], "--demo")) {
            settings.demo = 1;
        } else if (!strcmp(argv[i], "--trace")) {
            settings.trace = 1;
        } else if (!strcmp(argv[i], "--ai-stats")) {
            settings.ai_stats = 1;
        } else if (!strcmp(argv[i], "--play")) {
            play = 1;
        } else if (!strcmp(argv[i], "--players") && i + 1 < argc) {
            if (!parse_unsigned(argv[++i], &count) || count < 2 || count > 4) goto invalid;
            settings.players = (uint8_t)count;
        } else if (!strcmp(argv[i], "--seed") && i + 1 < argc) {
            if (!parse_unsigned(argv[++i], &settings.seed)) goto invalid;
        } else if (!strcmp(argv[i], "--rollouts") && i + 1 < argc) {
            if (!parse_unsigned(argv[++i], &count) || !count || count > MAX_ROLLOUTS) goto invalid;
            settings.rollouts = (uint8_t)count;
        } else if (!strcmp(argv[i], "--expert-seat") && i + 1 < argc) {
            if (!parse_unsigned(argv[++i], &count) || !count || count > MAX_PLAYERS) goto invalid;
            settings.expert_seat = (uint8_t)count;
        } else if (!strcmp(argv[i], "--difficulty") && i + 1 < argc) {
            const char *value = argv[++i];
            if (!strcmp(value, "normal")) settings.difficulty = NORMAL;
            else if (!strcmp(value, "easy")) settings.difficulty = EASY;
            else if (!strcmp(value, "practice")) settings.difficulty = PRACTICE;
            else if (!strcmp(value, "expert")) settings.difficulty = EXPERT;
            else if (!strcmp(value, "tactical")) settings.difficulty = TACTICAL;
            else goto invalid;
        } else goto invalid;
    }
    if ((play && settings.demo) || (settings.trace && !settings.demo)) goto invalid;
    if (settings.expert_seat && (!settings.demo || settings.expert_seat > settings.players ||
                                 settings.difficulty == EXPERT)) goto invalid;
    if (settings.ai_stats && (!settings.demo ||
        (!settings.expert_seat && settings.difficulty != EXPERT))) goto invalid;
    srand(settings.seed);
    if (settings.demo || play) {
        printf("Seed: %u | Players: %u\n", settings.seed, (unsigned)settings.players);
        return game(settings);
    }
    while (!feof(stdin) && !ferror(stdin)) {
        main_menu();
        printf("Players: %u | Opponents: %s | Seed: %u\n",
               settings.players, level_names[settings.difficulty], settings.seed);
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
