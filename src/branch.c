#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../include/branch.h"

void initBranch(){
	if (writeFile(".current_branch", "master") != 0){
		perror("Problème lors de l'écriture du fichier .current_branch");
	}
}

int branchExists(char *branch){
	List *refs = listdir(".refs");
	if (refs == NULL){
		return 0;
	}
	int result = searchList(refs, branch) != NULL;
	freeList(refs);
	return result;
}

void createBranch(char *branch){
	if(branch == NULL){
		return;
	}
	char *hash = getRef("HEAD");
	if(hash == NULL){
		return;
	}
	createUpdateRef(branch, hash);
	free(hash);
}

// Nom de la branche courante, ou NULL si le dépôt n'est pas initialisé.
char *getCurrentBranch(){
	char* buff = readFile(".current_branch");
	if (buff == NULL){
		printf("Branche courante inconnue : lancez d'abord init.\n");
		return NULL;
	}
	buff[strcspn(buff, "\r\n")] = '\0';
	return buff;
}

// Chemin du fichier d'un commit, ou NULL si le hash est vide ou invalide.
char* commitPath(char* hash){
	char *hash_path = hashToPath(hash);
	if(hash_path == NULL){
		return NULL;
	}
	strcat(hash_path, ".c");
	return hash_path;
}

// Commit correspondant au hash, ou NULL s'il est introuvable.
static Commit* loadCommit(char* hash){
	char* path = commitPath(hash);
	if (path == NULL){
		return NULL;
	}
	Commit* c = ftc(path);
	free(path);
	return c;
}

// Affiche les commits de la branche, du plus récent au plus ancien.
void printBranch(char *branch){
	char *hash = getRef(branch);
	while (hash != NULL && hash[0] != '\0'){
		Commit* c = loadCommit(hash);
		if (c == NULL){
			printf("Commit %s introuvable.\n", hash);
			break;
		}
		char *msg = commitGet(c, "message");
		if (msg){
			printf("%s => \"%s\"\n", hash, msg);
		} else{
			printf("%s\n", hash);
		}
		char *prev = commitGet(c, "predecessor");
		free(hash);
		hash = prev ? strdup(prev) : NULL;
		freeCommit(c);
	}
	free(hash);
}

// Hash des commits de la branche, du plus ancien au plus récent.
List *branchList(char *branch){
	char *hash = getRef(branch);
	if(hash == NULL){
		return NULL;
	}
	List *L = initList();
	while (hash != NULL && hash[0] != '\0'){
		Commit* c = loadCommit(hash);
		if (c == NULL){
			break;
		}
		insertFirst(L, buildCell(hash));
		char *prev = commitGet(c, "predecessor");
		free(hash);
		hash = prev ? strdup(prev) : NULL;
		freeCommit(c);
	}
	free(hash);
	return L;
}

List *getAllCommits(){
	List *L = initList();
	List *content = listdir(".refs");
	if (content == NULL){
		return L;
	}
	for(Cell *cursor = *content; cursor != NULL; cursor = cursor->next){
		if(cursor->data[0] == '.') continue;

		List *list = branchList(cursor->data);
		if (list == NULL) continue;
		for (Cell *cell = *list; cell != NULL; cell = cell->next){
			if(searchList(L, cell->data) == NULL){
				insertFirst(L, buildCell(cell->data));
			}
		}
		freeList(list);
	}
	freeList(content);
	return L;
}
