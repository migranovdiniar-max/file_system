#ifndef NODE_H
#define NODE_H

#define MAX_NAME 255
#define MAX_CHILDREN 64
#define MAX_DATA 4096

enum node_type {
    DIR_NODE = 0,
    FILE_NODE = 1
};

typedef struct node {
    char name[MAX_NAME];
    enum node_type type;
    struct node *parent;
    struct node *children[MAX_CHILDREN];
    int child_count;
    char data[MAX_DATA];
    int size;
} node;

#endif
