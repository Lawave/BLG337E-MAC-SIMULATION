#ifndef CONFIG_H
#define CONFIG_H

// Network parameters
#define NUM_AGV 10
#define NUM_CRANE 2
#define NUM_NODES (NUM_AGV + NUM_CRANE)

// Simulation parameters
#define TOTAL_SLOTS 10000
#define SLOT_DURATION_MS 1
#define PACKET_BYTES 128
#define QUEUE_CAPACITY 10

// Packet generation probabilities
#define AGV_LOW_PROB 0.01
#define AGV_MEDIUM_PROB 0.05
#define AGV_HIGH_PROB 0.10
#define CRANE_ARRIVAL_PROB 0.01

// ALOHA parameters
#define ALOHA_ATTEMPT_PROB 0.5

// TDMA parameters
#define FRAME_SIZE 14

// Deadline
#define CRANE_DEADLINE_MS 15

// Setting srand seeds
#define ARRIVAL_SEED 150240082u
#define ALOHA_SEED (ARRIVAL_SEED + 1u)

#endif