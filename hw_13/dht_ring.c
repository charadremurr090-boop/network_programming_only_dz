#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RING 64
#define MAXN 16

typedef struct { char name[32]; unsigned id; } Node;
static Node nodes[MAXN];
static int nnodes;

static int cmp_id(const void *a, const void *b) {
    return (int)((const Node *)a)->id - (int)((const Node *)b)->id;
}
static void add_node(const char *name, unsigned id) {
    nodes[nnodes].id = id;
    strcpy(nodes[nnodes].name, name);
    nnodes++;
    qsort(nodes, nnodes, sizeof(Node), cmp_id);
}
static void remove_node(const char *name) {
    for (int i = 0; i < nnodes; i++)
        if (!strcmp(nodes[i].name, name)) { memmove(&nodes[i], &nodes[i + 1], (nnodes - i - 1) * sizeof(Node)); nnodes--; return; }
}

static int successor(unsigned key_id) {
    int best = -1;
    for (int i = 0; i < nnodes; i++)
        if (nodes[i].id >= key_id && (best < 0 || nodes[i].id < nodes[best].id)) best = i;
    if (best < 0) for (int i = 0; i < nnodes; i++) if (best < 0 || nodes[i].id < nodes[best].id) best = i;
    return best;
}
static void lookup(unsigned key_id) {
    int n = successor(key_id);
    printf("key %2u -> узел %s (id=%2u)\n", key_id, nodes[n].name, nodes[n].id);
}

int main(void) {
    add_node("n5", 5); add_node("n12", 12); add_node("n19", 19); add_node("n27", 27);
    add_node("n36", 36); add_node("n44", 44); add_node("n52", 52); add_node("n58", 58);

    printf("кольцо (размер %d), узлы по возрастанию id:\n", RING);
    for (int i = 0; i < nnodes; i++) printf("  %s -> id %2u\n", nodes[i].name, nodes[i].id);

    printf("\nпоиск ключей (пример со слайда: key=49 -> узел 52):\n");
    unsigned keys[] = { 49, 10, 60, 33, 15, 40 };
    for (int i = 0; i < 6; i++) lookup(keys[i]);

    printf("\nузел n52 уходит из кольца (повторный поиск тех же ключей):\n");
    remove_node("n52");
    for (int i = 0; i < 6; i++) lookup(keys[i]);

    return 0;
}
