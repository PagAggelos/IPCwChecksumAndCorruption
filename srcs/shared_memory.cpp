#include "../headers/shared_memory.hpp"

message_t InitMessage(size_t sender, size_t msg_length, std::string msg, uint32_t checksum, answer_states_t state)
{
    message_t temp;
    temp.sender = sender; temp.msg_length = msg_length;
    if (msg_length >= MAX_TEXT)
        throw std::runtime_error("message can't be bigger than 1024 characters\n");

    msg.copy(temp.msg, msg_length);
    temp.msg[msg_length] = '\0';
    temp.checksum = checksum; temp.state = state;
    return temp;
}

void InitSlot(slot_t& slot)
{
    if (sem_init(&slot.empty, 1, 1) == -1)
        throw std::runtime_error("Failed to initialize semaphore\n");
    if (sem_init(&slot.full, 1, 0) == -1)
    {
        sem_destroy(&slot.empty);
        throw std::runtime_error("Failed to initialize semaphore\n");
    }
}

void InitializeSharedMemory(shared_memory_t* shared)
{
    InitSlot(shared->p1_to_enc1);

    InitSlot(shared->enc1_to_p1);
    InitSlot(shared->enc1_to_chan);

    InitSlot(shared->chan_to_enc1);
    InitSlot(shared->chan_to_enc2);

    InitSlot(shared->enc2_to_chan);
    InitSlot(shared->enc2_to_p2);

    InitSlot(shared->p2_to_enc2);

    if (sem_init(&shared->processes_finished, 1, 0) == -1)
        throw std::runtime_error("sem_init failed");
}

shared_memory_t* GenerateSharedMemory(const std::string& shmem_name)
{

    int fd = shm_open(shmem_name.c_str(), O_CREAT | O_EXCL | O_RDWR, 0600);
    if (fd == -1)
        throw std::runtime_error("Failed shm_open\n");
    
    if (ftruncate(fd, sizeof(shared_memory_t)) == -1)
    {
        close(fd);
        shm_unlink(shmem_name.c_str());
        throw std::runtime_error("Failed to truncate shared memory\n");
    }

    void * address = mmap(nullptr, sizeof(shared_memory_t), PROT_READ | PROT_WRITE,
                          MAP_SHARED, fd, 0);

    close(fd);
    if (address == MAP_FAILED)
    {
        shm_unlink(shmem_name.c_str());
        throw std::runtime_error("Failed to map address to shared memory\n");
    }
    return static_cast<shared_memory_t*>(address);
}

shared_memory_t* AttachToSharedMemory(const std::string& shmem_name)
{
    int fd = shm_open(shmem_name.c_str(), O_RDWR, 0600);
    if (fd == -1)
    {
        if (errno == ENOENT)
            throw std::runtime_error("Start is not running or shared memory does not exist\n");
        throw std::runtime_error("Failed shm_open\n");
    }
    void * address = mmap(nullptr, sizeof(shared_memory_t), PROT_READ | PROT_WRITE,
                          MAP_SHARED, fd, 0);

    close(fd);
    if (address == MAP_FAILED)
        throw std::runtime_error("Failed to map address to shared memory\n");
    return static_cast<shared_memory_t*>(address);
}

void DetachSharedMemory(shared_memory_t* shared)
{
    if (munmap(shared, sizeof(shared_memory_t)) == -1)
        throw std::runtime_error("munmap failed");
}

void DestroySharedMemory(shared_memory_t* shared)
{
    auto destroy_slot = [](slot_t& slot)
    {
        if (sem_destroy(&slot.empty) == -1)
            throw std::runtime_error("sem_destroy(empty) failed");

        if (sem_destroy(&slot.full) == -1)
            throw std::runtime_error("sem_destroy(full) failed");
    };

    destroy_slot(shared->p1_to_enc1);
    destroy_slot(shared->enc1_to_p1);

    destroy_slot(shared->enc1_to_chan);
    destroy_slot(shared->chan_to_enc1);

    destroy_slot(shared->chan_to_enc2);
    destroy_slot(shared->enc2_to_chan);

    destroy_slot(shared->enc2_to_p2);
    destroy_slot(shared->p2_to_enc2);
}

void UnlinkSharedMemory(const std::string& name)
{
    if (shm_unlink(name.c_str()) == -1)
        throw std::runtime_error("shm_unlink failed");
}

void SendMessage(const message_t& msg, slot_t* slot)
{
    while (sem_wait(&slot->empty) == -1)
    {
        if (errno != EINTR)
            throw std::runtime_error("semaphore wait for slot->empty failed in send\n");
    }

    slot->message = msg;

    if (sem_post(&slot->full) == -1)
        throw std::runtime_error("semaphore post for slot->full failed in send\n");
}

message_t ReceiveMessage(slot_t* slot)
{
    while (sem_wait(&slot->full) == -1)
    {
        if (errno != EINTR)
            throw std::runtime_error("semaphore wait for slot->full failed in receive\n");
    }

    message_t msg = slot->message;

    if (sem_post(&slot->empty) == -1)
        throw std::runtime_error("semaphore post for slot->empty failed in receive\n");

    return msg;
}