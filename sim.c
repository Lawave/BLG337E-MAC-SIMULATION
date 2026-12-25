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

void resolve_aloha_slot(Node nodes[], int attempts, int sender, int slot, Stats *stats) 
{
    if (attempts == 0) {
        stats->idle_slots++;
    }
    else if (attempts == 1) {
        deliver_packet(&nodes[sender], slot, stats);
    }
    else {
        stats->collision_slots++;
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

        resolve_aloha_slot(nodes, attempts, sender, slot , &stats);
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

// Running deterministic test as mentioned in homework
void run_deterministic_test() 
{
    Node nodes[3] = {0};
    Stats stats = {0};

    const unsigned char arrivals[6][3] = {
        {1, 1, 0},
        {0, 0, 0},
        {0, 0, 1},
        {0, 0, 0},
        {1, 0, 0},
        {0, 0, 0}
    };

    const unsigned char transmissions[6][3] = {
        {1, 1, 0},
        {1, 0, 0},
        {0, 1, 0},
        {0, 0, 0},
        {1, 0, 1},
        {0, 0, 1}
    };

    for (int i = 0; i < 3; i++) {
        nodes[i].id = i;
    }

    for (int slot = 0; slot < 6; slot++) {

        for (int i = 0; i < 3; i++) {
            if (arrivals[slot][i]) {
                stats.generated++;

                if (!enqueue(&nodes[i], slot)) {
                    stats.dropped++;
                }
            }
        }

        int attempts = 0;
        int sender = -1;

        for (int i = 0; i < 3; i++) {
            if (transmissions[slot][i] && nodes[i].count > 0) {
                attempts++;
                sender = i;
            }
        }

        resolve_aloha_slot(nodes, attempts, sender, slot, &stats);
    }

    for (int i = 0; i < 3; i++) {
        stats.pending += nodes[i].count;
    }

    printf("\n--- Deterministic Test ---\n");
    printf("Generated: %d\n", stats.generated);
    printf("Delivered: %d\n", stats.delivered);
    printf("Dropped: %d\n", stats.dropped);
    printf("Pending: %d\n", stats.pending);
    printf("Collisions: %d\n", stats.collision_slots);
    printf("Idle: %d\n", stats.idle_slots);
    printf("Total delay: %lld ms\n", stats.total_delay_ms);

    check_invariants(stats, 6);

    int passed = (stats.generated == 4 &&
        stats.delivered == 3 &&
        stats.dropped == 0 &&
        stats.pending == 1 &&
        stats.collision_slots == 2 &&
        stats.idle_slots == 1 &&
        stats.total_delay_ms == 9);

    printf("Deterministic test: %s\n", passed ? "PASS" : "FAIL");
}

double calculate_throughput(Stats stats, int total_slots) {
    //Converting miliseconds to seconds
    double duration_seconds = total_slots * SLOT_DURATION_MS / 1000.0;

    //calculation throughput 
    return (double)stats.delivered * PACKET_BYTES * 8 / duration_seconds / 1000000.0;
}

double calculate_loss_rate(Stats stats) {
    if (stats.generated == 0) {
        return -1.0;
    }

    return 100.0 * ((double)stats.dropped / stats.generated);
}

double calculate_average_delay(Stats stats) {
    if (stats.delivered == 0) {
        return -1.0;
    }

    return (double)stats.total_delay_ms / stats.delivered;
}

//common print function to examine results
void print_results(const char *protocol, const char *traffic_level, Stats stats, int total_slots) 
{
    double throughput = calculate_throughput(stats, total_slots);
    double loss = calculate_loss_rate(stats);
    double avg_delay = calculate_average_delay(stats);

    printf("\n--- %s | %s ---\n", protocol, traffic_level);

    printf("Generated: %d\n", stats.generated);
    printf("Delivered: %d\n", stats.delivered);
    printf("Dropped: %d\n", stats.dropped);
    printf("Pending: %d\n", stats.pending);
    printf("Collisions: %d\n", stats.collision_slots);
    printf("Idle: %d\n", stats.idle_slots);
    printf("Throughput: %.6f Mbps\n", throughput);

    if (loss < 0) {
        printf("Packet loss: N/A\n");
    } else {
        printf("Packet loss: %.2f %%\n", loss);
    }

    if (avg_delay < 0) {
        printf("Average delay: N/A\n");
    } else {
        printf("Average delay: %.2f ms\n", avg_delay);
    }

    printf("Crane delivered: %d\n", stats.crane_delivered);

    if (stats.crane_delivered == 0) {
        printf("Max crane delay: N/A\n");
        printf("Late crane deliveries: N/A\n");
    } else {
        printf("Max crane delay: %d ms\n",
               stats.max_crane_delay_ms);

        printf("Late crane deliveries: %d\n",
               stats.crane_late);
    }

    check_invariants(stats, total_slots);
}

//Saving results to csv
void write_csv(
    FILE *file,
    const char *protocol,
    const char *traffic_level,
    double agv_probability,
    Stats stats
) 
{
    //saving stats to file
    //stats which can be N/A saved later
    fprintf(file,
            "%s,%s,%.2f,%u,%d,%d,%d,%d,%d,%d,%.6f,",
            protocol,
            traffic_level,
            agv_probability,
            ARRIVAL_SEED,
            stats.generated,
            stats.delivered,
            stats.dropped,
            stats.pending,
            stats.collision_slots,
            stats.idle_slots,
            calculate_throughput(stats, TOTAL_SLOTS));

    if (stats.generated == 0) {
        fprintf(file, "N/A,");
    } else {
        fprintf(file, "%.2f,", calculate_loss_rate(stats));
    }

    if (stats.delivered == 0) {
        fprintf(file, "N/A,");
    } else {
        fprintf(file, "%.2f,", calculate_average_delay(stats));
    }

    fprintf(file, "%d,", stats.crane_delivered);

    if (stats.crane_delivered == 0) {
        fprintf(file, "N/A,N/A\n");
    } else {
        fprintf(file, "%d,%d\n",
                stats.max_crane_delay_ms,
                stats.crane_late);
    }
}

void run_edge_case_tests() {
    Node nodes[NUM_NODES] = {0};
    Stats stats = {0};

    initialize_nodes(nodes);

    // Test 1 Empty queues
    resolve_aloha_slot(nodes, 0, -1, 0, &stats);

    printf("\nEdge Case Tests: \n");
    printf("Empty queue test: %s\n", stats.idle_slots == 1 ? "PASS" : "FAIL");

    // Test 2 Delivery in the creation slot
    enqueue(&nodes[0], 0);

    deliver_packet(&nodes[0], 0, &stats);

    int passed = stats.delivered == 1 && stats.total_delay_ms == 1 && nodes[0].count == 0; 

    printf("Same-slot delivery test: %s\n", passed ? "PASS" : "FAIL");
}

int main(void) {
    run_deterministic_test();
    run_edge_case_tests();

    FILE *file = fopen("results/results.csv", "w");

    if (file == NULL) {
        perror("Could not open results.csv");
        return 1;
    }
    //Writing file topics
    fprintf(file,
        "protocol,level,p_agv,seed,generated,delivered,"
        "dropped,pending,collision_slots,idle_slots,"
        "throughput_mbps,loss_pct,avg_delay_ms,"
        "crane_delivered,max_crane_delay_ms,crane_late\n"
    );
    unsigned char arrivals[TOTAL_SLOTS][NUM_NODES];

    const double probabilities[] = {
        AGV_LOW_PROB,
        AGV_MEDIUM_PROB,
        AGV_HIGH_PROB
    };

    const char *traffic_levels[] = {
        "Low",
        "Medium",
        "High"
    };

    for (int i = 0; i < 3; i++) {

        generate_arrivals(arrivals, probabilities[i]);

        Stats aloha_stats = run_aloha(arrivals);
        Stats tdma_stats = run_tdma(arrivals);

        print_results("ALOHA", traffic_levels[i],aloha_stats, TOTAL_SLOTS);
        print_results("TDMA", traffic_levels[i],tdma_stats, TOTAL_SLOTS);

        write_csv(file, "ALOHA", traffic_levels[i],probabilities[i], aloha_stats);     
        write_csv(file, "TDMA", traffic_levels[i],probabilities[i], tdma_stats);
    }

    fclose(file);
    return 0;
}