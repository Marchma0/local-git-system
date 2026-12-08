#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include "../include/compat.h"
#include "../include/file.h"

// Liste des éléments d'un dossier (sans "." ni ".."), ou NULL en cas d'erreur.
List* listdir(char* root_dir){
    DIR* dp = opendir(root_dir);
    struct dirent* ep;
    if (dp == NULL){
        printf("Erreur : impossible d'ouvrir le dossier %s\n", root_dir);
        return NULL;
    }
    List* L = initList();
    while ((ep = readdir(dp)) != NULL){
        if (strcmp(ep->d_name, ".") == 0 || strcmp(ep->d_name, "..") == 0){
            continue;
        }
        insertFirst(L, buildCell(ep->d_name));
    }
    closedir(dp);
    return L;
}

int file_exists(char *file){
    struct stat buffer;
    return (stat(file, &buffer) == 0);
}

// 1 si c'est un fichier, 0 si c'est un dossier (ou autre), -1 s'il n'existe pas.
int isFile(const char *path){
    struct stat path_stat;
    if (stat(path, &path_stat) != 0){
        return -1;
    }
    return S_ISREG(path_stat.st_mode) ? 1 : 0;
}

// Crée le dossier s'il n'existe pas. Renvoie 0 si le dossier existe à la fin.
int ensureDir(const char* path){
    if (file_exists((char*)path)){
        return 0;
    }
    return MKDIR(path);
}

// Contenu complet d'un fichier, terminé par '\0', ou NULL si illisible.
char* readFile(const char* path){
    FILE* f = fopen(path, "rb");
    if (f == NULL){
        return NULL;
    }
    size_t size = 0, cap = 4096, n;
    char* buff = malloc(cap);
    while ((n = fread(buff + size, 1, cap - size - 1, f)) > 0){
        size += n;
        if (cap - size - 1 == 0){
            cap *= 2;
            buff = realloc(buff, cap);
        }
    }
    fclose(f);
    buff[size] = '\0';
    return buff;
}

// Remplace le contenu d'un fichier. Renvoie 0 si tout va bien.
int writeFile(const char* path, const char* content){
    FILE* f = fopen(path, "wb");
    if (f == NULL){
        return -1;
    }
    size_t len = strlen(content);
    size_t written = fwrite(content, 1, len, f);
    fclose(f);
    return written == len ? 0 : -1;
}

// Copie binaire du fichier from vers to.
void cp(char *to, char *from){
    FILE *src = fopen(from, "rb");
    if (src == NULL){
        printf("Erreur : impossible de lire %s\n", from);
        return;
    }
    FILE *dst = fopen(to, "wb");
    if (dst == NULL){
        printf("Erreur : impossible d'écrire %s\n", to);
        fclose(src);
        return;
    }
    char buff[4096];
    size_t n;
    while ((n = fread(buff, 1, sizeof(buff), src)) > 0){
        fwrite(buff, 1, n, dst);
    }
    fclose(src);
    fclose(dst);
}

// "abcdef..." -> "ab/cdef..." (place réservée pour un suffixe comme ".t" ou ".c").
char* hashToPath(char* hash){
    if (hash == NULL || strlen(hash) < 3){
        return NULL;
    }
    size_t len = strlen(hash);
    char* path = malloc(len + 8);
    path[0] = hash[0];
    path[1] = hash[1];
    path[2] = '/';
    strcpy(path + 3, hash + 2);
    return path;
}

// Enregistre une copie du fichier sous le nom de son hash.
void blobFile(char* file){
    char* hash = sha256file(file);
    if (hash == NULL){
        printf("Erreur : impossible de lire %s\n", file);
        return;
    }
    char dir[3] = {hash[0], hash[1], '\0'};
    ensureDir(dir);

    char* cheminFin = hashToPath(hash);
    cp(cheminFin, file);

    free(cheminFin);
    free(hash);
}
