#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "../include/commit.h"

// Un commit est une table de hachage clé -> valeur, enregistrée une paire par ligne :
// "clé : valeur" (la valeur peut contenir des espaces).

static unsigned long sdbm(unsigned char *str){
    unsigned long hash = 0;
    int c;
    while ((c = *str++)){
        hash = c + (hash << 6) + (hash << 16) - hash;
    }
    return hash;
}

kvp* createKeyVal(char* key, char* val){
    kvp* k = malloc(sizeof(kvp));
    k->key = strdup(key);
    k->value = strdup(val);
    return k;
}

void freeKeyVal(kvp* kv){
    if(kv==NULL){
        return;
    }
    free(kv->key);
    free(kv->value);
    free(kv);
}

char* kvts(kvp* k){
    size_t size = strlen(k->key) + strlen(k->value) + 4;
    char* buff = malloc(size);
    snprintf(buff, size, "%s : %s", k->key, k->value);
    return buff;
}

kvp* stkv(char* str){
    char* sep = strstr(str, " : ");
    if (sep == NULL){
        return NULL;
    }
    size_t klen = sep - str;
    char* key = malloc(klen + 1);
    memcpy(key, str, klen);
    key[klen] = '\0';
    char* val = strdup(sep + 3);
    val[strcspn(val, "\r\n")] = '\0';
    kvp* res = createKeyVal(key, val);
    free(key);
    free(val);
    return res;
}

Commit* initCommit(){
    Commit* c = malloc(sizeof(Commit));
    c->T = malloc(NCOMMIT * sizeof(kvp*));
    c->size = NCOMMIT;
    for (int i = 0; i < c->size; i++) {
        c->T[i] = NULL;
    }
    c->n = 0;
    return c;
}

void freeCommit(Commit* c){
    if (c == NULL){
        return;
    }
    for (int i = 0; i < c->size; i++){
        freeKeyVal(c->T[i]);
    }
    free(c->T);
    free(c);
}

// Ajoute ou remplace la valeur associée à key.
void commitSet(Commit* c, char* key, char* value){
    int p = sdbm((unsigned char*)key) % c->size;
    for (int attempt = 0; attempt < c->size; attempt++){
        if (c->T[p] == NULL){
            c->T[p] = createKeyVal(key, value);
            c->n++;
            return;
        }
        if (strcmp(c->T[p]->key, key) == 0){
            free(c->T[p]->value);
            c->T[p]->value = strdup(value);
            return;
        }
        p = (p + 1) % c->size; // sondage linéaire
    }
    printf("Erreur : commit plein.\n");
}

Commit* createCommit(char* hash){
    Commit* c = initCommit();
    commitSet(c, "tree", hash);
    return c;
}

char* commitGet(Commit *c, char *key){
    int p = sdbm((unsigned char*)key) % c->size;
    for (int attempt = 0; attempt < c->size && c->T[p] != NULL; attempt++){
        if (strcmp(c->T[p]->key, key) == 0) {
            return c->T[p]->value;
        }
        p = (p + 1) % c->size;
    }
    return NULL;
}

char* cts(Commit* c){
    size_t len = 1;
    for (int i = 0; i < c->size; i++){
        if (c->T[i] != NULL){
            len += strlen(c->T[i]->key) + strlen(c->T[i]->value) + 4;
        }
    }
    char* str = malloc(len);
    str[0] = '\0';
    for (int i = 0; i < c->size; i++) {
        if (c->T[i] != NULL) {
            char* tmp = kvts(c->T[i]);
            strcat(str, tmp);
            strcat(str, "\n");
            free(tmp);
        }
    }
    return str;
}

Commit* stc(char* ch){
    Commit* c = initCommit();
    char* deb = ch;
    while (*deb != '\0'){
        char* fin = strchr(deb, '\n');
        size_t n = fin ? (size_t)(fin - deb) : strlen(deb);
        char* line = malloc(n + 1);
        memcpy(line, deb, n);
        line[n] = '\0';
        kvp* elem = stkv(line);
        if (elem != NULL){
            commitSet(c, elem->key, elem->value);
            freeKeyVal(elem);
        }
        free(line);
        if (fin == NULL){
            break;
        }
        deb = fin + 1;
    }
    return c;
}

Commit* ftc(char* file){
    char* content = readFile(file);
    if (content == NULL) {
        return NULL;
    }
    Commit* c = stc(content);
    free(content);
    return c;
}

void ctf(Commit* c, char* file){
    char* cs = cts(c);
    if (writeFile(file, cs) != 0){
        printf("Erreur : impossible d'écrire %s\n", file);
    }
    free(cs);
}

// Enregistre le commit (fichier .c) et renvoie son hash.
char* blobCommit(Commit* c){
    char* content = cts(c);
    char* hash = sha256string(content);
    char* path = hashToFile(hash);
    strcat(path, ".c");
    if (writeFile(path, content) != 0){
        printf("Erreur : impossible d'écrire %s\n", path);
    }
    free(path);
    free(content);
    return hash;
}
