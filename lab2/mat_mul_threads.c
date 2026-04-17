#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdbool.h>
#include<pthread.h>
#include <sys/time.h>


int** mata;
int** matb;
int* sizeA;
int* sizeB;

int **result_per_mat;
int **result_per_row;
int **result_per_element;



typedef struct {
    int row_index;
    int col_index;
    int **A;
    int **B;
    int **C;
    int colsA;
} thread_element_args;


typedef struct {
    int row_index;
    int **A;
    int **B;
    int **C;
    int colsA;
    int colsB;
} thread_row_args;



FILE* open_file(const char* file_name);
char* read_file(FILE* file_pointer);

int* get_mat_size(char *input);
int** allocate_matrix(int rows, int cols);
void read_matrix(const char* text, int ***M, int rows, int cols);

void parse_matA(const char* file_name_a);
void parse_matB(const char* file_name_b);

void print_matrix(int **M, int rows, int cols, const char *name);
void write_mat_file(int **M, int rows, int cols, const char *filename);

int element_product(int * row , int* col , int length);
int* row_product(int *rowA, int **B, int colsA, int colsB);
int** matrix_mul(int **A, int **B, int rowsA, int colsA, int colsB);


void* thread_row_multiply(void *args);
void* thread_element_multiply(void *args);


// --- Main function ---
int main(int argc, char *argv[]) {
    char fileA[256] = "a.txt";
    char fileB[256] = "b.txt";
    char out_mat[256] = "c_per_matrix.txt";
    char out_row[256] = "c_per_row.txt";
    char out_elem[256] = "c_per_element.txt";
    struct timeval start, stop;

    if (argc == 4) {
        snprintf(fileA, sizeof(fileA), "%s.txt", argv[1]);
        snprintf(fileB, sizeof(fileB), "%s.txt", argv[2]);
        snprintf(out_mat, sizeof(out_mat), "%s_per_matrix.txt", argv[3]);
        snprintf(out_row, sizeof(out_row), "%s_per_row.txt", argv[3]);
        snprintf(out_elem, sizeof(out_elem), "%s_per_element.txt", argv[3]);
    } else if (argc != 1) {
        printf("Usage: %s [matrixA matrixB outputPrefix]\n", argv[0]);
        return 1;
    }

    parse_matA(fileA);
    parse_matB(fileB);

    if (!mata || !matb) {
        printf("Error loading matrices\n");
        return 1;
    }

    printf("Matrices loaded successfully.\n\n");

    print_matrix(mata, sizeA[0], sizeA[1], "Matrix A");
    print_matrix(matb, sizeB[0], sizeB[1], "Matrix B");

    if (sizeA[1] != sizeB[0]) {
        fprintf(stderr, "Matrix dimensions incompatible for multiplication\n");
        return 1;
    }

    int **result_per_mat = allocate_matrix(sizeA[0], sizeB[1]);
    int **result_per_row = allocate_matrix(sizeA[0], sizeB[1]);
    int **result_per_element = allocate_matrix(sizeA[0], sizeB[1]);

    gettimeofday(&start, NULL);
    result_per_mat = matrix_mul(mata, matb, sizeA[0], sizeA[1], sizeB[1]);
    gettimeofday(&stop, NULL);
    double elapsed = (stop.tv_sec - start.tv_sec) + (stop.tv_usec - start.tv_usec) / 1000000.0;
    printf("Time taken using single thread: %.6f seconds\n", elapsed);

    print_matrix(result_per_mat, sizeA[0], sizeB[1], "Matrix C (single thread)");
    write_mat_file(result_per_mat, sizeA[0], sizeB[1], out_mat);

    pthread_t threads_row[sizeA[0]];

    gettimeofday(&start, NULL);
    for (int i = 0; i < sizeA[0]; i++) {
        thread_row_args *args = malloc(sizeof(thread_row_args));
        args->row_index = i;
        args->A = mata;
        args->B = matb;
        args->C = result_per_row;
        args->colsA = sizeA[1];
        args->colsB = sizeB[1];
        pthread_create(&threads_row[i], NULL, thread_row_multiply, args);
    }

    for (int i = 0; i < sizeA[0]; i++)
        pthread_join(threads_row[i], NULL);

    gettimeofday(&stop, NULL);
    elapsed = (stop.tv_sec - start.tv_sec) + (stop.tv_usec - start.tv_usec) / 1000000.0;
    printf("Time taken using one thread per row: %.6f seconds\n", elapsed);

    print_matrix(result_per_row, sizeA[0], sizeB[1], "Matrix C (row threads)");
    write_mat_file(result_per_row, sizeA[0], sizeB[1], out_row);

    pthread_t threads_element[sizeA[0] * sizeB[1]];
    gettimeofday(&start, NULL);

    int t = 0;
    for (int i = 0; i < sizeA[0]; i++) {
        for (int j = 0; j < sizeB[1]; j++) {
            thread_element_args *args = malloc(sizeof(thread_element_args));
            args->row_index = i;
            args->col_index = j;
            args->A = mata;
            args->B = matb;
            args->C = result_per_element;
            args->colsA = sizeA[1];
            pthread_create(&threads_element[t++], NULL, thread_element_multiply, args);
        }
    }

    for (int i = 0; i < sizeA[0] * sizeB[1]; i++)
        pthread_join(threads_element[i], NULL);

    gettimeofday(&stop, NULL);
    elapsed = (stop.tv_sec - start.tv_sec) + (stop.tv_usec - start.tv_usec) / 1000000.0;
    printf("Time taken using one thread per element: %.6f seconds\n", elapsed);

    print_matrix(result_per_element, sizeA[0], sizeB[1], "Matrix C (element threads)");
    write_mat_file(result_per_element, sizeA[0], sizeB[1], out_elem);

    for (int i = 0; i < sizeA[0]; i++) free(mata[i]);
    for (int i = 0; i < sizeB[0]; i++) free(matb[i]);
    for (int i = 0; i < sizeA[0]; i++) free(result_per_mat[i]);
    for (int i = 0; i < sizeA[0]; i++) free(result_per_row[i]);
    for (int i = 0; i < sizeA[0]; i++) free(result_per_element[i]);

    free(mata);
    free(matb);
    free(result_per_mat);
    free(result_per_row);
    free(result_per_element);
    free(sizeA);
    free(sizeB);

    return 0;
}

