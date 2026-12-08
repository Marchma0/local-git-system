#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "../include/compat.h"
#include "../include/blobwt.h"

// Les droits sont stockés comme ceux de "chmod" : 644 signifie rw-r--r--.

void setMode(int mode, char* path){
    int octal = ((mode / 100) % 10) * 64 + ((mode / 10) % 10) * 8 + (mode % 10);
    chmod(path, octal);
}

int getChmod(const char* path){
    struct stat st;
    if (stat(path, &st) == -1){
        return -1;
    }
    int m = st.st_mode & 0777;
    return ((m >> 6) & 7) * 100 + ((m >> 3) & 7) * 10 + (m & 7);
}

// Chemin de stockage du hash, en créant son dossier si besoin.
char* hashToFile(char* hash){
    char dir[3] = {hash[0], hash[1], '\0'};
    ensureDir(dir);
    return hashToPath(hash);
}

char* concat_paths(char* path1, char* path2){
    char* result = malloc(strlen(path1) + strlen(path2) + 2);
    strcpy(result, path1);
    strcat(result, "/");
    strcat(result, path2);
    return result;
}

// Enregistre le WorkTree (fichier .t) et renvoie son hash.
char* blobWorkTree(WorkTree* wt){
    char* content = wtts(wt);
    char* hash = sha256string(content);
    char* path = hashToFile(hash);
    strcat(path, ".t");
    if (writeFile(path, content) != 0){
        printf("Erreur : impossible d'écrire %s\n", path);
    }
    free(path);
    free(content);
    return hash;
}

// Sauvegarde les fichiers du WorkTree (racine : path) et renvoie le hash du WorkTree.
char * saveWorkTree(WorkTree *wt, char * path){
    if (wt == NULL || path == NULL){
        printf("Erreur : WorkTree ou chemin absent -> saveWorkTree\n");
        exit(EXIT_FAILURE);
    }
    for(int i=0;i<wt->n;i++){
        char* absPath = concat_paths(path, wt->tab[i].name);
        int etat_file = isFile(absPath);
        if (etat_file == -1){
            printf("Erreur : le fichier %s n'existe pas.\n", absPath);
            exit(EXIT_FAILURE);
        }
        if (etat_file == 1){ // fichier
            blobFile(absPath);
            free(wt->tab[i].hash);
            wt->tab[i].hash = sha256file(absPath);
            wt->tab[i].mode = getChmod(absPath);
        }
        else { // dossier : on enregistre son contenu, sauf les éléments cachés
            WorkTree *wt2 = initWorkTree();
            List* L = listdir(absPath);
            for (Cell* c = L ? *L : NULL; c != NULL; c = c->next){
                if (c->data[0] != '.'){
                    appendWorkTree(wt2, c->data, NULL, 0);
                }
            }
            freeList(L);
            free(wt->tab[i].hash);
            wt->tab[i].hash = saveWorkTree(wt2, absPath);
            wt->tab[i].mode = getChmod(absPath);
            freeWT(wt2);
        }
        free(absPath);
    }
    return blobWorkTree(wt);
}

// 1 si le hash est celui d'un WorkTree, 0 si c'est un fichier, -1 s'il est inconnu.
int isWorkTree(char* hash){
    char* pathWF = hashToPath(hash);
    if (pathWF == NULL){
        return -1;
    }
    char* pathWT = hashToPath(hash);
    strcat(pathWT, ".t");
    int res = -1;
    if (file_exists(pathWT)){
        res = 1;
    } else if (file_exists(pathWF)){
        res = 0;
    }
    free(pathWF);
    free(pathWT);
    return res;
}

// Recrée dans path les fichiers et dossiers du WorkTree.
void restoreWorkTree(WorkTree* wt, char* path){
    for(int i=0; i< wt->n; i++){
        char* absPath = concat_paths(path, wt->tab[i].name);
        char* hash = wt->tab[i].hash;
        int type = isWorkTree(hash);
        if (type == 0){
            char* copyPath = hashToPath(hash);
            cp(absPath, copyPath);
            setMode(wt->tab[i].mode, absPath);
            free(copyPath);
        }
        else if (type == 1){
            char* copyPath = hashToPath(hash);
            strcat(copyPath, ".t");
            WorkTree* nwt = ftwt(copyPath);
            ensureDir(absPath);
            if (nwt != NULL){
                restoreWorkTree(nwt, absPath);
                freeWT(nwt);
            }
            setMode(wt->tab[i].mode, absPath);
            free(copyPath);
        }
        else {
            printf("Erreur : contenu introuvable pour %s\n", absPath);
        }
        free(absPath);
    }
}
