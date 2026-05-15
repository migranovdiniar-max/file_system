#define FUSE_USE_VERSION 31
#include <fuse3/fuse.h>
#include <string.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#include "node.h"
#include "superblock.h"

/* Внешние переменные, объявленные в main.c */
extern node *root;        // Корень иерархической структуры [cite: 59, 185]
extern superblock sb;    // Управляющая структура ФС [cite: 186, 274]

/* Объявления вспомогательных функций из fs_utils.c */
node* find_node(node *current, const char *name);
node* create_node(const char *name, enum node_type type, node *parent);
void add_inode(superblock *sb, const char *filename, int file_type, int file_size);
void write_superblock(superblock *sb);

/* * 1. fs_getattr: Получение атрибутов (тип, размер, права) [cite: 80, 131, 132]
 */
int fs_getattr(const char *path, struct stat *stbuf, struct fuse_file_info *fi) {
    (void) fi;
    memset(stbuf, 0, sizeof(struct stat));

    // Обработка корневой директории
    if (strcmp(path, "/") == 0) {
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
        return 0;
    }

    // Поиск узла по пути (убираем начальный '/') [cite: 121, 124]
    node *target = find_node(root, path + 1);
    if (!target) return -ENOENT;

    if (target->type == DIR_NODE) {
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
    } else {
        stbuf->st_mode = S_IFREG | 0644;
        stbuf->st_nlink = 1;
        stbuf->st_size = target->size; // Размер файла [cite: 49, 254]
    }
    return 0;
}

/* * 2. fs_readdir: Просмотр содержимого директории [cite: 77, 134, 135]
 */
int fs_readdir(const char *path, void *buf, fuse_fill_dir_t filler, 
               off_t offset, struct fuse_file_info *fi, enum fuse_readdir_flags flags) {
    (void) offset; (void) fi; (void) flags;
    
    node *dir = (strcmp(path, "/") == 0) ? root : find_node(root, path + 1);
    if (!dir || dir->type != DIR_NODE) return -ENOENT;

    filler(buf, ".", NULL, 0, 0);  // Текущая директория [cite: 137]
    filler(buf, "..", NULL, 0, 0); // Родительская директория [cite: 137]

    for (int i = 0; i < dir->child_count; i++) {
        filler(buf, dir->children[i]->name, NULL, 0, 0);
    }
    return 0;
}

/* * 3. fs_create: Создание нового файла [cite: 69, 147, 148]
 */
int fs_create(const char *path, mode_t mode, struct fuse_file_info *fi) {
    (void) mode; (void) fi;
    const char *filename = path + 1;

    if (find_node(root, filename)) return -EEXIST;

    // Создание узла в памяти [cite: 113, 114]
    if (!create_node(filename, FILE_NODE, root)) return -ENOMEM;

    // Регистрация метаданных в суперблоке [cite: 55, 196, 202]
    add_inode(&sb, filename, 1, 0);
    write_superblock(&sb); // Логирование в Superblock.txt [cite: 43, 205]

    return 0;
}

/* * 4. fs_write: Запись данных с проверкой ограничений [cite: 72, 161, 162]
 */
int fs_write(const char *path, const char *buf, size_t size, 
             off_t offset, struct fuse_file_info *fi) {
    (void) fi;
    node *file = find_node(root, path + 1);
    if (!file) return -ENOENT;

    // Проверка лимита в 4 КБ [cite: 66, 164]
    if (offset + size > MAX_DATA) return -EFBIG;

    memcpy(file->data + offset, buf, size);
    file->size = offset + size; // Обновление размера [cite: 165, 285]
    
    write_superblock(&sb); // Обновление логов
    return size;
}

/* * 5. fs_read: Чтение данных с поддержкой смещения [cite: 71, 154, 157]
 */
int fs_read(const char *path, char *buf, size_t size, 
            off_t offset, struct fuse_file_info *fi) {
    (void) fi;
    node *file = find_node(root, path + 1);
    if (!file) return -ENOENT;

    if (offset >= file->size) return 0;
    if (offset + size > file->size) size = file->size - offset; // Обрезка запроса [cite: 160]

    memcpy(buf, file->data + offset, size);
    return size;
}

/* * 6. fs_utimens: Заглушка для временных меток (совместимость с touch) [cite: 81, 176, 178]
 */
int fs_utimens(const char *path, const struct timespec tv[2], struct fuse_file_info *fi) {
    (void)path; (void)tv; (void)fi;
    return 0;
}

/* Регистрация операций в интерфейсе FUSE [cite: 107, 187] */
struct fuse_operations fs_oper = {
    .getattr = fs_getattr,
    .readdir = fs_readdir,
    .create  = fs_create,
    .write   = fs_write,
    .read    = fs_read,
    .utimens = fs_utimens,
};