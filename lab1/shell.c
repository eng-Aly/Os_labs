#include <sys/types.h>
#include <sys/wait.h>
#include <limits.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <errno.h>
#include <fcntl.h>



//UI macros
#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_RESET   "\x1b[0m"
#define ANSI_COLOR_GREEN    "\x1b[32m"

#define GREEN        2
#define RED          1

/*--------------------------------------interface functions----------------------------------------------------------*/
char* read_input();
char ** parse_input(char* str);
unsigned char input_is_exit();
/*-------------------------------------------------------------------------------------------------------------------*/

/*---------------------------------------shell functions------------------------------------------------------------*/

//UI functions
void update_path();
void print_colors(const char* print_str , unsigned char color_code);
void print_red(const char* print_str);
void print_green(const char* print_str);
//built in functions
void _cd();
void _echo();
void _export();
void _execute_builtin();
void child_handler(int sig);
unsigned char is_command_not_builtin();


//outer functions
void execute_command();
/*-------------------------------------------------------------------------------------------------------------------*/

char *input=NULL;
char **args=NULL;
char _path[50];
pid_t pid;

unsigned char log_fg=-1;

int main(void){
    signal(SIGCHLD, child_handler); 
    log_fg = open("log.txt", O_CREAT | O_APPEND | O_WRONLY, 0644);   
    do{
    update_path();
    input =read_input();
    if (input[0]=='\0'){
        free(input);
        continue;
    }
    if(input == NULL){
        free(input);
        continue;
    }
    if(input_is_exit()){
       break; 
    }    
    args = parse_input(input);
    if(!is_command_not_builtin()){
        _execute_builtin();
    }
    else{
        execute_command();
    }
    free(args);
    free(input);
    }
    while (1);
    print_green("exiting the shell\n");
    exit(EXIT_SUCCESS);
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
    int i = 0;
    int len = strlen(input);

    while (i < len) {
        // Skip leading spaces
        while (i < len && input[i] == ' ') i++;
        if (i >= len) break;

        char *start = input + i;
        int arg_len = 0;

        if (input[i] == '"' || input[i] == '\'') {
            // Quoted argument
            char quote = input[i++];
            start = input + i;
            while (i < len && input[i] != quote) i++;
            arg_len = input + i - start;
            if (i < len) i++; // skip closing quote
        } else {
            // Unquoted argument
            while (i < len && input[i] != ' ') i++;
            arg_len = input + i - start;
        }

        // Allocate memory and copy the argument
        char *arg = malloc(arg_len + 1);
        if (!arg) {
            perror("malloc failed");
            for (int j = 0; j < count; j++) free(args[j]);
            free(args);
            return NULL;
        }
        strncpy(arg, start, arg_len);
        arg[arg_len] = '\0';

        // Append to args array
        char **new_args = realloc(args, (count + 2) * sizeof(char *));
        if (!new_args) {
            perror("realloc failed");
            free(arg);
            for (int j = 0; j < count; j++) free(args[j]);
            free(args);
            return NULL;
        }
        args = new_args;
        args[count++] = arg;
    }

    if (args) args[count] = NULL;
    return args;
}
unsigned char input_is_exit(){
    int flag=1;
    char* exit_command="exit";
    unsigned char i=0;
    while(exit_command[i]!='\0'){
        if(input[i]!=exit_command[i]){
            flag=0;
            break;
        }
        i++;
    }
    if(input[i]!='\0') flag=0;
    return flag;
}


unsigned char is_command_not_builtin(){
    return  (strcmp(args[0],"cd") != 0 && strcmp(args[0],"export") != 0 && strcmp(args[0],"echo") !=0 ); 
}

