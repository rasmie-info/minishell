#include "exec.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

//Commandes internes 

// cd : change le dossier du shell lui-même (impossible dans un processus fils)
static int builtin_cd(command_t *c)
{
    const char *dir = (c->argc > 1) ? c->argv[1] : getenv("HOME");
    if (c->argc > 2) {
        fprintf(stderr, "minishell: cd: trop d'arguments\n");
        return 1;
    }
    if (dir == NULL) {
        fprintf(stderr, "minishell: cd: HOME non défini\n");
        return 1;
    }
    if (chdir(dir) != 0) {
        fprintf(stderr, "minishell: cd: %s: %s\n", dir, strerror(errno));
        return 1;
    }
    return 0;
}

// exit : demande la fin du shell avec le code donné
static int builtin_exit(command_t *c, int last_status, int *should_exit)
{
    if (c->argc > 1) {
        char *end;
        long code = strtol(c->argv[1], &end, 10);
        if (*end != '\0' || end == c->argv[1]) {
            fprintf(stderr, "minishell: exit: %s: nombre attendu\n", c->argv[1]);
            return 2;
        }
        last_status = (int)(code & 0xFF);
    }
    *should_exit = 1;
    return last_status;
}

// help : affiche l'aide (exécuté dans un fils, donc redirigeable)
static int builtin_help(void)
{
    printf("minishell - commandes internes : cd [dossier], exit [code], help\n"
           "Autres commandes : programmes du PATH (ls, cat, grep...)\n"
           "Syntaxe : cmd1 | cmd2,  cmd > fichier,  cmd >> fichier,  cmd < fichier,\n"
           "          \"texte\", 'texte', \\x,  # commentaire\n");
    return 0;
}

// Exécution d'un fils

// Applique les redirections "<", ">" et ">>" d'une commande (dans le fils)
static void apply_redirections(command_t *c)
{
    if (c->in != NULL) {
        int fd = open(c->in, O_RDONLY);
        if (fd < 0) {
            fprintf(stderr, "minishell: %s: %s\n", c->in, strerror(errno));
            exit(1);
        }
        dup2(fd, STDIN_FILENO);
        close(fd);
    }
    if (c->out != NULL) {
        int flags = O_WRONLY | O_CREAT | (c->append ? O_APPEND : O_TRUNC);
        int fd = open(c->out, flags, 0644);
        if (fd < 0) {
            fprintf(stderr, "minishell: %s: %s\n", c->out, strerror(errno));
            exit(1);
        }
        dup2(fd, STDOUT_FILENO);
        close(fd);
    }
}

// Code du processus fils : branche les tubes, redirige, puis lance la commnde
static void child(command_t *c, int in_fd, int out_fd, int unused_fd)
{
    signal(SIGINT, SIG_DFL); // Ctrl+C doit arreter le programme lancé

    if (in_fd != STDIN_FILENO) {
        dup2(in_fd, STDIN_FILENO);
        close(in_fd);
    }
    if (out_fd != STDOUT_FILENO) {
        dup2(out_fd, STDOUT_FILENO);
        close(out_fd);
    }
    if (unused_fd >= 0)
        close(unused_fd);
    apply_redirections(c);

    if (strcmp(c->argv[0], "help") == 0)
        exit(builtin_help());
    execvp(c->argv[0], c->argv);

    // On n'arrive ici que si execvp a échoué 
    if (errno == ENOENT) {
        fprintf(stderr, "minishell: %s : commande introuvable\n", c->argv[0]);
        exit(127);
    }
    fprintf(stderr, "minishell: %s: %s\n", c->argv[0], strerror(errno));
    exit(126);
}

// Tube complet 

int run_pipeline(pipeline_t *p, int last_status, int *should_exit)
{
    *should_exit = 0;
    if (p->count == 0)
        return last_status;

    // cd et exit seuls : exécutés directement dans le shell
    command_t *first = &p->cmds[0];
    if (p->count == 1 && strcmp(first->argv[0], "cd") == 0)
        return builtin_cd(first);
    if (p->count == 1 && strcmp(first->argv[0], "exit") == 0)
        return builtin_exit(first, last_status, should_exit);

    // Création d'un fils par commande, reliés par des tubes
    pid_t pids[MAX_CMDS];
    int started = 0;
    int in_fd = STDIN_FILENO;
    fflush(stdout);
    for (int i = 0; i < p->count; i++) {
        int fd[2] = { -1, STDOUT_FILENO };
        if (i < p->count - 1 && pipe(fd) != 0) {
            perror("minishell: pipe");
            break;
        }
        pid_t pid = fork();
        if (pid < 0) {
            perror("minishell: fork");
            if (fd[0] >= 0) { close(fd[0]); close(fd[1]); }
            break;
        }
        if (pid == 0)
            child(&p->cmds[i], in_fd, fd[1], fd[0]);

        //Parent : ferme ce qui ne lui sert plus et garde la sortie du tube
        pids[started++] = pid;
        if (in_fd != STDIN_FILENO)
            close(in_fd);
        if (fd[1] != STDOUT_FILENO)
            close(fd[1]);
        in_fd = fd[0];
    }
    if (in_fd != STDIN_FILENO && in_fd >= 0)
        close(in_fd);

    //attente de tous les fils ; le code renvoyé est celui du dernier 
    int status = 0, result = 1;
    for (int i = 0; i < started; i++) {
        while (waitpid(pids[i], &status, 0) < 0 && errno == EINTR)
            ;
        if (i == p->count - 1) {
            if (WIFEXITED(status))
                result = WEXITSTATUS(status);
            else if (WIFSIGNALED(status))
                result = 128 + WTERMSIG(status);
        }
    }
    return result;
}
