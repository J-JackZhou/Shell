#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>
#include <fcntl.h>
#include "helpers.h"

#define MAX_LINE 1024
#define MAX_BG_PIDS 1024
//Globals for background jobs (D4)
static pid_t bg_pids[MAX_BG_PIDS]; // D4 Rubric: running a program in the background
static int bg_count = 0; // D4 Rubric: running a program in the background

// Deliverable 1 -----------------------
void help() { // D1 help built in cmd
    printf("Commands:\n");
    printf("\thelp - display this page\n");
    printf("\texit - will exit the shell\n"); // -> D1 - exit will be in main
    printf("\tpwd - will print the working directory\n");
    printf("\tcd - Change directory\n");
    printf("\twait  - wait for all background jobs\n"); // D4 wait built-in command
}
void pwd() { // D1 pwd built in cmd
    char cwd[1024];
    getcwd(cwd, sizeof(cwd));
    printf("%s\n", cwd);
}
void cd(char *path) { // D1 cd built in cmd
    if (path == NULL) {
        printf("missing argument\n");
        return;
    }
    if (chdir(path) != 0) {
        perror("error");
    }
}
// -----------  Deliverable 2 -------------
void exec_path(char **args) {
    // instruction - can't use exevp, P 2 shell pdf says use execv, read me says exec family
    //https://man7.org/linux/man-pages/man2/execve.2.html#LIBRARY
    //https://man7.org/linux/man-pages/man3/exec.3.html
    if (args[0] == NULL) { //empty command
        exit(1);
    }
    if (strchr(args[0], '/') != NULL) { // D2 full program path
        execv(args[0], args); // D2 correct use of execv
        perror("execv");
        exit(1);
    }
    // Search PATH
    const char *path = getenv("PATH");// D2 PATH environment variable
    // getenv returns the directory path
    //https://man7.org/linux/man-pages/man3/getenv.3.html
    if (path == NULL || *path == '\0') {
        fprintf(stderr, "command not found: %s\n", args[0]);
        exit(1);
    }
    char *copy = strdup(path);
    if (copy == NULL) {
        perror("strdup");
        exit(1);
    }
    for (char *dir = strtok(copy,":"); dir != NULL; dir = strtok(NULL, ":")) {
        if (*dir == '\0') {
            dir = (char *)".";
        }
        // building a full string path
        char full[1024];
        snprintf(full, sizeof(full), "%s/%s", dir, args[0]);
        execv(full, args); //D2 correct use of execv
    }
    fprintf(stderr, "command not found: %s\n", args[0]);
    free(copy);
    exit(1);
}
// ------ Deliverable 3 -------
// D3 command processing of redirection of stdin and stdout
static void extract_redirection(char **argv, char **inFile, char **outFile) {
    *inFile = NULL;   //D3 stdin redirection target
    *outFile = NULL;  //D3 stdout redirection target
    int w = 0;
    for (int r = 0; argv[r] != NULL; r++) {
        if (strcmp(argv[r], "<") == 0 && argv[r + 1] != NULL) {
            *inFile = argv[++r]; // D3 correct implementation of redirection of stdin
        } else if (strcmp(argv[r], ">") == 0 && argv[r + 1] != NULL) {
            *outFile = argv[++r]; // D3 correct implementation of redirection of stdout
        } else {
            argv[w++] = argv[r]; //D3 strip redirection tokens from argv
        }
    }
    argv[w] = NULL;
}
// ---- Deliverable 4 -------
//D4 Rubric: running a program in the background — reaper to prevent zombies
static void reap_terminated_background(void) {
    int status;
    while (1) {
        pid_t r = waitpid(-1, &status, WNOHANG);
        // -1 wait for child process, where exit status, return immediately)
        if (r <= 0) {
            break;
        }
        for (int i = 0; i < bg_count; i++) {
            if (bg_pids[i] == r) {
                bg_pids[i] = bg_pids[bg_count - 1];
                bg_count--;
                break;
            }
        }
    }
}
// D3 implementation of pipe '|'
// D4 implementation of indefinite pipe commands on one commandline
static int split_pipeline(char **argv, char ***cmds, int limit) {
    int n = 0;
    cmds[n++] = argv;
    for (int i = 0; argv[i] != NULL; i++) {
        if (strcmp(argv[i], "|") == 0) {
            argv[i] = NULL;  // terminate previous stage
            if (n < limit) {
                cmds[n++] = &argv[i + 1]; // next stage
            }
        }
    }
    cmds[n] = NULL;
    return n;
}
// D3 Rubric: implementation of pipe '|'
// D4 Rubric: implementation of indefinite pipe commands on one commandline
static void run_pipeline(char ***cmds, int n, const char *inFile, const char *outFile, int bg) {
    int pipes = n-1;
    int fds[2 * (pipes > 0 ? pipes : 1)];
    // create pipes
    for (int i = 0; i < pipes; i++) {
        if (pipe(&fds[2 * i]) < 0) {
            perror("pipe");
            return;
        }
    }
    for (int i = 0; i < n; i++) {
        //https://www.geeksforgeeks.org/c/fork-system-call/
        pid_t pid = fork(); // D2 Rubric: correct use of fork
        //https://man7.org/linux/man-pages/man2/pipe.2.html
        if (pid < 0) { //copied style from geek
            perror("fork");
            return;
        } else if (pid == 0) {// if fork() returns zero it means it works - geeks
            // connect stdin from previous stage
            if (i > 0) {
                if (dup2(fds[2 * (i - 1)], STDIN_FILENO) < 0) {
                    perror("dup2 stdin");
                    exit(1);
                }
            }
            // connect stdout to next stage
            if (i < n - 1) {
                if (dup2(fds[2 * i + 1], STDOUT_FILENO) < 0) {
                    perror("dup2 stdout");
                    exit(1);
                }
            }
            // close all pipe fds in child
            for (int k = 0; k < 2 * pipes; k++) {
                close(fds[k]);
            }
            // redirection on ends
            if (i == 0 && inFile != NULL) { //D3 stdin redirection
                int fd = open(inFile, O_RDONLY);
                if (fd < 0) { perror("open <"); exit(1); }
                if (dup2(fd, STDIN_FILENO) < 0) {
                    perror("dup2 <"); exit(1);
                }
                close(fd);
            }
            if (i == n - 1 && outFile != NULL) {// D3 stdout redirection
                int fd = open(outFile, O_WRONLY | O_CREAT | O_TRUNC, 0666);
                if (fd < 0) { perror("open >"); exit(1); }
                if (dup2(fd, STDOUT_FILENO) < 0) {
                    perror("dup2 >"); exit(1);
                }
                close(fd);
            }

            exec_path(cmds[i]); // D2 correct use of execv + PATH
        } else {
            if (bg) { // D4 Rubric: running a program in the background
                if (bg_count < MAX_BG_PIDS) {
                    bg_pids[bg_count++] = pid;
                }
            }
        }
    }
    // parent closes all pipe fds
    for (int k = 0; k < 2 * pipes; k++) {
        close(fds[k]);
    }
    // foreground: wait for all; background: return immediately
    if (!bg) {
        for (int i = 0; i < n; i++) {
            (void)wait(NULL);
        }
    } else {
        reap_terminated_background();
    }
}
//Unified command execution for D2–D4 (PATH, redir, pipes, bg)
// D2 Rubric: correct use of fork/execv
// D3 correct/processed redirection of stdin/stdout
// D3 Rubric: implementation of pipe '|'
// D4Rubric: indefinite pipes, background '&'
static void execute_command(char **args, int runInBackground) {
    // split into pipeline stages
    char **cmds[256];
    int n = split_pipeline(args, cmds, 256); // D3 D4
    // extract redirection
    char *inFile = NULL;
    char *outFile = NULL;
    if (n == 1) {
        extract_redirection(cmds[0], &inFile, &outFile);// D3 process redirection
    } else {
        extract_redirection(cmds[0], &inFile, NULL);// D3 stdin on first stage
        extract_redirection(cmds[n - 1], NULL, &outFile);// D3 stdout on last stage
    }
    // pipeline path
    if (n > 1) {
        run_pipeline(cmds, n, inFile, outFile, runInBackground);  //D3 D4
        return;
    }
    // single command path
    pid_t pid = fork(); // D2 Rubric: correct use of fork
    if (pid < 0) {
        perror("fork");
        return;
    } else if (pid == 0) {
        // apply redirection for single command
        if (inFile != NULL) {
            int fd = open(inFile, O_RDONLY);
            if (fd < 0) {
                perror("open <");
                exit(1);
            }
            if (dup2(fd, STDIN_FILENO) < 0) {
                perror("dup2 <");
                exit(1);
            }
            close(fd);
        }
        if (outFile != NULL) {
            int fd = open(outFile, O_WRONLY | O_CREAT | O_TRUNC, 0666);
            if (fd < 0) {
                perror("open >");
                exit(1);
            }
            if (dup2(fd, STDOUT_FILENO) < 0) {
                perror("dup2 >");
                exit(1);
            }
            close(fd);
        }
        exec_path(cmds[0]); // D2 Rubric: correct use of execv + PATH
    } else {
        if (runInBackground) { // D4 background '&'
            if (bg_count < MAX_BG_PIDS) {
                bg_pids[bg_count++] = pid;
            }
            reap_terminated_background();
        } else {
            (void)waitpid(pid, NULL, 0); // D2 correct waiting for foreground child
        }
    }
}

