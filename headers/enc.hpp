#pragma once

#include <iostream>
#include <string>
#include <stdexcept>
#include <pthread.h>
#include <semaphore.h>

#include "shared_memory.hpp"
#include "start.hpp"

typedef struct inner_proccess_communicator_t
{
    sem_t answer_sem;
    answer_states_t answer;
} inner_proccess_communicator_t;

inner_proccess_communicator_t* InitInnerProcessCommunicator();

typedef struct enc_args_t
{
    size_t my_number;
    size_t tries;
    bool goes_out;

    inner_proccess_communicator_t* communicator;
    
    slot_t* input;
    slot_t* output;

    slot_t* answer_slot;

} enc_args_t;

enc_args_t* InitEncArgs(size_t my_number, size_t tries, bool goes_out, slot_t* direction_1, slot_t* direction_2, slot_t* answer, inner_proccess_communicator_t* communicator);

void DestroyEncArgs(enc_args_t* enc_args);

struct EncoderSlots
{
    slot_t* from_user;
    slot_t* to_user;
    slot_t* from_channel;
    slot_t* to_channel;
};

EncoderSlots GetEncoderSlots(shared_memory_t* shmem, size_t id);

void *Enc(void* arg);

void *ReceivingThread(enc_args_t* args);

void *SendingThread(enc_args_t* args);

answer_states_t RetransmitMessage(const enc_args_t* arg, message_t msg, slot_t* slot);

uint32_t CalculateChecksum(const std::string& str);