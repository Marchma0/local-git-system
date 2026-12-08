# local-git-system

[![Tests](https://github.com/Marchma0/local-git-system/actions/workflows/tests.yml/badge.svg)](https://github.com/Marchma0/local-git-system/actions/workflows/tests.yml)

Une version simplifiée de Git écrite en C : commits, branches, retour à un ancien commit et fusion de branches, avec gestion des conflits. Projet étudiant (2023), corrigé et complété en 2026.

## Compilation

Il faut `gcc` et `make`.

```
make
```

Cela produit l'exécutable `myGit`. Le programme fonctionne sous Linux, macOS et Windows (MinGW : `mingw32-make`).

## Commandes

| Commande | Rôle |
|---|---|
| `myGit init` | Crée le dépôt dans le dossier courant |
| `myGit add <élément> [...]` | Prépare des fichiers ou dossiers pour le prochain commit |
| `myGit add-list` | Affiche la zone de préparation |
| `myGit clear-add` | Vide la zone de préparation |
| `myGit commit <branche> [-m <message>]` | Enregistre un commit sur la branche |
| `myGit branch <nom>` | Crée une branche à partir du commit courant (HEAD) |
| `myGit branch-print <nom>` | Affiche les commits d'une branche, du plus récent au plus ancien |
| `myGit get-current-branch` | Affiche la branche courante |
| `myGit checkout-branch <nom>` | Se place sur une branche et restaure ses fichiers |
| `myGit checkout-commit <début du hash>` | Se place sur un commit et restaure ses fichiers |
| `myGit merge <branche> [message]` | Fusionne la branche dans la branche courante |
| `myGit refs-list` | Affiche toutes les références |
| `myGit create-ref <nom> [hash]` | Crée ou modifie une référence |
| `myGit delete-ref <nom>` | Supprime une référence |

Sans argument, `myGit` affiche l'aide.

## Exemple

```
myGit init
myGit add rapport.txt images
myGit commit master -m "Première version"

myGit branch essai
myGit checkout-branch essai
# ... modifications ...
myGit add rapport.txt
myGit commit essai -m "Nouvelle introduction"

myGit checkout-branch master
myGit merge essai "Fusion de l'essai"
```

### Fusion avec conflits

Un élément est en conflit quand il existe dans les deux branches avec un contenu différent. `merge` propose alors :

1. garder les versions de la branche courante ;
2. garder les versions de l'autre branche ;
3. choisir élément par élément ;
4. annuler.

Pour les choix 1 à 3, un commit qui retire les versions écartées est créé sur la branche concernée, puis la fusion est relancée. Après une fusion réussie, l'autre branche est supprimée.

## Fonctionnement interne

Format des fichiers, organisation du code et déroulement d'une fusion : [docs/format-interne.md](docs/format-interne.md).

## Tests

```
make test
```

Cela lance des tests unitaires (`tests/test_units.c`) puis un scénario complet (`tests/scenario.sh`) : init, add, commit, branches, retour en arrière, fusion avec et sans conflit, fichiers binaires et noms avec espaces. Sur GitHub, les tests tournent à chaque envoi, aussi avec des détecteurs d'erreurs mémoire.

## Limites

- Les copies de fichiers (`ab/…`) sont rangées dans le dossier du projet. N'ajoutez donc pas le dossier courant lui-même (`myGit add .`).
- Un retour en arrière restaure les fichiers du commit, mais ne supprime pas les fichiers qui n'en font pas partie.
- La fusion compare les éléments de premier niveau : un dossier modifié des deux côtés est un seul conflit.
- Au plus 1 000 éléments par dossier. Les noms ne doivent contenir ni tabulation ni retour à la ligne.
- Sous Windows, seuls les droits en lecture et écriture sont conservés.

## Structure

```
src/        code C (un fichier par notion, mygit.c pour les commandes)
include/    en-têtes (.h)
tests/      tests unitaires et scénario complet
docs/       format interne et fonctionnement
Makefile    compilation (make) et tests (make test)
```
