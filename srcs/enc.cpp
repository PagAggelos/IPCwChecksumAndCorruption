#include "../headers/enc.hpp"

inner_proccess_communicator_t* InitInnerProcessCommunicator()
{
    inner_proccess_communicator_t* communicator = new inner_proccess_communicator_t;
    if (communicator == nullptr)
        throw std::runtime_error("Failed to initialize communicator\n");
    if (sem_init(&communicator->answer_sem, 0, 0) == -1)
        throw std::runtime_error("Failed to initialize semaphore\n");
    communicator->answer = answer_states_t::None;

    return communicator;
}

enc_args_t* InitEncArgs(size_t my_number, size_t tries, bool goes_out, slot_t* direction_1, slot_t* direction_2, slot_t* answer, inner_proccess_communicator_t* communicator)
{
    enc_args_t *temp = new enc_args_t;
    if (temp == nullptr)
        throw std::runtime_error("Failed to initialize enc_args\n");
    temp->my_number = my_number;
    temp->tries = tries;
    temp->goes_out = goes_out;
    temp->input = direction_1;
    temp->output = direction_2;
    temp->answer_slot = answer;
    temp->communicator = communicator;

    return temp;
}

void DestroyEncArgs(enc_args_t* enc_args)
{
    sem_destroy(&enc_args->communicator->answer_sem);
    delete enc_args;
}

EncoderSlots GetEncoderSlots(shared_memory_t* shmem, size_t id)
{
    if (id == 1)
    {
        return { &shmem->p1_to_enc1, &shmem->enc1_to_p1,
                 &shmem->chan_to_enc1, &shmem->enc1_to_chan};
    }

    if (id == 2)
    {
        return { &shmem->p2_to_enc2, &shmem->enc2_to_p2,
                 &shmem->chan_to_enc2, &shmem->enc2_to_chan};
    }

    throw std::invalid_argument("Invalid encoder ID");
}

void *Enc(void* arg)
{
    enc_args_t* args = static_cast<enc_args_t*>(arg);

    if (!args->goes_out)
        SendingThread(args);
    else
        ReceivingThread(args);

    return nullptr;
}

void* SendingThread(enc_args_t* arg)
{
    using namespace std;

    while(true)
    {
        message_t new_message = ReceiveMessage(arg->input);
        
        cout << "enc got the message\n";

        string str(new_message.msg, new_message.msg_length);
        new_message.checksum = CalculateChecksum(str);

        answer_states_t final_state = RetransmitMessage(arg, new_message, arg->output);

        if (final_state == answer_states_t::Failed)
        {
            new_message.state = answer_states_t::Failed;
            SendMessage(new_message, arg->answer_slot);
        }
        
        if (new_message.state == answer_states_t::Term)
        {
            cout << "enc Sender " + to_string(arg->my_number) + "came here\n";
            break;
        }
    }
    return nullptr;
}

void* ReceivingThread(enc_args_t* arg)
{
    using namespace std;

    while(true)
    {
        message_t new_message = ReceiveMessage(arg->input);

        if (new_message.state == answer_states_t::Failed)
        {
            if (arg->my_number == new_message.sender)
                SendMessage(new_message, arg->output);
            else
                SendMessage(new_message, arg->answer_slot);

            continue;
        }

        if (new_message.state == answer_states_t::Term)
        {
            SendMessage(new_message, arg->output);
            SendMessage(new_message, arg->answer_slot);

            cout << "enc Receiver " + to_string(arg->my_number) + " came here\n";
            break;
        }

        if (new_message.state != answer_states_t::None)
        {
            arg->communicator->answer = new_message.state;
            if (sem_post(&arg->communicator->answer_sem) == -1)
                throw std::runtime_error("semaphore post for communicator->answer failed\n");
            
            continue;
        }

        string str(new_message.msg, new_message.msg_length);

        uint32_t calculated_checksum = CalculateChecksum(str);
        if (new_message.checksum != calculated_checksum)
        {
            new_message.state = answer_states_t::Nack;
            SendMessage(new_message, arg->answer_slot);
            continue;
        }

        SendMessage(new_message, arg->output);

        new_message.state = answer_states_t::Ack;
        SendMessage(new_message, arg->answer_slot);

    }

    return nullptr;
}

answer_states_t RetransmitMessage(const enc_args_t* arg, message_t msg, slot_t* slot)
{
    for (size_t i = 0 ; i < arg->tries ; i++)
    {

        SendMessage(msg, slot);

        while (sem_wait(&arg->communicator->answer_sem) == -1)
        {
            if (errno != EINTR)
                throw std::runtime_error("semaphore wait for communicator->answer_sem failed\n");
        }

        if (arg->communicator->answer == answer_states_t::Nack)
            SendMessage(msg, slot);
        else if (arg->communicator->answer == answer_states_t::Ack)
            return answer_states_t::Ack;
        else if (arg->communicator->answer == answer_states_t::Term)
            return answer_states_t::Term;
            
    }

    return answer_states_t::Failed;
}

uint32_t CalculateChecksum(const std::string& str)
{
    uint32_t crc = 0xFFFFFFFFu;

    for (unsigned char byte : str)
    {
        crc ^= byte;

        for (int i = 0; i < 8; ++i)
        {
            if (crc & 1u)
                crc = (crc >> 1) ^ 0xEDB88320u;
            else
                crc >>= 1;
        }
    }

    return crc ^ 0xFFFFFFFFu;
}