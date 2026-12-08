// Tests unitaires : make test
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/mygit.h"

static int failures = 0;

#define CHECK(cond) do { if (!(cond)) { \
    printf("ÉCHEC %s:%d : %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

static void check_hash(const char* input, const char* expected){
    char* h = sha256string(input);
    CHECK(strcmp(h, expected) == 0);
    free(h);
}

static void test_sha256(void){
    // Valeurs de référence (FIPS 180-4).
    check_hash("", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    check_hash("abc", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    check_hash("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
               "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
}

static void test_list(void){
    List* l = stol("a|b c|d");
    char* s = ltos(l);
    CHECK(strcmp(s, "a|b c|d") == 0);
    CHECK(searchList(l, "b c") != NULL);
    CHECK(searchList(l, "x") == NULL);
    free(s);
    freeList(l);

    List* empty = initList();
    s = ltos(empty);
    CHECK(strcmp(s, "") == 0);
    free(s);
    freeList(empty);
}

static void test_worktree(void){
    WorkTree* wt = initWorkTree();
    char name[64];
    // Beaucoup de fichiers : l'ancienne version débordait d'un tableau de 1000 caractères.
    for (int i = 0; i < 200; i++){
        sprintf(name, "dossier avec espaces/fichier %d.txt", i);
        appendWorkTree(wt, name, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", 644);
    }
    appendWorkTree(wt, "sans_hash", NULL, 755);
    CHECK(appendWorkTree(wt, "sans_hash", NULL, 755) == 200); // doublon : même position
    CHECK(wt->n == 201);

    char* s = wtts(wt);
    WorkTree* wt2 = stwt(s);
    CHECK(wt2->n == 201);
    CHECK(strcmp(wt2->tab[5].name, "dossier avec espaces/fichier 5.txt") == 0);
    CHECK(wt2->tab[5].mode == 644);
    CHECK(wt2->tab[200].hash == NULL);
    char* s2 = wtts(wt2);
    CHECK(strcmp(s, s2) == 0);
    free(s);
    free(s2);
    freeWT(wt);
    freeWT(wt2);
}

static void test_commit(void){
    Commit* c = createCommit("abc123");
    commitSet(c, "message", "un message : avec des espaces");
    commitSet(c, "message", "message remplacé avec espaces");
    CHECK(c->n == 2);
    char* s = cts(c);
    Commit* c2 = stc(s);
    CHECK(strcmp(commitGet(c2, "tree"), "abc123") == 0);
    CHECK(strcmp(commitGet(c2, "message"), "message remplacé avec espaces") == 0);
    CHECK(commitGet(c2, "absent") == NULL);
    free(s);
    freeCommit(c);
    freeCommit(c2);
}

static void test_paths(void){
    char* p = hashToPath("abcdef");
    CHECK(strcmp(p, "ab/cdef") == 0);
    free(p);
    CHECK(hashToPath("") == NULL);
    CHECK(hashToPath(NULL) == NULL);
    CHECK(commitPath("") == NULL);
}

static void test_merge_worktrees(void){
    WorkTree* a = initWorkTree();
    WorkTree* b = initWorkTree();
    appendWorkTree(a, "commun", "h1", 644);
    appendWorkTree(a, "conflit", "h2", 644);
    appendWorkTree(a, "seulement_a", "h3", 644);
    appendWorkTree(b, "commun", "h1", 644);
    appendWorkTree(b, "conflit", "h4", 644);
    appendWorkTree(b, "seulement_b", "h5", 644);
    List* conflicts = initList();
    WorkTree* m = mergeWorkTrees(a, b, &conflicts);
    CHECK(sizeList(conflicts) == 1 && strcmp((*conflicts)->data, "conflit") == 0);
    CHECK(m->n == 3 && inWorkTree(m, "conflit") == -1 && inWorkTree(m, "seulement_b") != -1);
    freeList(conflicts);
    freeWT(a);
    freeWT(b);
    freeWT(m);
}

int main(void){
    test_sha256();
    test_list();
    test_worktree();
    test_commit();
    test_paths();
    test_merge_worktrees();
    if (failures){
        printf("%d test(s) unitaire(s) en échec.\n", failures);
        return 1;
    }
    printf("Tests unitaires : OK\n");
    return 0;
}
