#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/merge.h"

// Fusionne deux WorkTree. Les éléments présents des deux côtés avec un contenu
// ou des droits différents sont ajoutés à *conflicts et exclus du résultat.
WorkTree *mergeWorkTrees(WorkTree *wt1, WorkTree *wt2, List **conflicts){
    WorkTree *wt = initWorkTree();

    if (wt1 && wt2){
        for(int i = 0; i < wt1->n; i++){
            int j = inWorkTree(wt2, wt1->tab[i].name);
            if (j == -1){
                continue;
            }
            char *h1 = wt1->tab[i].hash, *h2 = wt2->tab[j].hash;
            int same_hash = (h1 && h2) ? strcmp(h1, h2) == 0 : h1 == h2;
            if (!same_hash || wt1->tab[i].mode != wt2->tab[j].mode){
                insertFirst(*conflicts, buildCell(wt1->tab[i].name));
            }
        }
    }

    WorkTree *sources[2] = {wt1, wt2};
    for (int s = 0; s < 2; s++){
        if (sources[s] == NULL) continue;
        for(int i = 0; i < sources[s]->n; i++){
            WorkFile *f = &sources[s]->tab[i];
            if(!searchList(*conflicts, f->name)){
                appendWorkTree(wt, f->name, f->hash, f->mode);
            }
        }
    }
    return wt;
}

// WorkTree du dernier commit d'une branche, ou NULL. Remplit *commit_hash.
static WorkTree* branchWorkTree(char* branch, char** commit_hash){
    *commit_hash = getRef(branch);
    if (*commit_hash == NULL || (*commit_hash)[0] == '\0'){
        printf("La branche %s n'a aucun commit.\n", branch);
        return NULL;
    }
    char* path = commitPath(*commit_hash);
    Commit* c = path ? ftc(path) : NULL;
    free(path);
    if (c == NULL){
        printf("Commit %s introuvable.\n", *commit_hash);
        return NULL;
    }
    char* wt_path = workTreePath(commitGet(c, "tree"));
    WorkTree* wt = wt_path ? ftwt(wt_path) : NULL;
    free(wt_path);
    freeCommit(c);
    if (wt == NULL){
        printf("Contenu du commit %s introuvable.\n", *commit_hash);
    }
    return wt;
}

// Fusionne remote_branch dans la branche courante.
// Renvoie 0 si la fusion est faite, 1 en cas de conflits (*conflicts est alors
// rempli, à libérer par l'appelant), -1 en cas d'erreur.
int merge(char* remote_branch, char* message, List** conflicts){
    *conflicts = NULL;
    char *current_name = getCurrentBranch();
    if (current_name == NULL){
        return -1;
    }
    if (strcmp(current_name, remote_branch) == 0){
        printf("Impossible de fusionner une branche avec elle-même.\n");
        free(current_name);
        return -1;
    }

    char *current_hash = NULL, *remote_hash = NULL;
    WorkTree *current_wt = branchWorkTree(current_name, &current_hash);
    WorkTree *remote_wt = current_wt ? branchWorkTree(remote_branch, &remote_hash) : NULL;
    if (current_wt == NULL || remote_wt == NULL){
        freeWT(current_wt);
        free(current_hash);
        free(remote_hash);
        free(current_name);
        return -1;
    }

    List *found = initList();
    WorkTree *merged_wt = mergeWorkTrees(current_wt, remote_wt, &found);
    int res;

    if (*found != NULL){
        *conflicts = found;
        res = 1;
    } else{
        freeList(found);
        // Le contenu des fichiers est déjà enregistré : il suffit d'enregistrer le WorkTree.
        char *tree_hash = blobWorkTree(merged_wt);
        Commit *merged_commit = createCommit(tree_hash);
        commitSet(merged_commit, "predecessor", current_hash);
        commitSet(merged_commit, "merged_predecessor", remote_hash);
        if(message != NULL){
            commitSet(merged_commit, "message", message);
        }
        char* commit_hash = blobCommit(merged_commit);

        createUpdateRef(current_name, commit_hash);
        createUpdateRef("HEAD", commit_hash);
        deleteRef(remote_branch);
        restoreCommit(commit_hash);

        free(commit_hash);
        freeCommit(merged_commit);
        free(tree_hash);
        res = 0;
    }

    freeWT(merged_wt);
    freeWT(current_wt);
    freeWT(remote_wt);
    free(current_hash);
    free(remote_hash);
    free(current_name);
    return res;
}

// Sur la branche branch, crée un commit qui retire les éléments de conflicts,
// puis revient sur la branche courante.
void createDeletionCommit(char *branch, List *conflicts, char* message){
    char *branchCour = getCurrentBranch();
    if (branchCour == NULL){
        return;
    }
    myGitCheckoutBranch(branch);

    char *hash = NULL;
    WorkTree *wt = branchWorkTree(branch, &hash);
    free(hash);
    if(wt == NULL){
        myGitCheckoutBranch(branchCour);
        free(branchCour);
        return;
    }

    remove(".add");
    createFile(".add");
    for(int i = 0; i < wt->n; i++){
        if(!searchList(conflicts, wt->tab[i].name)){
            myGitAdd(wt->tab[i].name);
        }
    }
    freeWT(wt);

    myGitCommit(branch, message);
    myGitCheckoutBranch(branchCour);
    free(branchCour);
}