FILE* open_file(const char* file_name){
       FILE* file_pointer=fopen(file_name,"r");
       if(file_pointer==NULL){
        fprintf(stderr,"could not find file in open_file func");
        return NULL;
       }
       return file_pointer;
}

char* read_file(FILE* file_pointer){
    char character;
    char* text = NULL;
    size_t text_len = 0;
    size_t i = 0;

    while ((character = fgetc(file_pointer)) != EOF) {
        if (i + 1 >= text_len) {
            size_t new_size = (text_len == 0) ? 128 : text_len * 2;
            char* new_text = realloc(text, new_size);
            if (!new_text) {
                perror("realloc failed in read_file");
                free(text);
                return NULL;
            }
            text = new_text;
            text_len = new_size;
        }
        text[i++] = character;
    }

    if (text)
        text[i] = '\0';

    return text;
}
int* get_mat_size(char *input) {
    int *mat_size = malloc(2 * sizeof(int));
    if (!mat_size) return NULL;

    int r = -1, c = -1;

    // Make lowercase copy of input
    char tmp[128];
    int j = 0;
    for (int i = 0; input[i] && j < 127; i++) {
        tmp[j++] = tolower((unsigned char)input[i]);
    }
    tmp[j] = '\0';

    // Search for "row" and "col" and extract numbers
    if (sscanf(tmp, "%*[^0-9]%d %*[^0-9]%d", &r, &c) != 2) {
        fprintf(stderr, "Failed to parse matrix size in get_mat_size func\n");
        free(mat_size);
        return NULL;
    }

    mat_size[0] = r;
    mat_size[1] = c;

    return mat_size;
}

int** allocate_matrix(int rows, int cols) {
    int **m = (int**)malloc(rows * sizeof(int*));
    for (int i = 0; i < rows; i++)
        m[i] = (int*)malloc(cols * sizeof(int));
    return m;
}


