#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "../include/mygit.h"

static void usage(const char* prog){
    printf("Utilisation :\n");
    printf("  %s init : initialise le dépôt dans le dossier courant\n", prog);
    printf("  %s refs-list : affiche toutes les références\n", prog);
    printf("  %s create-ref <nom> [hash] : crée ou modifie une référence\n", prog);
    printf("  %s delete-ref <nom> : supprime une référence\n", prog);
    printf("  %s add <élément> [<élément> ...] : prépare des fichiers ou dossiers pour le prochain commit\n", prog);
    printf("  %s add-list : affiche la zone de préparation\n", prog);
    printf("  %s clear-add : vide la zone de préparation\n", prog);
    printf("  %s commit <branche> [-m <message>] : enregistre un commit sur la branche\n", prog);
    printf("  %s get-current-branch : affiche la branche courante\n", prog);
    printf("  %s branch <nom> : crée une branche\n", prog);
    printf("  %s branch-print <nom> : affiche les commits d'une branche\n", prog);
    printf("  %s checkout-branch <nom> : se place sur une branche\n", prog);
    printf("  %s checkout-commit <début du hash> : se place sur un commit\n", prog);
    printf("  %s merge <branche> [message] : fusionne la branche dans la branche courante\n", prog);
}

// Vérifie qu'il y a au moins n arguments après la commande.
static int needArgs(int argc, int n, const char* syntax){
    if (argc - 2 < n){
        printf("Utilisation : %s\n", syntax);
        return 0;
    }
    return 1;
}

// Concatène argv[from..argc-1] séparés par des espaces (NULL s'il n'y en a pas).
// Les retours à la ligne sont remplacés par des espaces.
static char* joinArgs(int argc, char* argv[], int from){
    if (from >= argc){
        return NULL;
    }
    size_t len = 1;
    for (int i = from; i < argc; i++){
        len += strlen(argv[i]) + 1;
    }
    char* res = malloc(len);
    res[0] = '\0';
    for (int i = from; i < argc; i++){
        strcat(res, argv[i]);
        if (i < argc - 1){
            strcat(res, " ");
        }
    }
    for (char* p = res; *p; p++){
        if (*p == '\n' || *p == '\r'){
            *p = ' ';
        }
    }
    return res;
}

// Demande un nombre entre min et max (0 si l'entrée est fermée).
static int askChoice(int min, int max){
    char line[64];
    while (fgets(line, sizeof(line), stdin) != NULL){
        int choice = atoi(line);
        if (choice >= min && choice <= max){
            return choice;
        }
        printf("Veuillez entrer un nombre entre %d et %d : ", min, max);
        fflush(stdout);
    }
    return 0;
}

static void printMergeResult(int res, char* current, char* remote){
    if (res == 0){
        printf("Fusion de %s dans %s terminée.\n", remote, current);
    } else if (res == 1){
        printf("Des conflits subsistent entre %s et %s.\n", current, remote);
    }
}

static int commandMerge(int argc, char* argv[]){
    char* remote = argv[2];
    if (!branchExists(remote)){
        printf("La branche %s n'existe pas.\n", remote);
        return 1;
    }
    char* current = getCurrentBranch();
    if (current == NULL){
        return 1;
    }
    char* msg = joinArgs(argc, argv, 3);
    List* conflicts = NULL;
    int res = merge(remote, msg, &conflicts);

    if (res == 1){
        printf("Impossible de fusionner : %d élément(s) en conflit.\n", sizeList(conflicts));
        for (Cell* c = *conflicts; c != NULL; c = c->next){
            printf(" - %s\n", c->data);
        }
        printf("1. Garder les versions de la branche courante (%s)\n", current);
        printf("2. Garder les versions de l'autre branche (%s)\n", remote);
        printf("3. Choisir pour chaque élément\n");
        printf("4. Annuler\n");
        printf("Votre choix : ");
        fflush(stdout);
        int choice = askChoice(1, 4);
        char* deletion_msg = "Suppression des conflits avant fusion";
        List* new_conflicts = NULL;

        switch (choice){
        case 1:
            createDeletionCommit(remote, conflicts, deletion_msg);
            res = merge(remote, msg, &new_conflicts);
            printMergeResult(res, current, remote);
            break;
        case 2:
            createDeletionCommit(current, conflicts, deletion_msg);
            res = merge(remote, msg, &new_conflicts);
            printMergeResult(res, current, remote);
            break;
        case 3: {
            List* remote_suppr = initList();
            List* current_suppr = initList();
            for(Cell *file = *conflicts; file != NULL; file = file->next){
                printf("Pour %s, quelle version garder ?\n1. %s\n2. %s\nVotre choix : ",
                       file->data, current, remote);
                fflush(stdout);
                int c = askChoice(1, 2);
                if (c == 0){
                    break;
                }
                insertFirst(c == 1 ? remote_suppr : current_suppr, buildCell(file->data));
            }
            if (*current_suppr) createDeletionCommit(current, current_suppr, deletion_msg);
            if (*remote_suppr) createDeletionCommit(remote, remote_suppr, deletion_msg);
            res = merge(remote, msg, &new_conflicts);
            printMergeResult(res, current, remote);
            freeList(remote_suppr);
            freeList(current_suppr);
            break;
        }
        default:
            printf("Fusion annulée.\n");
            break;
        }
        freeList(new_conflicts);
    } else{
        printMergeResult(res, current, remote);
    }
    freeList(conflicts);
    free(msg);
    free(current);
    return res == 0 ? 0 : 1;
}

