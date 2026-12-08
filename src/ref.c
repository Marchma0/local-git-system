#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "../include/compat.h"
#include "../include/ref.h"

// Les références (branches et HEAD) sont des fichiers de .refs/ contenant un hash.

void createFile(char* file){
    FILE* f = fopen(file, "ab");
    if (f != NULL){
        fclose(f);
    }
}

void initRefs(){
    if (!file_exists(".refs")){
        if (MKDIR(".refs") != 0) {
            perror("Erreur lors de la création du répertoire .refs");
            exit(EXIT_FAILURE);
        }
        createFile(".refs/master");
        createFile(".refs/HEAD");
    }
}

static char* refPath(char* ref_name){
    char* path = malloc(strlen(ref_name) + 7);
    sprintf(path, ".refs/%s", ref_name);
    return path;
}

void createUpdateRef(char* ref_name, char* hash){
    char* path = refPath(ref_name);
    char* content = malloc(strlen(hash) + 2);
    sprintf(content, "%s\n", hash);
    if (writeFile(path, content) != 0){
        printf("Erreur : impossible d'écrire la référence %s\n", ref_name);
    }
    free(content);
    free(path);
}

void deleteRef(char* ref_name){
    char* path = refPath(ref_name);
    if (remove(path) != 0){
        printf("La référence %s n'existe pas.\n", ref_name);
    }
    free(path);
}

// Hash pointé par la référence ("" si elle est vide), ou NULL si elle n'existe pas.
char* getRef(char* ref_name){
    char* path = refPath(ref_name);
    char* result = readFile(path);
    free(path);
    if (result == NULL){
        printf("La référence %s n'existe pas.\n", ref_name);
        return NULL;
    }
    result[strcspn(result, "\r\n")] = '\0';
    return result;
}

void myGitAdd(char* file_or_folder){
    if (!file_exists(file_or_folder)){
        printf("Le fichier ou dossier %s n'existe pas.\n", file_or_folder);
        return;
    }
    WorkTree* wt = ftwt(".add");
    if (wt == NULL){
        wt = initWorkTree();
    }
    char* hash = NULL;
    if (isFile(file_or_folder) == 1){
        hash = sha256file(file_or_folder);
    }
    appendWorkTree(wt, file_or_folder, hash, getChmod(file_or_folder));
    wttf(wt, ".add");
    free(hash);
    freeWT(wt);
}

void myGitCommit(char *branch_name, char *message){
    if(!file_exists(".refs")){
        printf("Il faut d'abord initialiser le dépôt (init).\n");
        return;
    }

    char* path = refPath(branch_name);
    int exists = file_exists(path);
    free(path);
    if(!exists){
        printf("La branche %s n'existe pas.\n", branch_name);
        return;
    }

    char *last_hash = getRef(branch_name);
    char *head_hash = getRef("HEAD");
    if (last_hash == NULL || head_hash == NULL){
        free(last_hash);
        free(head_hash);
        return;
    }
    if (strcmp(head_hash, "") != 0 && strcmp(last_hash, "") != 0
        && strcmp(last_hash, head_hash) != 0){
        printf("HEAD doit pointer sur le dernier commit de la branche %s.\n", branch_name);
        free(last_hash);
        free(head_hash);
        return;
    }
    free(head_hash);

    WorkTree *wt = ftwt(".add");
    if(wt == NULL){
        printf("Rien à enregistrer : utilisez d'abord add.\n");
        free(last_hash);
        return;
    }

    char *hash = saveWorkTree(wt, ".");
    Commit *c = createCommit(hash);
    free(hash);

    if (strlen(last_hash) > 0){
        commitSet(c, "predecessor", last_hash);
    }
    if(message != NULL){
        commitSet(c, "message", message);
    }
    free(last_hash);

    char *commit_hash = blobCommit(c);
    createUpdateRef(branch_name, commit_hash);
    createUpdateRef("HEAD", commit_hash);
    remove(".add");

    free(commit_hash);
    freeCommit(c);
    freeWT(wt);
}
