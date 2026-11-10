# Reliable Message Exchange with POSIX Shared Memory

A C++ implementation of bidirectional interprocess messaging using **POSIX shared memory**, **process-shared semaphores**, a simulated unreliable channel, and **stop-and-wait retransmission**.

## Requirements

- Linux with POSIX shared memory and unnamed semaphore support
- `g++` with C++23/C++2c support (the supplied Makefile uses `-std=c++2a`)
- `make`

## Build and run

```bash
make
```

Run the coordinator in one terminal:

```bash
./start -p 0.05 -n 10
```

Then connect the two users in **separate terminals**:

```bash
./proc 1
./proc 2
```

Enter text in either user terminal to send it to the other. Type **`TERM`** to request conversation shutdown. Messages must contain fewer than **1025 bytes** (maximum 1024 bytes); the implementation uses a fixed-size character array.

`-p` is the independent corruption probability per transmitted data/checksum byte, between `0` and `1`; `-n` is the maximum number of transmission attempts per data message.
> Start the coordinator before connecting either user. The two user processes must each connect once for normal shutdown and cleanup.

## Architecture

```text
P1 <--> ENC1 <--> CHAN <--> ENC2 <--> P2
```

- **P1 / P2:** independent user processes, each with a keyboard-input thread and an incoming-message thread.
- **ENC1 / ENC2:** forked by `start`; each uses one thread for outgoing user messages and one for incoming channel messages.
- **CHAN:** forked by `start`; two threads relay traffic in opposite directions, corrupting only DATA (`None`) packets.
- **start:** creates and initializes shared memory, forks ENC1, ENC2 and CHAN, waits for their exit and for both user-process completion notifications, then destroys synchronization objects and unlinks shared memory.

One POSIX shared-memory object contains eight **single-message slots**, one per directed connection:

```text
p1_to_enc1     enc1_to_p1
enc1_to_chan   chan_to_enc1
chan_to_enc2   enc2_to_chan
enc2_to_p2     p2_to_enc2
```

Each slot contains a message and two process-shared semaphores: `empty` (initial value 1) and `full` (initial value 0). Producers wait on `empty`, write a message and post `full`; consumers wait on `full`, read the message and post `empty`. This provides blocking synchronization without busy waiting.

## Message delivery and error detection

A message includes sender ID, payload length, up to 1024 payload bytes, a 32-bit checksum and a control state (`None`, `Ack`, `Nack`, `Failed`, `TermReq`, `TermAck`).

For ordinary DATA messages:

1. The sending encoder computes **CRC32** over the payload bytes.
2. CHAN independently decides whether to replace each payload byte and each of the four checksum bytes, with probability `p`. A replacement is always different from the original byte.
3. The receiving encoder recomputes CRC32 and returns `Ack` if it matches or `Nack` if it does not.
4. The sending encoder waits for the response and retries after `Nack`, up to `n` attempts.
5. If all attempts fail, the sender's local process receives a `Failed` notification.

CHAN leaves control packets uncorrupted. Each CHAN direction has its own `std::mt19937_64` generator and uses `std::bernoulli_distribution` for corruption decisions.

CRC32 detects many accidental transmission errors, but it is not cryptographically secure and cannot detect every possible corruption. Sequence IDs are stored in messages, but the provided receiver code does **not** use them to deduplicate deliveries or validate acknowledgment correspondence.

## Termination and cleanup

The current protocol uses `TermReq` to request shutdown and `TermAck` to acknowledge it. The user-side input thread is cancelled using deferred POSIX thread cancellation after the receiving thread exits; cancellation is disabled while manipulating shared-memory messages. Each user process posts `processes_finished` after joining its threads. `start` waits for two such notifications and for its three child processes before destroying shared semaphores and unlinking the shared-memory object.

## Make targets

| Target | Purpose |
|---|---|
| `make` | Build `start` and the `proc` symlink |
| `make run` | Build and run `./start -p 0.5 -n 1000` |
| `make run-p1` / `make run-p2` | Start a user process |
| `make clean` | Remove build artifacts |
| `make rebuild` | Clean and rebuild |
| `make ls` | List `/dev/shm` |
| `make rm` | Remove `/dev/shm/os_project` (manual recovery only) |