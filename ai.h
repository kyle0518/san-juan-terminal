#pragma once

#include "engine.h"

// No live pointers, deal seed, discard identities, hidden goods, opponent hands
// or deck order. Only the acting seat's own hand crosses this boundary.
typedef struct {
    int built, hand_size, chapel;
    int buildings[MAX_BUILDINGS], occupied[MAX_BUILDINGS];
} PublicTown;

typedef struct {
    int actor, players, governor, leader, round, step, role, leader_bonus, market;
    int available[5], library_used[MAX_PLAYERS];
    int supply_size, discard_size;
    PublicTown town[MAX_PLAYERS];
    int hand[DECK_SIZE];
} Observation;

typedef struct {
    RoleChoice choice;
    BuildPlan plan; // building = -1 is a legal pass
    int candidates, rollouts;
} Decision;

void observe(const Table *t, int seat, Observation *view);
int sample_world(const Observation *view, uint32_t seed, Table *world);
Decision search_move(const Observation *view, int samples);
RoleChoice tactical_role(const Table *t);
int tactical_build(const Player *p, int bonus, int market, BuildPlan *out);
int rank_card(const Player *p, const sList *options, int keep);
