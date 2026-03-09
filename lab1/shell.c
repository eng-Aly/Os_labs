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


    while(args[i] != NULL) i++;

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

void child_handler(int sig)
{
    int status;
    pid_t child_pid;

    FILE *log_file = fopen("log.txt", "a");

    /* Handle all terminated children */
    while ((child_pid = waitpid(-1, &status, WNOHANG)) > 0)
    {
        if (log_file)
        {
            fprintf(log_file, "Child process %d terminated\n", child_pid);
        }
    }

    if (log_file)
        fclose(log_file);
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
    //if(target=NULL) printf("there is no home");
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

void _export(){
    if (args[1] == NULL) return;
    char* variable = strtok(args[1],"=");
    char* value    = strtok(NULL,"=");
    if(variable==NULL || value==NULL) return;
    if(setenv(variable,value,1)!=0){
        perror("failed");        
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


