#include "common.h"
#include "overlays/overlay60.h"

/* There are 32 spawn slots per list. The level table only selects lists 5, 6 and 7. */
#define EMPTY_PICKUP { -1, 0, 0, 0 }
#define EMPTY_4 EMPTY_PICKUP, EMPTY_PICKUP, EMPTY_PICKUP, EMPTY_PICKUP
#define EMPTY_16 EMPTY_4, EMPTY_4, EMPTY_4, EMPTY_4

static MultiPickup sDeathMatchPickups[][32] = {
    {
        { 253, 15, 0, 0 }, { 252, 20, 0, 0 }, { 258, 30, 0, 0 },
        { 169, 0, 0, 0 }, { 169, 0, 0, 0 }, { 169, 0, 0, 0 }, { 169, 0, 0, 0 },
        { 169, 0, 0, 0 }, { 169, 0, 0, 0 }, { 169, 0, 0, 0 }, { 169, 0, 0, 0 },
        { 298, 20, 30, 0 }, { 828, 20, 30, 0 },
        EMPTY_PICKUP, EMPTY_PICKUP, EMPTY_PICKUP, EMPTY_16
    },
    {
        { 252, 15, 0, 0 }, { 254, 20, 0, 0 }, { 256, 30, 0, 0 },
        { 169, 0, 0, 0 }, { 169, 0, 0, 0 }, { 169, 0, 0, 0 },
        { 169, 0, 0, 0 }, { 169, 0, 0, 0 }, { 169, 0, 0, 0 },
        { 169, 1, 0, 0 }, { 169, 1, 0, 0 }, { 169, 1, 0, 0 },
        EMPTY_4, EMPTY_16
    },
    {
        { 252, 15, 0, 0 }, { 255, 20, 0, 0 }, { 259, 30, 0, 0 },
        { 169, 0, 0, 0 }, { 169, 0, 0, 0 }, { 169, 0, 0, 0 }, { 169, 0, 0, 0 },
        { 169, 1, 0, 0 }, { 169, 1, 0, 0 }, { 169, 1, 0, 0 },
        { 169, 2, 0, 0 }, { 169, 2, 0, 0 },
        EMPTY_4, EMPTY_16
    },
    {
        { 252, 20, 0, 0 }, { 298, 10, 15, 0 }, { 252, 20, 0, 0 }, { 298, 10, 15, 0 },
        { 252, 20, 0, 0 }, { 298, 10, 15, 0 }, { 252, 20, 0, 0 }, { 298, 10, 15, 0 },
        { 169, 2, 0, 0 }, { 169, 2, 0, 0 }, { 169, 2, 0, 0 }, { 169, 2, 0, 0 },
        EMPTY_4, EMPTY_16
    },
    {
        { 169, 0, 0, 0 }, { 169, 0, 0, 0 }, { 169, 0, 0, 0 }, { 169, 0, 0, 0 },
        { 169, 0, 0, 0 }, { 169, 0, 0, 0 }, { 169, 0, 0, 0 }, { 169, 0, 0, 0 },
        { 169, 0, 0, 0 }, { 169, 0, 0, 0 }, { 169, 0, 0, 0 }, { 169, 0, 0, 0 },
        EMPTY_4, EMPTY_16
    },
    {
        { 250, 60, 0, 0 }, { 258, 30, 0, 0 }, { 256, 30, 0, 0 }, { 261, 30, 0, 0 },
        { 298, 15, 60, 0 }, { 169, 0, 30, 0 }, { 250, 15, 0, 0 },
        EMPTY_PICKUP, EMPTY_4, EMPTY_4, EMPTY_16
    },
    {
        { 257, 30, 0, 0 }, { 253, 30, 0, 0 }, { 254, 30, 0, 0 }, { 291, 30, 0, 0 },
        { 298, 15, 60, 0 }, { 169, 0, 30, 0 }, { 250, 15, 0, 0 },
        EMPTY_PICKUP, EMPTY_4, EMPTY_4, EMPTY_16
    },
    {
        { 251, 30, 0, 0 }, { 255, 30, 0, 0 }, { 252, 30, 0, 0 }, { 293, 30, 0, 0 },
        { 828, 15, 60, 0 }, { 169, 1, 30, 0 }, { 250, 15, 0, 0 },
        EMPTY_PICKUP, EMPTY_4, EMPTY_4, EMPTY_16
    },
    {
        { 252, 30, 0, 0 }, { 258, 30, 0, 0 }, { 261, 30, 0, 0 },
        { 169, 1, 30, 0 }, { 251, 30, 0, 0 },
        EMPTY_PICKUP, EMPTY_PICKUP, EMPTY_PICKUP, EMPTY_4, EMPTY_4, EMPTY_16
    }
};

#define DEATH_MATCH_LEVEL(id) { id, { sDeathMatchPickups[5], sDeathMatchPickups[6], sDeathMatchPickups[7] } }

static MultiObjectTable sDeathMatchLevels[] = {
    DEATH_MATCH_LEVEL(110),
    DEATH_MATCH_LEVEL(144),
    DEATH_MATCH_LEVEL(145),
    DEATH_MATCH_LEVEL(200),
    DEATH_MATCH_LEVEL(221),
    DEATH_MATCH_LEVEL(270),
    DEATH_MATCH_LEVEL(355),
    DEATH_MATCH_LEVEL(356),
    { -1, { NULL, NULL, NULL } }
};

MultiObjectTable *getDeathMatchObjectTable(void) {
    return sDeathMatchLevels;
}