void read_matrix(const char* text, int ***M, int rows, int cols) {
    *M = allocate_matrix(rows, cols);

    const char *ptr = text;

    // Skip header line
    while (*ptr && *ptr != '\n') ptr++;
    if (*ptr == '\n') ptr++;

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            int n;  // number of characters read
            if (sscanf(ptr, "%d%n", &(*M)[i][j], &n) != 1) {
                fprintf(stderr, "Error reading matrix at row %d col %d\n", i, j);
                return;
            }
            ptr += n;  // advance pointer by number of characters read

            // Skip any whitespace
            while (*ptr && isspace(*ptr)) ptr++;
        }
    }
}


void parse_matA(const char* file_name_a){
    FILE* f = open_file(file_name_a);
    if (!f) return;

    char* file_txt = read_file(f);
    fclose(f);

    if (!file_txt) return;

    sizeA = get_mat_size(file_txt);
    if (!sizeA) {
        free(file_txt);
        return;
    }

    read_matrix(file_txt, &mata, sizeA[0], sizeA[1]);


    free(file_txt);
}
void parse_matB(const char* file_name_b){
    FILE* f = open_file(file_name_b);
    if (!f) return;

    char* file_txt = read_file(f);
    fclose(f);

    if (!file_txt) return;

    sizeB = get_mat_size(file_txt);
    if (!sizeB) {
        free(file_txt);
        return;
    }

    read_matrix(file_txt, &matb, sizeB[0], sizeB[1]);

    free(file_txt);
}


void print_matrix(int **M, int rows, int cols, const char *name) {
    printf("%s (row=%d col=%d):\n", name, rows, cols);

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            printf("%d ", M[i][j]);
        }
        printf("\n");
    }
    printf("\n");
}


int element_product(int * row , int* col , int length){
    int element=0;
    for (size_t i = 0; i < length; i++)
    {
        element+=row[i]*col[i];
    }
    return element;
}


int* row_product(int *rowA, int **B, int colsA, int colsB) {
    if (!rowA || !B || colsA <= 0 || colsB <= 0) return NULL;

    int *col = malloc(colsA * sizeof(int));
    if (!col) return NULL;

    int *row_out = malloc(colsB * sizeof(int));
    if (!row_out) {
        free(col);
        return NULL;
    }

    for (int j = 0; j < colsB; j++) {
        // extract column j of B
        for (int k = 0; k < colsA; k++)
            col[k] = B[k][j];

        // compute dot product of rowA and column j
        row_out[j] = element_product(rowA, col, colsA);
    }

    free(col);
    return row_out;
}

int** matrix_mul(int **A, int **B, int rowsA, int colsA, int colsB) {
    int **C = allocate_matrix(rowsA, colsB);

    for (int i = 0; i < rowsA; i++) {
        int *rowC = row_product(A[i], B, colsA, colsB);
        for (int j = 0; j < colsB; j++)
            C[i][j] = rowC[j];
        free(rowC);
    }

    return C;
}


void write_mat_file(int **M, int rows, int cols, const char *filename) {
    FILE *f = fopen(filename, "w");
    if (!f) {
        perror("Failed to open output file");
        return;
    }

    fprintf(f, "row=%d col=%d\n", rows, cols);
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++)
            fprintf(f, "%d ", M[i][j]);
        fprintf(f, "\n");
    }

    fclose(f);
}



void* thread_element_multiply(void *args) {
    thread_element_args *targs = (thread_element_args*) args;

    int *col = malloc(targs->colsA * sizeof(int));
    for (int k = 0; k < targs->colsA; k++)
        col[k] = targs->B[k][targs->col_index];

    targs->C[targs->row_index][targs->col_index] =
        element_product(targs->A[targs->row_index], col, targs->colsA);

    free(col);
    free(targs);
    return NULL;
}
void* thread_row_multiply(void *args) {
    thread_row_args *targs = (thread_row_args*) args;
    int *row = row_product(targs->A[targs->row_index], targs->B,
                           targs->colsA, targs->colsB);
    for (int j = 0; j < targs->colsB; j++)
        targs->C[targs->row_index][j] = row[j];

    free(row);
    free(targs); // free the args struct
    return NULL;
}

