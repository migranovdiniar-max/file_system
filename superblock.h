#ifndef SUPERBLOCK_H
#define SUPERBLOCK_H

#include "inode.h"

typedef struct superblock {
    int total_inodes;      // Всего inode
    int total_blocks;      // Всего блоков
    int free_blocks;       // Свободные блоки
    int free_inodes;       // Свободные inode
    int block_size;        // Размер блока
    int inode_size;        // Размер inode
    inode *inodes_table;   // Связный список inode
    char *time_mount;      // Время монтирования
} superblock;

#endif
