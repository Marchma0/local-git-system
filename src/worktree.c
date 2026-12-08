#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/worktree.h"
#include "../include/file.h"

// Format d'une ligne : nom<TAB>hash<TAB>mode ; hash vaut "(null)" s'il est absent.

static char* copy_n(const char* s, size_t n){
    char* res = malloc(n + 1);
    memcpy(res, s, n);
    res[n] = '\0';
    return res;
}

//WorkFile
WorkFile* createWorkFile(char* name){
    WorkFile* workFile = malloc(sizeof(WorkFile));
    workFile->name = strdup(name);
    workFile->hash = NULL;
    workFile->mode = 0;
    return workFile;
}

void freeWF(WorkFile* wf){
    free(wf->name);
    free(wf->hash);
    free(wf);
}

char* wfts(WorkFile* wf){
    const char* hash = wf->hash ? wf->hash : "(null)";
    size_t size = strlen(wf->name) + strlen(hash) + 16;
    char* str = malloc(size);
    snprintf(str, size, "%s\t%s\t%d", wf->name, hash, wf->mode);
    return str;
}

// Les noms peuvent contenir des espaces : on découpe sur les tabulations.
WorkFile* stwf(char* ch){
    char* tab1 = strchr(ch, '\t');
    char* tab2 = tab1 ? strchr(tab1 + 1, '\t') : NULL;
    if (tab2 == NULL){
        return NULL;
    }
    char* name = copy_n(ch, tab1 - ch);
    WorkFile* wf = createWorkFile(name);
    free(name);
    char* hash = copy_n(tab1 + 1, tab2 - tab1 - 1);
    if (strcmp(hash, "(null)") == 0){
        free(hash);
        hash = NULL;
    }
    wf->hash = hash;
    wf->mode = atoi(tab2 + 1);
    return wf;
}


//WorkTree
WorkTree* initWorkTree(){
    WorkTree* wt = malloc(sizeof(WorkTree));
    wt->tab = malloc(MAX_FILES * sizeof(WorkFile));
    wt->size = MAX_FILES;
    wt->n = 0;
    return wt;
}

void freeWT(WorkTree* wt){
    if (wt == NULL){
        return;
    }
    for(int i=0; i < wt->n ; i++){
        free(wt->tab[i].name);
        free(wt->tab[i].hash);
    }
    free(wt->tab);
    free(wt);
}

int inWorkTree(WorkTree* wt, char* name){
    for (int i = 0; i < wt->n; i++){
        if (strcmp(wt->tab[i].name, name) == 0){
            return i;
        }
    }
    return -1;
}

// Ajoute un élément ; s'il existe déjà, renvoie simplement sa position.
int appendWorkTree(WorkTree* wt, char* name, char* hash, int mode){
    int pos = inWorkTree(wt, name);
    if (pos != -1){
        return pos;
    }
    if (wt->n == wt->size){
        printf("Erreur : trop de fichiers (maximum %d).\n", wt->size);
        return -1;
    }
    WorkFile* wf = &wt->tab[wt->n];
    wf->name = strdup(name);
    wf->hash = hash ? strdup(hash) : NULL;
    wf->mode = mode;
    wt->n++;
    return wt->n - 1;
}

char* wtts(WorkTree* wt){
    size_t len = 1;
    char** lines = malloc((wt->n + 1) * sizeof(char*));
    for (int i = 0; i < wt->n; i++){
        lines[i] = wfts(&wt->tab[i]);
        len += strlen(lines[i]) + 1;
    }
    char* str = malloc(len);
    str[0] = '\0';
    for (int i = 0; i < wt->n; i++){
        strcat(str, lines[i]);
        strcat(str, "\n");
        free(lines[i]);
    }
    free(lines);
    return str;
}

WorkTree* stwt(char* ch){
    WorkTree* wt = initWorkTree();
    char* deb = ch;
    while (*deb != '\0'){
        char* fin = strchr(deb, '\n');
        size_t n = fin ? (size_t)(fin - deb) : strlen(deb);
        if (n > 0 && deb[n-1] == '\r'){
            n--;
        }
        if (n > 0){
            char* line = copy_n(deb, n);
            WorkFile* wf = stwf(line);
            if (wf != NULL){
                appendWorkTree(wt, wf->name, wf->hash, wf->mode);
                freeWF(wf);
            }
            free(line);
        }
        if (fin == NULL){
            break;
        }
        deb = fin + 1;
    }
    return wt;
}

int wttf(WorkTree* wt, char* file){
    char* str = wtts(wt);
    int res = writeFile(file, str);
    free(str);
    if (res != 0){
        printf("Erreur : impossible d'écrire %s\n", file);
    }
    return res;
}

WorkTree* ftwt(char* file){
    char* content = readFile(file);
    if (content == NULL){
        return NULL;
    }
    WorkTree* wt = stwt(content);
    free(content);
    return wt;
}
