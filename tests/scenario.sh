#!/bin/sh
# Scénario complet : init, add, commit, branches, checkout, merge (avec et sans conflit).
# Lancement : make test
set -u

BIN="$(cd "$(dirname "$0")/.." && pwd)/myGit"
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
cd "$WORK" || exit 1

FAILS=0
ok()   { echo "OK    $1"; }
fail() { echo "ÉCHEC $1"; FAILS=$((FAILS + 1)); }
check() { # check <description> <commande de test...>
    desc=$1; shift
    if "$@"; then ok "$desc"; else fail "$desc"; fi
}
# Lance myGit avec une limite de temps (protège contre les boucles infinies).
g() { timeout 20 "$BIN" "$@"; }

# --- Sans dépôt ---
out=$(g add x 2>&1)
check "refus sans init" sh -c 'echo "$0" | grep -q "init"' "$out"

# --- Premier commit ---
g init > /dev/null
out=$(g commit master 2>&1)
check "commit sans add : message clair" sh -c 'echo "$0" | grep -q "Rien à enregistrer"' "$out"

echo "version 1" > a.txt
echo "contenu" > "fichier avec espaces.txt"
mkdir dossier
echo "b" > dossier/b.txt
echo "caché" > dossier/.cache
printf 'binaire\000\001\002\377fin' > image.bin
g add a.txt "fichier avec espaces.txt" dossier image.bin
check "add-list contient le nom avec espaces" sh -c 'g() { "$1" add-list; }; g "$0" | grep -q "fichier avec espaces.txt"' "$BIN"
g commit master -m premier commit avec espaces > /dev/null
out=$(g branch-print master)
check "message de commit complet" sh -c 'echo "$0" | grep -q "\"premier commit avec espaces\""' "$out"
first=$(echo "$out" | tail -n 1 | cut -c1-12)

# --- Commit sans message (plantait avant) ---
echo "version 2" > a.txt
g add a.txt
check "commit sans -m" g commit master
check "deux commits sur master" test "$(g branch-print master | wc -l)" -eq 2

# --- Branche et fusion sans conflit ---
g branch feature > /dev/null
g checkout-branch feature > /dev/null
echo "nouveau" > c.txt
g add c.txt a.txt
g commit feature -m ajout de c > /dev/null
g checkout-branch master > /dev/null
rm c.txt
g merge feature fusion de feature > /dev/null
check "fusion : c.txt restauré" test -f c.txt
check "fusion : branche feature supprimée" test ! -f .refs/feature
out=$(g branch-print master)
check "fusion : message du commit de fusion" sh -c 'echo "$0" | head -n 1 | grep -q "\"fusion de feature\""' "$out"
check "fusion : historique conservé" sh -c 'echo "$0" | grep -q "premier commit avec espaces"' "$out"

# --- Fusion avec conflit : on garde la version de la branche courante ---
g branch conf > /dev/null
g checkout-branch conf > /dev/null
echo "version conf" > a.txt
g add a.txt
g commit conf -m modif conf > /dev/null
g checkout-branch master > /dev/null
echo "version master" > a.txt
g add a.txt
g commit master -m modif master > /dev/null
out=$(echo 1 | g merge conf fusion avec conflit 2>&1)
check "conflit détecté sur a.txt" sh -c 'echo "$0" | grep -q " - a.txt"' "$out"
check "conflit résolu, fusion terminée" sh -c 'echo "$0" | grep -q "Fusion de conf dans master terminée"' "$out"
check "version de master conservée" test "$(cat a.txt)" = "version master"

# --- Retour à un ancien commit ---
echo "modifié" > image.bin
rm -r dossier
g checkout-commit "$first" > /dev/null
check "checkout-commit : a.txt d'origine" test "$(cat a.txt)" = "version 1"
check "checkout-commit : dossier restauré" test "$(cat dossier/b.txt)" = "b"
printf 'binaire\000\001\002\377fin' > attendu.bin
check "checkout-commit : fichier binaire intact" cmp -s image.bin attendu.bin

# --- Erreurs gérées ---
check "branche inconnue refusée" sh -c '! timeout 20 "$0" checkout-branch absente > /dev/null' "$BIN"
check "commande inconnue refusée" sh -c '! timeout 20 "$0" nimporte > /dev/null' "$BIN"

if [ "$FAILS" -ne 0 ]; then
    echo "$FAILS vérification(s) en échec."
    exit 1
fi
echo "Scénario : OK"
