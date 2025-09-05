// Daniel Charouel Lab Section 203

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "listnode.h"
#include "exec.h"

#define MAX_INPUT 10000
#define MAX_TOKENS 10000
#define HISTORY_SIZE 100

// find next available node
int get_next_available_node_id(ListNode *head) {
    int id = 0;
    ListNode *current = head;

    while (1) {
        int id_in_use = 0;
        current = head;
        while (current) {
            if (current->id == id) {
                id_in_use = 1;
                break;
            }
            current = current->next;
        }
        if (!id_in_use) {
            return id;
        }
        id++;
    }
}

// helper function for cd
void handle_cd(char **args, int arg_count) {
    if (arg_count > 2) {
        fprintf(stderr, "error: too many arguments provided\n");
        return;
    }
    if (arg_count == 1) {
        fprintf(stderr, "error: missing argument for cd\n");
        return;
    }

    char path[1024] = {0};
    snprintf(path, sizeof(path), "%s", args[1]);

    if (chdir(path) != 0) {
        fprintf(stderr, "error: %s\n", strerror(errno));
    }
}


// free all nodes in linked list
void free_all_nodes(ListNode *head) {
    ListNode *current = head;
    while (current) {
        ListNode *temp = current;
        current = current->next;

        if (temp->command) free(temp->command);
        if (temp->arguments) {
            for (int i = 0; i < temp->arguments_length; i++) {
                if (temp->arguments[i]) free(temp->arguments[i]);
            }
            free(temp->arguments);
        }
        if (temp->file_contents) free(temp->file_contents);

        free(temp);
    }
}


// add new node
ListNode *add_new_node(ListNode **head, char *cmd, char **args, int arg_count) {
    if (arg_count < 1) {
        fprintf(stderr, "error: too few arguments provided\n");
        return NULL;
    }

    ListNode *new_node = malloc(sizeof(ListNode));
    if (!new_node) {
        perror("Memory allocation failed");
        return NULL;
    }

    new_node->command = strdup(cmd);
    new_node->arguments = malloc((arg_count + 1) * sizeof(char *));
    if (!new_node->command || !new_node->arguments) {
        perror("Memory allocation failed");
        if (new_node->arguments) free(new_node->arguments);
        free(new_node->command);
        free(new_node);
        return NULL;
    }

    for (int i = 0; i < arg_count; i++) {
        new_node->arguments[i] = strdup(args[i]);
        if (!new_node->arguments[i]) {
            for (int j = 0; j < i; j++) free(new_node->arguments[j]);
            free(new_node->arguments);
            free(new_node->command);
            free(new_node);
            return NULL;
        }
    }
    new_node->arguments[arg_count] = NULL;
    new_node->arguments_length = arg_count;

    new_node->file_contents = strdup("");
    if (!new_node->file_contents) {
        perror("Memory allocation failed");
        for (int i = 0; i < arg_count; i++) free(new_node->arguments[i]);
        free(new_node->arguments);
        free(new_node->command);
        free(new_node);
        return NULL;
    }

    new_node->id = get_next_available_node_id(*head);
    new_node->next = NULL;

    if (!*head) {
        *head = new_node;
    } else {
        ListNode *temp = *head;
        while (temp->next) temp = temp->next;
        temp->next = new_node;
    }

    return new_node;
}

// function to list nodes
void list_nodes(ListNode *head) {
    ListNode *current = head;
    while (current) {
        printf("List Node %d\n\tCommand: %s\n\tFile Contents:\n", current->id, current->command);
        if (current->file_contents && strlen(current->file_contents) > 0) {
            char *file_copy = strdup(current->file_contents);
            if (!file_copy) {
                perror("Memory allocation failed");
                return;
            }

            char *saveptr;
            char *line = strtok_r(file_copy, "\n", &saveptr);
            while (line) {
                printf("\t\t%s\n", line);
                line = strtok_r(NULL, "\n", &saveptr);
            }
            free(file_copy);
        }

        current = current->next;
    }
}

// function to open file
void open_file(ListNode *head, int id, const char *filename) {
    ListNode *current = head;

    while (current) {
        if (current->id == id) {
            FILE *file = fopen(filename, "r");
            if (!file) {
                fprintf(stderr, "error: file cannot be opened\n");
                return;
            }

            fseek(file, 0, SEEK_END);
            long file_size = ftell(file);
            rewind(file);

            char *new_contents = malloc(file_size + 1);
            if (!new_contents) {
                perror("Memory allocation failed");
                fclose(file);
                return;
            }

            fread(new_contents, 1, file_size, file);
            new_contents[file_size] = '\0';

            fclose(file);

            if (current->file_contents) {
                free(current->file_contents);
            }
            current->file_contents = new_contents;

            return;
        }
        current = current->next;
    }

    fprintf(stderr, "error: Id does not exist\n");
}

// add history function
void add_to_history(char **history, int *history_count, const char *command) {
    if (!command || strlen(command) == 0) return;

    if (*history_count == HISTORY_SIZE) {
        free(history[0]);
        for (int i = 1; i < HISTORY_SIZE; i++) {
            history[i - 1] = history[i];
        }
        (*history_count)--;
    }

    history[*history_count] = strdup(command);
    if (!history[*history_count]) {
        perror("Memory allocation failed");
        exit(1);
    }
    (*history_count)++;
}

