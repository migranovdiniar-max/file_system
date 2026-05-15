#ifndef INODE_H
#define INODE_H

typedef struct inode {
    char* file_name;          // Имя файла
    int inode_id;             // Уникальный ID
    int file_type;            // 0 - dir, 1 - file
    char access_rights[10];   // rwxrwxrwx
    char file_handler[255];   // Владелец
    int file_size;            // Размер
    char* create_time;        // Время создания
    struct inode* next_inode; // Следующий inode
    int start_block;          // Первый блок
    int total_blocks;         // Количество блоков
} inode;

#endif
