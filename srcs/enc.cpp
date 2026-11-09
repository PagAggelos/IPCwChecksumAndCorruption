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

enc_args_t* InitEncArgs(size_t my_number, size_t tries, slot_t* direction_1, slot_t* direction_2, slot_t* channel, inner_proccess_communicator_t* communicator)
{
    enc_args_t *temp = new enc_args_t;
    if (temp == nullptr)
        throw std::runtime_error("Failed to initialize enc_args\n");
    temp->my_number = my_number;
    temp->tries = tries;
    temp->input = direction_1;
    temp->output = direction_2;
    temp->channel_output = channel;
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

    if (args->channel_output == nullptr)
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

        new_message.checksum = 1; //Need for calculation

        SendMessage(new_message, arg->output);

        answer_states_t final_state = RetransmitMessage(arg, new_message, arg->output);
    
        if (final_state == answer_states_t::Term)
            break;
    }
    return nullptr;
}

void* ReceivingThread(enc_args_t* arg)
{
    using namespace std;

    while(true)
    {
        message_t new_message = ReceiveMessage(arg->input);

        if (new_message.state != answer_states_t::None && new_message.state != answer_states_t::Failed)
        {
            cout << "came to opposite enc but failed first if\n";
            arg->communicator->answer = new_message.state;
            if (sem_post(&arg->communicator->answer_sem) == -1)
            {
                throw std::runtime_error("semaphore post for communicator->answer failed\n");
            }
            
            if (new_message.state == answer_states_t::Term)
            {
                SendMessage(new_message, arg->channel_output);
                break;
            }
            continue;
        }

        uint32_t calculated_checksum = 1; //Need for calculation
        if (new_message.checksum != calculated_checksum && new_message.state != answer_states_t::Failed)
        {
            cout << "came to opposite enc but failed second if\n";
            new_message.state = answer_states_t::Nack;
            SendMessage(new_message, arg->channel_output);
            continue;
        }

        cout << "came to opposite enc\n";
        SendMessage(new_message, arg->output);

        new_message.state = answer_states_t::Ack;
        SendMessage(new_message, arg->channel_output);

    }

    return nullptr;
}

answer_states_t RetransmitMessage(const enc_args_t* arg, message_t msg, slot_t* slot)
{
    for (auto i{0uz} ; i < arg->tries - 1 ; i++)
    {
        while (sem_wait(&arg->communicator->answer_sem) == -1)
        {
            if (errno != EINTR)
                throw std::runtime_error("semaphore wait for communicator->answer_sem failed\n");
        }

        if (arg->communicator->answer == answer_states_t::Nack)
            SendMessage(msg, slot);
        else
            return arg->communicator->answer;
            
    }

    msg.state = answer_states_t::Failed;
    SendMessage(msg, slot);
    return answer_states_t::Failed;
}

uint32_t CalculateChecksum(const std::string& str)
{
    
}