void execute_command(){

    unsigned char is_background = 0;
    int i = 0;


    while(args[i] != NULL) {
        if(args[i][0] == '$'){
            char *env_value = getenv(args[i] + 1);
        
            if(env_value){
                char *token = strtok(env_value, " ");
                args[i] = token;
            
                int insert_pos = i + 1;
            
                while((token = strtok(NULL, " ")) != NULL){
                    args = realloc(args, (insert_pos + 2) * sizeof(char*));
                    args[insert_pos++] = token;
                }
                args[insert_pos] = NULL;
            }
            else{
                args[i] = "";
            }
        }
        i++;
    }
    if(i > 0 && strcmp(args[i-1], "&") == 0){
        is_background = 1;
        args[i-1] = NULL;
    }
    pid = fork();

    if(pid == -1){
        perror("fork failed");
        exit(EXIT_FAILURE);
    }
    else if(pid == 0){
        signal(SIGINT,SIG_DFL);
        if(execvp(args[0], args) == -1){
            printf("%s: unknown command\n", input);
            _exit(EXIT_FAILURE);
        }
    }

    else{
        if(!is_background){
            if(waitpid(pid,NULL,0)==-1){
                if(errno != ECHILD) perror("waitpid error");
            }
        }
        else{
            printf("%d\n",pid);
        }
    }
}
void child_handler(int sig) {
    int saved_errno = errno;           // preserve errno
    pid_t child;
    int status;

    // Buffer for log line: "Child process 1234 terminated\n"
    // We build it manually (no sprintf), then write()
    while ((child = waitpid(-1, &status, WNOHANG)) > 0) {
        if (log_fg != -1) {
            char buf[64];
            const char pre[] = "Child process ";
            const char post[] = " terminated\n";
            size_t pos = 0;

            // copy prefix
            memcpy(buf + pos, pre, sizeof(pre)-1);
            pos += sizeof(pre)-1;

            // convert pid to decimal ascii (manual, async-safe)
            pid_t tmp = child;
            char num[32];
            int n = 0;
            if (tmp == 0) {
                num[n++] = '0';
            } else {
                // build in reverse
                pid_t t = tmp;
                while (t > 0 && n < (int)sizeof(num)-1) {
                    num[n++] = '0' + (t % 10);
                    t /= 10;
                }
                // reverse digits
                for (int i = 0; i < n/2; ++i) {
                    char c = num[i];
                    num[i] = num[n-1-i];
                    num[n-1-i] = c;
                }
            }
            // copy number
            memcpy(buf + pos, num, n);
            pos += n;

            // suffix
            memcpy(buf + pos, post, sizeof(post)-1);
            pos += sizeof(post)-1;

            // write to file descriptor (async-signal-safe)
            ssize_t w = write(log_fg, buf, pos);
            (void)w; // ignore write errors inside handler
        }
    }

    errno = saved_errno; // restore errno
}

void _execute_builtin(){

    if (strcmp(args[0], "cd") == 0) {
        //printf("performing cd");
        _cd();
    }
    else if (strcmp(args[0], "echo") == 0) {
        _echo();
    }
    else if (strcmp(args[0], "export") == 0) {
        _export();
    }

}

void _cd(){
    const char* target = args[1];
    if(target==NULL){  
        target=getenv("HOME");
    }
    if(target[0]=='$'){
        target=getenv(target+1);
    }      
    chdir(target); 
}

void _echo(){
    if(args[1]==NULL) return;
    if(args[1][0]=='$'){
      char* value=getenv(args[1]+1);
      printf("%s\n",value);  
    }
    else{
        printf("%s\n",args[1]);
    }
}

void _export() {
    if (!args[1]) return;

    char *eq = strchr(args[1], '=');
    if (!eq) {
        fprintf(stderr, "export: invalid format, use VAR=VALUE\n");
        return;
    }

    *eq = '\0'; // split variable and first value
    char *var = args[1];
    char *val = eq + 1;

    // join all remaining args to the value
    for (int i = 2; args[i] != NULL; i++) {
        size_t len = strlen(val) + strlen(args[i]) + 2;
        char *new_val = malloc(len);
        if (!new_val) return;
        snprintf(new_val, len, "%s %s", val, args[i]);
        val = new_val; // now val points to the joined string
    }

    // remove surrounding quotes if present
    size_t len = strlen(val);
    if ((val[0] == '"' && val[len - 1] == '"') || (val[0] == '\'' && val[len - 1] == '\'')) {
        val[len - 1] = '\0';
        val++;
    }

    if (setenv(var, val, 1) != 0) {
        perror("export failed");
    }
}


void update_path(){

     if (getcwd(_path, sizeof(_path)) != NULL) {
        print_red(_path);
    } else {
        perror("getcwd error");
    }
}

void print_colors(const char* print_str , unsigned char color_code){

    switch (color_code)
    {
    case RED:
        /* code */
        printf(ANSI_COLOR_RED "%s:" ANSI_COLOR_RESET  " " ,print_str );
        break;
    case GREEN:
        printf(ANSI_COLOR_GREEN "%s:" ANSI_COLOR_RESET  " " ,print_str);
        break;
    default:
        break;
    }
     
}


void print_red(const char* print_str){
    print_colors(print_str,RED);
}

void print_green(const char* print_str){
    print_colors(print_str,GREEN);
}


