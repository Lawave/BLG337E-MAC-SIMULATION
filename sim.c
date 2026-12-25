#include <stdio.h>
#include <stdlib.h>
#include "config.h"


typedef struct {
    int created_slot;
} Packet;

//AGV and Crane Node
typedef struct {
    int id;
    int is_crane;
    Packet queue[QUEUE_CAPACITY];
    int count;
} Node;

//Stats recorded in simulation
typedef struct {
    int generated;
    int delivered;
    int dropped;
    int pending;

    int collision_slots;
    int idle_slots;

    long long total_delay_ms;

    int crane_delivered;
    int max_crane_delay_ms;
    int crane_late;
} Stats;

//initialize AGVs and cranes
void initialize_nodes(Node nodes[]) {
    for (int i = 0; i < NUM_NODES; i++) {
        nodes[i].id = i;
        nodes[i].is_crane = (i >= NUM_AGV);
        nodes[i].count = 0;
    }
}

//enqueue the node
int enqueue(Node *node, int slot) {
    if (node->count >= QUEUE_CAPACITY) {
        return 0;
    }

    node->queue[node->count].created_slot = slot;
    node->count++;

    return 1;
}

Packet dequeue(Node *node) {
    Packet packet = node->queue[0];

    for (int i = 1; i < node->count; i++) {
        node->queue[i - 1] = node->queue[i];
    }

    node->count--;

    return packet;
}

//Checking if event happens with given probability
int event_occurs(double probability) {
    double random_value =
        (double)rand() / ((double)RAND_MAX + 1.0);

    return random_value < probability;
}

//creating simulation arrival values for common use in aloha and tdma
void generate_arrivals(
    unsigned char arrivals[TOTAL_SLOTS][NUM_NODES],
    double agv_probability
) 
{
    srand(ARRIVAL_SEED);

    for (int slot = 0; slot < TOTAL_SLOTS; slot++) {

        for (int i = 0; i < NUM_NODES; i++) {
            double probability = (i >= NUM_AGV) ? CRANE_ARRIVAL_PROB : agv_probability;
            arrivals[slot][i] = event_occurs(probability);

        }
    }
}

// Assigning packets to nodes queue
void process_arrivals(
    Node nodes[],
    unsigned char arrivals[TOTAL_SLOTS][NUM_NODES],
    int slot,
    Stats *stats
) 
{
    for (int i = 0; i < NUM_NODES; i++) {

        if (arrivals[slot][i]) {
            stats->generated++;

            if (!enqueue(&nodes[i], slot)) {
                stats->dropped++;
            }
        }
    }
}

//delivering packet and updating stats
void deliver_packet(Node *node, int slot, Stats *stats) {
    Packet packet = dequeue(node);

    int delay_ms = (slot + 1 - packet.created_slot)
                   * SLOT_DURATION_MS;

    stats->delivered++;
    stats->total_delay_ms += delay_ms;

    if (node->is_crane) {
        stats->crane_delivered++;

        if (delay_ms > stats->max_crane_delay_ms) {
            stats->max_crane_delay_ms = delay_ms;
        }

        if (delay_ms > CRANE_DEADLINE_MS) {
            stats->crane_late++;
        }
    }
}

//Runing ALOHA protocol
Stats run_aloha(unsigned char arrivals[TOTAL_SLOTS][NUM_NODES]) 
{
    Node nodes[NUM_NODES] = {0};
    Stats stats = {0};

    initialize_nodes(nodes);

    srand(ALOHA_SEED);

    for (int slot = 0; slot < TOTAL_SLOTS; slot++) {

        process_arrivals(nodes, arrivals, slot, &stats);

        int attempts = 0;
        int sender = -1;

        for (int i = 0; i < NUM_NODES; i++) {
            if (nodes[i].count > 0 && event_occurs(ALOHA_ATTEMPT_PROB)) {
                attempts++;
                sender = i;
            }
        }

        if (attempts == 0) {
            stats.idle_slots++;
        }
        else if (attempts == 1) {
            deliver_packet(&nodes[sender], slot, &stats);
        }
        else {
            stats.collision_slots++;
        }
    }

    for (int i = 0; i < NUM_NODES; i++) {
        stats.pending += nodes[i].count;
    }
    
    return stats;
}

//Running tdma protocol
Stats run_tdma(unsigned char arrivals[TOTAL_SLOTS][NUM_NODES]) 
{
    Node nodes[NUM_NODES] = {0};
    Stats stats = {0};

    initialize_nodes(nodes);

    const int schedule[FRAME_SIZE] = {
        10, 11, 0, 1, 2, 3, 4,
        10, 11, 5, 6, 7, 8, 9
    };

    for (int slot = 0; slot < TOTAL_SLOTS; slot++) {

        process_arrivals(nodes, arrivals, slot, &stats);

        int sender = schedule[slot % FRAME_SIZE];

        if (nodes[sender].count > 0) {
            deliver_packet(&nodes[sender], slot, &stats);
        }
        else {
            stats.idle_slots++;
        }
    }

    for (int i = 0; i < NUM_NODES; i++) {
        stats.pending += nodes[i].count;
    }

    return stats;
}


// Checking if results contradict
void check_invariants(Stats stats, int total_slots) {
    int packet_check = (stats.generated == stats.delivered + stats.dropped + stats.pending);

    int slot_check = (total_slots == stats.delivered + stats.collision_slots + stats.idle_slots);

    printf("Packet invariant: %s\n", packet_check ? "PASS" : "FAIL");

    printf("Slot invariant: %s\n", slot_check ? "PASS" : "FAIL");
}


int main(void) {
    unsigned char arrivals[TOTAL_SLOTS][NUM_NODES];

    generate_arrivals(arrivals, AGV_MEDIUM_PROB);

    Stats aloha_stats = run_aloha(arrivals);

    printf("Generated: %d\n", aloha_stats.generated);
    printf("Delivered: %d\n", aloha_stats.delivered);
    printf("Dropped: %d\n", aloha_stats.dropped);
    printf("Pending: %d\n", aloha_stats.pending);
    printf("Collisions: %d\n", aloha_stats.collision_slots);
    printf("Idle: %d\n", aloha_stats.idle_slots);

    check_invariants(aloha_stats, TOTAL_SLOTS);

    Stats tdma_stats = run_tdma(arrivals);

    printf("\n--- TDMA ---\n");
    
    printf("Generated: %d\n", tdma_stats.generated);
    printf("Delivered: %d\n", tdma_stats.delivered);
    printf("Dropped: %d\n", tdma_stats.dropped);
    printf("Pending: %d\n", tdma_stats.pending);
    printf("Collisions: %d\n", tdma_stats.collision_slots);
    printf("Idle: %d\n", tdma_stats.idle_slots);
    
    check_invariants(tdma_stats, TOTAL_SLOTS);
    return 0;

}