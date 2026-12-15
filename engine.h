#pragma once

#include "rules.h"

typedef struct { int role, double_privilege; } RoleChoice;

// The live game and the lookahead policy use these same phase transitions.
int difficulty_at(const Table *t, int seat);
void prepare_round(Table *t);
RoleChoice select_role(Table *t);
int begin_phase(Table *t, RoleChoice choice);
void resolve_from(Table *t, int offset);
void next_leader(Table *t);
int last_choice(const Table *t);