int main(int argc, char* argv[]){
    if(argc == 1 || strcmp(argv[1], "help") == 0 || strcmp(argv[1], "--help") == 0){
        usage(argv[0]);
        return 0;
    }
    char* cmd = argv[1];

    if(strcmp(cmd, "init")==0){
        initRefs();
        initBranch();
        printf("Dépôt initialisé.\n");
        return 0;
    }

    if (!file_exists(".refs")){
        printf("Aucun dépôt ici : lancez d'abord \"%s init\".\n", argv[0]);
        return 1;
    }

    if(strcmp(cmd, "refs-list")==0 || strcmp(cmd, "list-refs")==0){
        printf("REFS :\n");
        List* L = listdir(".refs");
        for(Cell* ptr = L ? *L : NULL; ptr != NULL; ptr = ptr->next){
            if(ptr->data[0] == '.'){
                continue;
            }
            char* content = getRef(ptr->data);
            printf("- %s \t %s\n", ptr->data, content ? content : "");
            free(content);
        }
        freeList(L);
        return 0;
    }

    if(strcmp(cmd, "create-ref")==0){
        if (!needArgs(argc, 1, "create-ref <nom> [hash]")) return 1;
        createUpdateRef(argv[2], argc > 3 ? argv[3] : "");
        return 0;
    }

    if(strcmp(cmd, "delete-ref")==0){
        if (!needArgs(argc, 1, "delete-ref <nom>")) return 1;
        deleteRef(argv[2]);
        return 0;
    }

    if(strcmp(cmd, "add")==0){
        if (!needArgs(argc, 1, "add <élément> [<élément> ...]")) return 1;
        for(int i=2; i<argc; i++){
            myGitAdd(argv[i]);
        }
        return 0;
    }

    if(strcmp(cmd, "clear-add")==0){
        remove(".add");
        return 0;
    }

    if(strcmp(cmd, "add-list")==0 || strcmp(cmd, "list-add")==0){
        printf("Zone de préparation :\n");
        WorkTree* wt = ftwt(".add");
        if (wt != NULL){
            char* tmp = wtts(wt);
            printf("%s", tmp);
            free(tmp);
            freeWT(wt);
        }
        return 0;
    }

    if(strcmp(cmd, "commit")==0){
        if (!needArgs(argc, 1, "commit <branche> [-m <message>]")) return 1;
        char* msg = NULL;
        if (argc > 3){
            if (strcmp(argv[3], "-m") != 0 || argc < 5){
                printf("Utilisation : commit <branche> [-m <message>]\n");
                return 1;
            }
            msg = joinArgs(argc, argv, 4);
        }
        myGitCommit(argv[2], msg);
        free(msg);
        return 0;
    }

    if(strcmp(cmd, "get-current-branch")==0){
        char * current_branch = getCurrentBranch();
        if (current_branch == NULL) return 1;
        printf("La branche courante est %s\n", current_branch);
        free(current_branch);
        return 0;
    }

    if(strcmp(cmd, "branch")==0){
        if (!needArgs(argc, 1, "branch <nom>")) return 1;
        if(branchExists(argv[2])){
            printf("La branche %s existe déjà.\n", argv[2]);
            return 1;
        }
        createBranch(argv[2]);
        printf("La branche %s a été créée.\n", argv[2]);
        return 0;
    }

    if(strcmp(cmd, "branch-print")==0){
        if (!needArgs(argc, 1, "branch-print <nom>")) return 1;
        if(!branchExists(argv[2])){
            printf("La branche %s n'existe pas.\n", argv[2]);
            return 1;
        }
        printBranch(argv[2]);
        return 0;
    }

    if(strcmp(cmd, "checkout-branch")==0){
        if (!needArgs(argc, 1, "checkout-branch <nom>")) return 1;
        if(!branchExists(argv[2])){
            printf("La branche %s n'existe pas.\n", argv[2]);
            return 1;
        }
        myGitCheckoutBranch(argv[2]);
        printf("Branche courante : %s\n", argv[2]);
        return 0;
    }

    if(strcmp(cmd, "checkout-commit")==0){
        if (!needArgs(argc, 1, "checkout-commit <début du hash>")) return 1;
        if (myGitCheckoutCommit(argv[2]) != 0) return 1;
        printf("Déplacé sur le commit commençant par %s\n", argv[2]);
        return 0;
    }

    if(strcmp(cmd, "merge")==0){
        if (!needArgs(argc, 1, "merge <branche> [message]")) return 1;
        return commandMerge(argc, argv);
    }

    printf("Commande inconnue : %s\n\n", cmd);
    usage(argv[0]);
    return 1;
}
