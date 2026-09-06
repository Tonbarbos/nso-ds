#pragma once
#include <stdint.h>
#define N_ACTIONS 6
typedef struct {
    const char *id, *label, *desc;
    int8_t time, follower, stress, yami, favor;
} action_t;
extern const action_t actions[N_ACTIONS];
