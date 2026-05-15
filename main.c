#define FUSE_USE_VERSION 31
#include <fuse3/fuse.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#include "inode.h"
#include "superblock.h"
#include "node.h"

/* Внешние ссылки на операции и функции из других файлов */
extern struct fuse_operations fs_oper;
node* create_node(const char *name, enum node_type type, node *parent);
void add_inode(superblock *sb, const char *filename, int file_type, int file_size);
void write_superblock(superblock *sb);

/* Глобальные переменные */
superblock sb;
node *root;

/* Инициализация суперблока */
void init_superblock() {
    sb.total_inodes = 128;
    sb.total_blocks = 1024;
    sb.free_inodes = 128;
    sb.free_blocks = 1024;
    sb.block_size = 4096;
    sb.inode_size = sizeof(inode);
    sb.inodes_table = NULL;

    time_t now = time(NULL);
    sb.time_mount = strdup(ctime(&now));
}

int main(int argc, char *argv[]) {
    /* 1. Инициализируем структуры в памяти */
    init_superblock();
    
    /* 2. Создаем корень */
    root = create_node("/", DIR_NODE, NULL);
    
    /* 3. Регистрируем корень в таблице inode */
    add_inode(&sb, "/", 0, 0);
    
    /* 4. Сразу записываем начальное состояние в лог */
    write_superblock(&sb);

    /* 5. Запускаем FUSE. Аргументы argc/argv передадут точку монтирования */
    return fuse_main(argc, argv, &fs_oper, NULL);
}