#ifndef PARSER_H
#define PARSER_H

#define MAX_ARGS 64   // arg max par commande
#define MAX_CMDS 16   // commndes max dans un tube

// Une commande simple, ses arguments et ses redirections
typedef struct {
    char *argv[MAX_ARGS + 1]; //terminé par NULL, comme attendu par execvp
    int argc;
    char *in;      // fichier pour "<", ou NULL
    char *out;     // fichier pour ">" ou ">>", ou NULL
    int append;    // 1 si ">>" 
} command_t;

//Une ligne : une ou plusieurs commandes reliées par des tubes "|"
typedef struct {
    command_t cmds[MAX_CMDS];
    int count;
} pipeline_t;

// Analyse la ligne. Renvoie 0 si OK, -1 si erreur de syntaxe. Une ligne vide donne count == 0
int parse_line(const char *line, pipeline_t *p);

// Libere la mémoire allouée par parse_line 
void free_pipeline(pipeline_t *p);

#endif
