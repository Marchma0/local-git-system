#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "../include/checkout.h"

// Chemin du fichier d'un WorkTree, ou NULL si le hash est vide ou invalide.
char* workTreePath(char* hash){
	char* path = hashToPath(hash);
	if (path == NULL){
		return NULL;
	}
	strcat(path, ".t");
	return path;
}

// Restaure dans le dossier courant les fichiers du commit.
void restoreCommit(char *hash){
	char *path = commitPath(hash);
	Commit *c = path ? ftc(path) : NULL;
	free(path);
	if(c == NULL){
		printf("Commit %s introuvable.\n", hash);
		return;
	}
	char *tree_path = workTreePath(commitGet(c, "tree"));
	WorkTree *wt = tree_path ? ftwt(tree_path) : NULL;
	if(wt == NULL){
		printf("Contenu du commit %s introuvable.\n", hash);
	} else{
		restoreWorkTree(wt, ".");
	}
	free(tree_path);
	freeCommit(c);
	freeWT(wt);
}

void myGitCheckoutBranch(char *branch){
	char* hash_commit = getRef(branch);
	if(hash_commit == NULL){
		return;
	}
	writeFile(".current_branch", branch);
	createUpdateRef("HEAD", hash_commit);
	if (hash_commit[0] != '\0'){
		restoreCommit(hash_commit);
	}
	free(hash_commit);
}

List *filterList(List * L, char *pattern){
	List *filtered = initList();
	size_t len = strlen(pattern);
	if(len>0){
		for(Cell *cursor = *L; cursor != NULL; cursor = cursor->next){
			if(strncmp(cursor->data, pattern, len)==0){
				insertFirst(filtered, buildCell(cursor->data));
			}
		}
	}
	return filtered;
}

int sizeList(List *L){
	int len = 0;
	if (L == NULL){
		return 0;
	}
	for(Cell *cursor = *L; cursor != NULL; cursor = cursor->next)
		len++;
	return len;
}

// Renvoie 0 si le déplacement a eu lieu.
int myGitCheckoutCommit(char* pattern){
	List *L = getAllCommits();
	List *filtered_list = filterList(L, pattern);
	int res = -1;

	int len = sizeList(filtered_list);
	if (len == 1){
		char *commit_hash = (*filtered_list)->data;
		createUpdateRef("HEAD", commit_hash);
		restoreCommit(commit_hash);
		res = 0;
	}
	else if (len == 0){
		printf("Aucun commit ne commence par %s.\n", pattern);
	}
	else {
		printf("Plusieurs commits commencent par %s :\n", pattern);
		for(Cell *c = *filtered_list; c; c = c->next)
			printf(" -> %s\n", c->data);
	}

	freeList(L);
	freeList(filtered_list);
	return res;
}
