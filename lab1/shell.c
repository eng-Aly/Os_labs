#include <sys/types.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>



char* read_input();

char ** parse_input(char* str);

int main(void){
    char *input =read_input();
    char **args = parse_input(input);
    printf("Parsed arguments:\n");

    for (int i = 0; args[i] != NULL; i++) {
        printf("arg[%d] = %s\n", i, args[i]);
    }
    free(args);
    free(input);
    return 1;
}


char* read_input() {
    char *buffer = NULL;
    size_t buffer_size = 0;
    size_t content_len = 0;

    int c;

    while ((c = getchar()) != EOF) {

        if (content_len + 1 >= buffer_size) {
            buffer_size = (buffer_size == 0) ? 128 : buffer_size * 2;
            char *new_buffer = realloc(buffer, buffer_size);

            if (new_buffer == NULL) {
                perror("realloc failed");
                free(buffer);
                return NULL;
            }

            buffer = new_buffer;
        }

        if (c == '\n')
            break;

        buffer[content_len++] = (char)c;
    }

    if (buffer == NULL)
        return NULL;

    buffer[content_len] = '\0';

    return buffer;
}

char **parse_input(char *input) {
    char **args = NULL;
    int count = 0;

    char *token = strtok(input, " ");

    while (token != NULL) {

        char **new_args = realloc(args, (count + 2) * sizeof(char *));
        if (new_args == NULL) {
            perror("realloc failed");
            free(args);
            return NULL;
        }

        args = new_args;
        args[count] = token;
        count++;

        token = strtok(NULL, " ");
    }

    if (args != NULL){
        args[count] = NULL; 
    }    
    return args;
}