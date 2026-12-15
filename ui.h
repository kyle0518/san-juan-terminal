#pragma once

#include "rules.h"

extern const char *const role_names[5];
extern const char *const level_names[LEVELS];
extern const char *const card_names[CARD_TYPES];
void ui_begin(Table *t);
void ui_end(void);
int quitting(void);
void ui_record(const Table *t, int seat, const char *format, ...);
void show_table(const Table *t);
void show_history(void);
void end_game(Table *t);
int ui_confirm(const char *question);
int ui_round_end(void);
int choose_number(int min, int max);
int choose_human_build(Table *t, int bonus, BuildPlan *plan);
int choose_human_good(Table *t, roles role, int remaining);
int choose_human_role(Table *t);
void show_drawn(const sList *cards, int keep);
