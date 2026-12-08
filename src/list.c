#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/list.h"
#include "../include/file.h"

// strndup n'existe pas partout (MinGW notamment).
static char* copy_n(const char* s, size_t n){
    char* res = malloc(n + 1);
    memcpy(res, s, n);
    res[n] = '\0';
    return res;
}

List* initList(){
    List* l = (List*)malloc(sizeof(List));
    *l = NULL;
    return l;
}

Cell* buildCell(char* ch){
    Cell* c = (Cell*)malloc(sizeof(Cell));
    c->data = strdup(ch);
    c->next = NULL;
    return c;
}

void insertFirst(List *L, Cell* C){
    C->next = *L;
    *L = C;
}

void freeCell(Cell* c){
    if(c==NULL){
        return ;
    }
    free(c->data);
    free(c);
}

void freeList(List *l){
    if(l == NULL){
        return;
    }
    Cell *c = *l;
    while(c != NULL){
        Cell *c2 = c;
        c = c->next;
        freeCell(c2);
    }
    free(l);
}

char* ctos(Cell* c){
    return c->data;
}

// Concatène les éléments de la liste, séparés par '|'.
char* ltos(List* L){
    size_t len = 1; // '\0' final
    for (Cell* courant = *L; courant != NULL; courant = courant->next){
        len += strlen(courant->data) + 1; // +1 pour le séparateur '|'
    }

    char* res = (char*)malloc(len);
    res[0] = '\0';
    for (Cell* courant = *L; courant != NULL; courant = courant->next){
        strcat(res, courant->data);
        if (courant->next != NULL){
            strcat(res, "|");
        }
    }
    return res;
}

Cell* listGet(List* L, int i){
    Cell* courant = *L;
    int j = 0;
    while (courant != NULL && j < i){
        courant = courant->next;
        j++;
    }
    return courant;
}

Cell* searchList(List* L, char* str){
    if (L == NULL){
        return NULL;
    }
    for (Cell* courant = *L; courant != NULL; courant = courant->next){
        if (strcmp(courant->data, str) == 0){
            return courant;
        }
    }
    return NULL;
}

// Inverse de ltos : "a|b|c" -> liste a, b, c (dans cet ordre).
List* stol(char* s){
    List* L = initList();
    Cell* dernier = NULL;
    char* deb = s;
    while (*deb != '\0'){
        char* fin = strchr(deb, '|');
        size_t n = fin ? (size_t)(fin - deb) : strlen(deb);
        // Ignore un éventuel retour à la ligne final.
        while (n > 0 && (deb[n-1] == '\n' || deb[n-1] == '\r')){
            n--;
        }
        char* name = copy_n(deb, n);
        Cell* c = buildCell(name);
        free(name);
        if (dernier != NULL){
            dernier->next = c;
        } else{
            *L = c;
        }
        dernier = c;
        if (fin == NULL){
            break;
        }
        deb = fin + 1;
    }
    return L;
}

void ltof(List* L, char* path){
    char* list_str = ltos(L);
    if (writeFile(path, list_str) != 0){
        printf("Erreur : impossible d'écrire %s\n", path);
    }
    free(list_str);
}

List* ftol(char* path){
    char* content = readFile(path);
    if (content == NULL){
        printf("Erreur : impossible de lire %s\n", path);
        return NULL;
    }
    List* L = stol(content);
    free(content);
    return L;
}
