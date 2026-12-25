#include <stdio.h>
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

int main(void) {
    Node nodes[NUM_NODES] = {0};

    initialize_nodes(nodes);

    enqueue(&nodes[0], 2);
    enqueue(&nodes[0], 5);
    enqueue(&nodes[0], 8);

    printf("Initial count: %d\n", nodes[0].count);

    Packet packet = dequeue(&nodes[0]);

    printf("Removed packet: %d\n", packet.created_slot);
    printf("Remaining count: %d\n", nodes[0].count);

    printf("First packet: %d\n",
           nodes[0].queue[0].created_slot);

    initialize_nodes(nodes);

    for (int i = 0; i < QUEUE_CAPACITY + 1; i++) {
        int result = enqueue(&nodes[0], i);
           
        printf("Packet %d: %s, Count: %d\n",
            i,
            result ? "Inserted" : "Rejected",
            nodes[0].count);
        }
    return 0;
}