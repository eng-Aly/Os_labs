#include <sys/types.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>




char* read_input();


int main(void){

    char* input = read_input();
    printf("%s\n",input);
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