void display_history(char **history, int history_count) {
    for (int i = 0; i < history_count; i++) {
        printf("%d: %s\n", i, history[i]);
    }
}

void clear_history(char **history, int *history_count) {
    for (int i = 0; i < *history_count; i++) {
        free(history[i]);
    }
    *history_count = 0;
}

int main() {
    char *history[HISTORY_SIZE];
    int history_count = 0;
    char input[MAX_INPUT];
    char **args;
    int arg_count;
    ListNode *head = NULL;

    while (1) {
        printf("262$");
        fflush(stdout);
        if (!fgets(input, sizeof(input), stdin)) {
            if (feof(stdin)) break;
            perror("Error reading input");
            continue;
        }

        size_t len = strlen(input);
        if (len > 0 && input[len - 1] == '\n') input[len - 1] = '\0';

        if (len == 0 || strlen(input) == 0) continue;


        args = malloc(sizeof(char *) * MAX_TOKENS);
        if (!args) {
            perror("Memory allocation failed");
            continue;
        }

        arg_count = 0;
        char *input_copy = strdup(input);
        if (!input_copy) {
            perror("Memory allocation failed");
            free(args);
            continue;
        }

        char *saveptr;
        char *token = strtok_r(input_copy, " ", &saveptr);
        while (token) {
            args[arg_count] = strdup(token);
            if (!args[arg_count]) {
                perror("Memory allocation failed");
                for (int i = 0; i < arg_count; i++) free(args[i]);
                free(args);
                free(input_copy);
                break;
            }
            arg_count++;
            token = strtok_r(NULL, " ", &saveptr);
        }
        args[arg_count] = NULL;
        free(input_copy);

        if (arg_count == 0) {
            free(args);
            continue;
        }


        if (arg_count > 0 && strcmp(args[0], "history") != 0) {
            add_to_history(history, &history_count, input);
        }

        // quit command
        if (arg_count > 0 && strcmp(args[0], "quit") == 0) {
            clear_history(history, &history_count);
            free_all_nodes(head);
            for (int i = 0; i < arg_count; i++) free(args[i]);
            free(args);
            break;
        }

        // cd command
        if (arg_count > 0 && strcmp(args[0], "cd") == 0) {
            handle_cd(args, arg_count);
            for (int i = 0; i < arg_count; i++) free(args[i]);
            free(args);
            continue;
        }

        // new command
        if (arg_count > 0 && strcmp(args[0], "new") == 0) {
            if (arg_count < 2) {
                fprintf(stderr, "error: too few arguments provided\n");
            } else {
                add_new_node(&head, args[1], &args[1], arg_count - 1);
            }
            for (int i = 0; i < arg_count; i++) free(args[i]);
            free(args);
            continue;
        }

        // list command
        if (arg_count > 0 && strcmp(args[0], "list") == 0) {
            list_nodes(head);
            for (int i = 0; i < arg_count; i++) free(args[i]);
            free(args);
            continue;
        }

        // open command
        if (arg_count > 0 && strcmp(args[0], "open") == 0) {
            if (arg_count != 3) {
                fprintf(stderr, "error: incorrect number of arguments\n");
            } else {
                int id = atoi(args[1]);
                open_file(head, id, args[2]);
            }
            for (int i = 0; i < arg_count; i++) free(args[i]);
            free(args);
            continue;
        }
        if (arg_count > 0 && strcmp(args[0], "execute") == 0) {
            if (arg_count != 2) {
                fprintf(stderr, "error: incorrect number of arguments\n");
            } else {
                int id = atoi(args[1]);
                ListNode *current = head;
                while (current && current->id != id) {
                    current = current->next;
                }
                if (!current) {
                    fprintf(stderr, "error: Id does not exist\n");
                } else {
                    int status = run_command(current);
                    int exit_status = (status >> 8) & 0xFF;
                    if (exit_status != 0) {
                        fprintf(stderr, "error: %s\n", strerror(exit_status));
                    }
                }
            }
            for (int i = 0; i < arg_count; i++) free(args[i]);
            free(args);
            continue;
        }

        // history command
        if (arg_count > 0 && strcmp(args[0], "history") == 0) {
            if (arg_count == 1) {
                display_history(history, history_count);
            } else if (arg_count == 2 && strcmp(args[1], "-c") == 0) {
                clear_history(history, &history_count);
            } else if (arg_count == 2) {
                int index = atoi(args[1]);
                if (index < 0 || index >= history_count) {
                    fprintf(stderr, "error: Index in history list does not exist\n");
                } else {
                    printf("%s\n", history[index]);
                    char *reexec = strdup(history[index]);
                    if (!reexec) {
                        perror("Memory allocation failed");
                    } else {
                        continue;
                    }
                }
            } else {
                fprintf(stderr, "error: Invalid usage of history command\n");
            }
            for (int i = 0; i < arg_count; i++) free(args[i]);
            free(args);
            continue;
        }


        for (int i = 0; i < arg_count; i++) free(args[i]);
        free(args);
    }
    clear_history(history, &history_count);
    free_all_nodes(head);
    return 0;
}