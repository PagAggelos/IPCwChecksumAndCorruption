#include "../headers/chan.hpp"

chan_args_t* InitChanArgs(float corrupt_propability, slot_t* direction_1, slot_t* direction_2)
{
    chan_args_t* temp = new chan_args_t;
    if (temp == nullptr)
        throw std::runtime_error("Failed to initialize chan_args\n");
    temp->corrupt_propability = corrupt_propability;
    temp->input = direction_1;
    temp->output = direction_2;

    return temp;
}

void DestroyChanArgs(chan_args_t* chan_args)
{
    delete chan_args;
}


void *Chan(void* arg)
{
    using namespace std;
    chan_args_t* my_args = static_cast<chan_args_t*>(arg);

    random_device rd;
    mt19937_64 rng(rd());

    bernoulli_distribution corrupt(my_args->corrupt_propability);
    uniform_int_distribution<int> byte_dist(0, 255);

    while(true)
    {
        message_t new_message = ReceiveMessage(my_args->input);

        if (new_message.state == answer_states_t::None)
        {
            for (size_t i = 0 ; i < new_message.msg_length ; i++)
            {
                if (!corrupt(rng))
                    continue;

                unsigned char original_character = new_message.msg[i];
                unsigned char corrupt_character;

                do 
                {
                    corrupt_character = static_cast<unsigned char> (byte_dist(rng));
                } while (corrupt_character == original_character);

                new_message.msg[i] = corrupt_character;
            }

            uint32_t corrupted_checksum = new_message.checksum;

            for (size_t i = 0; i < sizeof(uint32_t); ++i)
            {
                if (corrupt(rng))
                {
                    uint32_t mask = UINT32_C(0xFF) << (8 * i);

                    unsigned char original_checksum =static_cast<unsigned char>((corrupted_checksum >> (8 * i)) & 0xFF);

                    unsigned char corrupt_checksum;

                    do
                    {
                        corrupt_checksum = static_cast<unsigned char>(byte_dist(rng));
                    }
                    while (corrupt_checksum == original_checksum);

                    corrupted_checksum = (corrupted_checksum & ~mask) | (static_cast<uint32_t>(corrupt_checksum) << (8 * i));
                }
            }

            new_message.checksum = corrupted_checksum;
        }

        SendMessage(new_message, my_args->output);

        if (new_message.state == answer_states_t::TermAck)
            break;
    }

    return nullptr;
}