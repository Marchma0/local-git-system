# Format interne

## Fichiers créés par myGit

| Fichier ou dossier | Contenu |
|---|---|
| `.refs/` | Une référence par fichier (`master`, `HEAD`, autres branches), contenant le hash d'un commit |
| `.current_branch` | Nom de la branche courante |
| `.add` | Zone de préparation |
| `ab/cdef…` | Copie d'un fichier, rangée selon son hash SHA-256 |
| `ab/cdef….t` | Contenu d'un dossier : une ligne `nom<TAB>hash<TAB>droits` par élément |
| `ab/cdef….c` | Commit : lignes `clé : valeur` (`tree`, `predecessor`, `merged_predecessor`, `message`) |

## Organisation du code

Le code (`src/`, en-têtes dans `include/`) est découpé par notion : `hash.c` (SHA-256), `list.c`, `file.c`, `worktree.c` et `blobwt.c` (contenu des dossiers), `commit.c`, `ref.c`, `branch.c`, `checkout.c`, `merge.c`, et `mygit.c` (commandes).

## Déroulement d'une fusion

1. On récupère le dernier commit de chaque branche et le contenu de leur dossier racine.
2. Les éléments présents d'un seul côté, ou identiques des deux côtés, sont gardés.
3. Un élément présent des deux côtés avec un hash différent est un conflit.
4. Sans conflit, un commit de fusion est créé. Il a deux parents : `predecessor` (branche courante) et `merged_predecessor` (autre branche). L'autre branche est ensuite supprimée.
5. Avec des conflits, l'utilisateur choisit quelles versions garder (voir le README). Un commit qui retire les versions écartées est créé, puis la fusion est relancée.

## Empreintes

Les fichiers sont identifiés par leur SHA-256, calculé en C dans `src/hash.c` (sans appel à `sha256sum`). Le hash `abcdef…` est rangé dans `ab/cdef…`.
