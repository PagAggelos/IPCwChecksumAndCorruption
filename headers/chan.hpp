#pragma once

#include <string>
#include <stdexcept>
#include <random>
#include <pthread.h>
#include <semaphore.h>

#include "shared_memory.hpp"
#include "start.hpp"

typedef struct chan_args_t
{
    float corrupt_propability;

    slot_t* input;
    slot_t* output;
} chan_args_t;

chan_args_t* InitChanArgs(float corrupt_propability, slot_t* direction_1, slot_t* direction_2);

void DestroyChanArgs(chan_args_t* chan_args);

void *Chan(void* arg);

