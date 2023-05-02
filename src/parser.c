#include "parser.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Types de jetons reconnus dans une ligne 
typedef enum { T_END, T_WORD, T_PIPE, T_IN, T_OUT, T_APPEND, T_ERROR } token_type;

/* Lit le jeton suivant à partir de *s et avance *s
   Pour un mot, *word reçoit une chaine allouée (à libérer). */
static token_type next_token(const char **s, char **word)
{
    const char *p = *s;

    // Saute les espaces ; '#' commence un commentaire
    while (isspace((unsigned char)*p))
        p++;
    if (*p == '\0' || *p == '#') {
        *s = p;
        return T_END;
    }

    // Opérateurs
    if (*p == '|') { *s = p + 1; return T_PIPE; }
    if (*p == '<') { *s = p + 1; return T_IN; }
    if (*p == '>') {
        if (p[1] == '>') { *s = p + 2; return T_APPEND; }
        *s = p + 1;
        return T_OUT;
    }

    // Mot : on copie les caractères en retirant les guillemets
    char *buf = malloc(strlen(p) + 1);
    if (buf == NULL) {
        perror("minishell: malloc");
        return T_ERROR;
    }
    size_t len = 0;
    while (*p != '\0' && !isspace((unsigned char)*p) && strchr("|<>", *p) == NULL) {
        if (*p == '"' || *p == '\'') {
            char quote = *p++;
            while (*p != '\0' && *p != quote)
                buf[len++] = *p++;
            if (*p == '\0') {
                fprintf(stderr, "minishell: erreur de syntaxe : guillemet %c non fermé\n", quote);
                free(buf);
                return T_ERROR;
            }
            p++; // guillemet fermant
        } else if (*p == '\\' && p[1] != '\0') {
            buf[len++] = p[1];
            p += 2;
        } else {
            buf[len++] = *p++;
        }
    }
    buf[len] = '\0';
    *word = buf;
    *s = p;
    return T_WORD;
}

// Affiche une erreur de syntaxe et renvoie -1 
static int syntax_error(const char *msg)
{
    fprintf(stderr, "minishell: erreur de syntaxe : %s\n", msg);
    return -1;
}

int parse_line(const char *line, pipeline_t *p)
{
    memset(p, 0, sizeof(*p));
    command_t *cmd = NULL;
    const char *s = line;
    char *word = NULL;
    token_type t;

    while ((t = next_token(&s, &word)) != T_END) {
        if (t == T_ERROR)
            return -1;

        // Debut d'une nouvelle commande si besoin
        if (cmd == NULL) {
            if (t == T_PIPE)
                return syntax_error("'|' sans commande avant");
            if (p->count == MAX_CMDS)
                return syntax_error("trop de commandes dans le tube");
            cmd = &p->cmds[p->count++];
        }

        if (t == T_WORD) {
            // Arg ordinaire
            if (cmd->argc == MAX_ARGS) {
                free(word);
                return syntax_error("trop d'arguments");
            }
            cmd->argv[cmd->argc++] = word;
        } else if (t == T_PIPE) {
            // Fin de la commande courante
            if (cmd->argc == 0)
                return syntax_error("commande vide avant '|'");
            cmd = NULL;
        } else {
            //Redirection : le jeton suivant doit être un nom de fichier
            token_type t2 = next_token(&s, &word);
            if (t2 == T_ERROR)
                return -1;
            if (t2 != T_WORD)
                return syntax_error("nom de fichier attendu après une redirection");
            char **target = (t == T_IN) ? &cmd->in : &cmd->out;
            free(*target); //si la redirection est répétée, la dernière gagne
            *target = word;
            if (t != T_IN)
                cmd->append = (t == T_APPEND);
        }
    }

    // Verif de fin de lign
    if (p->count > 0 && cmd == NULL)
        return syntax_error("'|' en fin de ligne");
    if (cmd != NULL && cmd->argc == 0)
        return syntax_error("commande attendue");
    return 0;
}

void free_pipeline(pipeline_t *p)
{
    //Libère chaque argument et chaque nom de fichier 
    for (int i = 0; i < p->count; i++) {
        command_t *c = &p->cmds[i];
        for (int j = 0; j < c->argc; j++)
            free(c->argv[j]);
        free(c->in);
        free(c->out);
    }
    p->count = 0;
}
