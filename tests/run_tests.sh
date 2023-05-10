#!/bin/sh
# Tests du minishell : chaque test envoie des lignes au shell et compare la sortie
# Lancement : make test   (ou : sh tests/run_tests.sh depuis la racine du projet)

SHELL_BIN=./minishell
TMP=$(mktemp -d)
ok=0
ko=0

# check "nom" "lignes à exécuter" "sortie attendue"
check() {
    got=$(printf '%s\n' "$2" | (cd "$TMP" && "$OLDPWD/$SHELL_BIN") 2>&1)
    if [ "$got" = "$3" ]; then
        ok=$((ok + 1))
    else
        ko=$((ko + 1))
        printf 'ÉCHEC : %s\n  attendu : [%s]\n  obtenu  : [%s]\n' "$1" "$3" "$got"
    fi
}

# check_code "nom" "lignes" code_attendu
check_code() {
    printf '%s\n' "$2" | (cd "$TMP" && "$OLDPWD/$SHELL_BIN") >/dev/null 2>&1
    code=$?
    if [ "$code" -eq "$3" ]; then
        ok=$((ok + 1))
    else
        ko=$((ko + 1))
        printf 'ÉCHEC : %s (code attendu %s, obtenu %s)\n' "$1" "$3" "$code"
    fi
}

# Commandes simples et guillemets
check "commande simple"       "echo bonjour"                       "bonjour"
check "plusieurs arguments"   "echo a   b    c"                    "a b c"
check "guillemets doubles"    'echo "a   b"'                       "a   b"
check "guillemets simples"    "echo 'x | y'"                       "x | y"
check "échappement"           'echo a\ b'                          "a b"
check "commentaire"           "echo a # pas affiché"               "a"
check "ligne vide"            ""                                   ""

# Tubes
check "tube simple"           "echo bonjour | tr a-z A-Z"          "BONJOUR"
check "tube triple"           "printf 'c\nb\na\n' | sort | head -n 1" "a"
check "tube sans espaces"     "echo abc|wc -c"                     "4"

# Redirections
check "redirection >"         "echo un > f.txt
cat f.txt"                                                         "un"
check "redirection >>"        "echo un > g.txt
echo deux >> g.txt
cat g.txt"                                                         "un
deux"
check "redirection <"         "printf 'x\ny\n' > h.txt
wc -l < h.txt"                                                     "2"
check "tube + redirections"   "sort < h.txt | tr a-z A-Z > i.txt
cat i.txt"                                                         "X
Y"

# Commandes internes
check "cd puis pwd"           "cd /
pwd"                                                               "/"
check "help"                  "help | head -n 1"                   "minishell - commandes internes : cd [dossier], exit [code], help"

# Erreurs
check "commande introuvable"  "existe_pas"                         "minishell: existe_pas : commande introuvable"
check "fichier absent"        "cat < absent.txt"                   "minishell: absent.txt: No such file or directory"
check "syntaxe : tube final"  "echo a |"                           "minishell: erreur de syntaxe : '|' en fin de ligne"
check "syntaxe : tube initial" "| echo a"                          "minishell: erreur de syntaxe : '|' sans commande avant"
check "syntaxe : redirection" "echo a >"                           "minishell: erreur de syntaxe : nom de fichier attendu après une redirection"
check "syntaxe : guillemet"   'echo "abc'                          "minishell: erreur de syntaxe : guillemet \" non fermé"
check "cd dossier absent"     "cd /nexistepas"                     "minishell: cd: /nexistepas: No such file or directory"

# Codes de retour
check_code "exit avec code"   "exit 3"                             3
check_code "code de false"    "false"                              1
check_code "introuvable = 127" "existe_pas"                        127
check_code "syntaxe = 2"      "echo |"                             2

rm -rf "$TMP"
echo "$ok réussi(s), $ko échec(s)"
[ "$ko" -eq 0 ]