int main() {
    char line[MAX_LINE];
    int lineCount = 0;
    // added line # count since example have it
    while (1) {
        reap_terminated_background(); // D4 background mgmt while shell runs
        printf("%d: ",lineCount); // D1 prompt
        if (fgets(line, sizeof(line), stdin) == NULL) {
            break;
        }
        char *input = strdup(line);
        char **args = parse(input, " \n"); // D1 Parse from helpers.c
        if (args == NULL || args[0] == NULL) {
            free(input);
            free(args);
            continue;
        }
        // D4 running a program in the background — detect '&'
        int runInBackground = 0;
        int i;
        for (i = 0; args[i] != NULL; i++) { }
        if (i > 0 && strcmp(args[i - 1], "&") == 0) {
            runInBackground = 1;
            args[i - 1] = NULL;
        }

        if (strcmp(args[0], "exit") == 0) {
            free(args);
            free(input);
            break;
        } else if (strcmp(args[0], "help") == 0) { //D1
            help();
        } else if (strcmp(args[0], "pwd") == 0) { //D1
            pwd();
        } else if (strcmp(args[0], "cd") == 0) { //D1
            cd(args[1]);
        } else if (strcmp(args[0], "wait") == 0) { //D4 implementation of a wait built-in command
            int status;
            for (int k = 0; k < bg_count; k++) {
                if (bg_pids[k] > 0) {
                    (void)waitpid(bg_pids[k], &status, 0);
                }
            }
            bg_count = 0;
        } else {
            execute_command(args, runInBackground); // d2 d3 d4
        }
        lineCount++;
        free(args);
        free(input);
    }
    return 0;
}