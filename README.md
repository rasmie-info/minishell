# minishell un interpréteur de commandes en C

Petit shell Unix écrit en langage C avec les appels système POSIX (`fork`, `execvp`, `pipe`, `dup2`, `waitpid`).
Projet universitaire (L2, Université Paris Cité, 2023), réécrit proprement

## Fonctionnalités

- Lancement des programmes du `PATH` (`ls`, `cat`, `grep`...)
- Tubes : `cmd1 | cmd2 | cmd3` (jusqu'à 16 commandes)
- Redirections : `< fichier`, `> fichier`, `>> fichier`
- Guillemets `"..."` et `'...'`, échappement `\x`, commentaires `#`
- Commandes internes : `cd`, `exit [code]`, `help`
- Ctrl+C arrête la commande en cours, pas le shell ; Ctrl+D quitte
- Codes de retour : 127 si la commande est introuvable, 2 en cas d'erreur de syntaxe

## Organisation

`src/main.c` Boucle principale : affiche le prompt, lit la ligne, l'analyse, l'exécute
`src/parser.c` Découpe la ligne en jetons et remplit une structure (commandes, arguments, redirections)
`src/exec.c` Crée un processus par commande, branche les tubes et les redirections, attend la fin
`tests/run_tests.sh` 27 tests automatiques (sortie attendue et codes de retour)

Fonctionnement d'une ligne `a | b > f` :
1. le **parser** produit deux commandes, `a` et `b` (avec `b` redirigée vers `f`) ;
2. l'**exécuteur** crée un tube, puis un fils pour chaque commande :
   la sortie de `a` va dans le tube, l'entrée de `b` vient du tube et `b` écrit dans `f` ;
3. le shell attend les deux fils et garde le code de retour du dernier.

`cd` et `exit` sont exécutées directement dans le shell, car un processus fils ne peut pas
changer le dossier courant de son parent ni le faire quitter.

## Compiler et lancer

Linux ou macOS, avec `gcc` et `make`.

```bash
make            # compile
./minishell     # lance le shell
```

## Tester

```bash
make test
```

Vérification des fuites mémoire :

```bash
valgrind --leak-check=full ./minishell
```