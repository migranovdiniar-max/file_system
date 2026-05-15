#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "node.h"
#include "inode.h"
#include "superblock.h"

/* =========================
   NODE FUNCTIONS
   ========================= */

/* Создание нового узла */
node* create_node(const char *name, enum node_type type, node *parent) {
    node *new_node = (node*)malloc(sizeof(node));

    if (!new_node) {
        perror("malloc");
        return NULL;
    }

    strncpy(new_node->name, name, MAX_NAME - 1);
    new_node->name[MAX_NAME - 1] = '\0';

    new_node->type = type;
    new_node->parent = parent;
    new_node->child_count = 0;
    new_node->size = 0;

    memset(new_node->data, 0, MAX_DATA);

    for (int i = 0; i < MAX_CHILDREN; i++) {
        new_node->children[i] = NULL;
    }

    /* Добавление к родителю */
    if (parent) {
        if (parent->child_count >= MAX_CHILDREN) {
            printf("Max children limit reached for directory: %s\n", parent->name);
            free(new_node);
            return NULL;
        }

        parent->children[parent->child_count++] = new_node;
    }

    return new_node;
}

/* Поиск узла */
node* find_node(node *current, const char *name) {
    if (!current) return NULL;

    if (strcmp(current->name, name) == 0) {
        return current;
    }

    for (int i = 0; i < current->child_count; i++) {
        node *found = find_node(current->children[i], name);
        if (found) {
            return found;
        }
    }

    return NULL;
}

/* Вывод дерева */
void print_tree(node *current, int depth) {
    if (!current) return;

    for (int i = 0; i < depth; i++) {
        printf("  ");
    }

    printf("%s [%s]\n",
           current->name,
           current->type == DIR_NODE ? "DIR" : "FILE");

    for (int i = 0; i < current->child_count; i++) {
        print_tree(current->children[i], depth + 1);
    }
}

/* =========================
   INODE FUNCTIONS
   ========================= */

/* Добавление inode */
void add_inode(superblock *sb, const char *filename, int file_type, int file_size) {
    if (!sb || sb->free_inodes <= 0) {
        printf("No free inodes available!\n");
        return;
    }

    inode *new_inode = (inode*)malloc(sizeof(inode));

    if (!new_inode) {
        perror("malloc");
        return;
    }

    new_inode->file_name = strdup(filename);

    new_inode->inode_id = sb->total_inodes - sb->free_inodes + 1;
    new_inode->file_type = file_type;

    strcpy(new_inode->access_rights, "rwxr-xr-x");
    strcpy(new_inode->file_handler, "vboxuser");

    new_inode->file_size = file_size;

    time_t now = time(NULL);
    new_inode->create_time = strdup(ctime(&now));

    new_inode->start_block = sb->total_blocks - sb->free_blocks;

    if (file_size == 0) {
        new_inode->total_blocks = 1;
    } else {
        new_inode->total_blocks = (file_size + sb->block_size - 1) / sb->block_size;
    }

    if (sb->free_blocks < new_inode->total_blocks) {
        printf("Not enough free blocks!\n");
        free(new_inode->file_name);
        free(new_inode->create_time);
        free(new_inode);
        return;
    }

    new_inode->next_inode = sb->inodes_table;
    sb->inodes_table = new_inode;

    sb->free_inodes--;
    sb->free_blocks -= new_inode->total_blocks;
}

/* Удаление inode */
void delete_inode(superblock *sb, const char *filename) {
    if (!sb || !sb->inodes_table) {
        printf("Inode table is empty.\n");
        return;
    }

    inode *current = sb->inodes_table;
    inode *prev = NULL;

    while (current) {
        if (strcmp(current->file_name, filename) == 0) {

            if (prev) {
                prev->next_inode = current->next_inode;
            } else {
                sb->inodes_table = current->next_inode;
            }

            sb->free_inodes++;
            sb->free_blocks += current->total_blocks;

            free(current->file_name);
            free(current->create_time);
            free(current);

            printf("Inode '%s' deleted successfully.\n", filename);
            return;
        }

        prev = current;
        current = current->next_inode;
    }

    printf("Inode '%s' not found.\n", filename);
}

/* =========================
   SUPERBLOCK LOGGING
   ========================= */

void write_superblock(superblock *sb) {
    FILE *file = fopen("Superblock.txt", "w");

    if (!file) {
        perror("Superblock.txt");
        return;
    }

    fprintf(file, "========== SUPERBLOCK ==========\n");
    fprintf(file, "Total inodes: %d\n", sb->total_inodes);
    fprintf(file, "Free inodes: %d\n", sb->free_inodes);
    fprintf(file, "Total blocks: %d\n", sb->total_blocks);
    fprintf(file, "Free blocks: %d\n", sb->free_blocks);
    fprintf(file, "Block size: %d\n", sb->block_size);
    fprintf(file, "Inode size: %d\n", sb->inode_size);
    fprintf(file, "Mounted at: %s\n", sb->time_mount);

    fprintf(file, "\n========== INODE TABLE ==========\n");

    inode *current = sb->inodes_table;

    while (current) {
        fprintf(file, "File name: %s\n", current->file_name);
        fprintf(file, "Inode ID: %d\n", current->inode_id);
        fprintf(file, "Type: %s\n", current->file_type == 0 ? "DIR" : "FILE");
        fprintf(file, "Rights: %s\n", current->access_rights);
        fprintf(file, "Owner: %s\n", current->file_handler);
        fprintf(file, "Size: %d bytes\n", current->file_size);
        fprintf(file, "Created: %s", current->create_time);
        fprintf(file, "Start block: %d\n", current->start_block);
        fprintf(file, "Total blocks: %d\n", current->total_blocks);
        fprintf(file, "------------------------------\n");

        current = current->next_inode;
    }

    fclose(file);
}