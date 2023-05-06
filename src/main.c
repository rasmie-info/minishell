#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "exec.h"
#include "parser.h"

// Ctrl+C dans le shell : ne rien faire, juste interrompre la lecture 
static void on_sigint(int sig)
{
    (void)sig;
}

int main(void)
{
    // Installe le gestionnaire de Ctrl+C (sans relancer getline)
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_sigint;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);

    int interactive = isatty(STDIN_FILENO);
    char *line = NULL;
    size_t cap = 0;
    int status = 0;

    // Boucle principale pour lire, analyser, exécuter
    while (1) {
        if (interactive) {
            printf("minishell$ ");
            fflush(stdout);
        }

        errno = 0;
        if (getline(&line, &cap, stdin) < 0) {
            if (errno == EINTR) {   // Ctrl+C pr nouvelle ligne
                clearerr(stdin);
                printf("\n");
                continue;
            }
            if (interactive)        //Ctrl+D pr fin
                printf("exit\n");
            break;
        }

        pipeline_t p;
        if (parse_line(line, &p) != 0) {
            status = 2;
        } else {
            int should_exit;
            status = run_pipeline(&p, status, &should_exit);
            if (should_exit) {
                free_pipeline(&p);
                break;
            }
        }
        free_pipeline(&p);
    }

    free(line);
    return status;
}
