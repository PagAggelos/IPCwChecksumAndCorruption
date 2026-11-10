#pragma once

#include <pthread.h>
#include <stdexcept>
#include <string>
#include <semaphore.h>
#include <cstdint>
#include <cstddef>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <unistd.h>

constexpr size_t MAX_TEXT = 1025;

enum answer_states_t
{
    None,
    Ack,
    Nack,
    TermReq, //Request termination
    TermAck, //Acknowledge termination
    Failed,
};

typedef struct message_t
{
    size_t sender;
    size_t sequence_id;
    size_t msg_length;
    char msg[MAX_TEXT];
    uint32_t checksum;
    answer_states_t state;
} message_t;

message_t InitMessage(size_t sender, size_t sequence_id, size_t msg_length, std::string msg, uint32_t checksum, answer_states_t state);

typedef struct slot_t
{
    sem_t empty;
    sem_t full;
    message_t message;
} slot_t;

void InitSlot(slot_t& slot);

typedef struct shared_memory_t
{
    slot_t p1_to_enc1;

    slot_t enc1_to_p1;
    slot_t enc1_to_chan;

    slot_t chan_to_enc1;
    slot_t chan_to_enc2;

    slot_t enc2_to_chan;
    slot_t enc2_to_p2;

    slot_t p2_to_enc2;

    sem_t processes_finished;
} shared_memory_t;

void InitializeSharedMemory(shared_memory_t* shared);
shared_memory_t* GenerateSharedMemory(const std::string& shmem_name);
shared_memory_t* AttachToSharedMemory(const std::string& shmem_name);

void DetachSharedMemory(shared_memory_t* shared);
void DestroySharedMemory(shared_memory_t* shared);
void UnlinkSharedMemory(const std::string& name);

void SendMessage(const message_t& msg, slot_t* slot);

message_t ReceiveMessage(slot_t* slot);