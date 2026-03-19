#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdbool.h>



int** mata;
int** matb;
int* sizeA;
int* sizeB;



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




// --- Main function ---
int main(int argc, char *argv[]) {
    const char *fileA = "a.txt";
    const char *fileB = "b.txt";

    if (argc == 3) {
        fileA = argv[1];
        fileB = argv[2];
    } else if (argc != 1) {
        printf("Usage: %s [matrixA.txt matrixB.txt]\n", argv[0]);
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

    // Check dimensions
    if (sizeA[1] != sizeB[0]) {
        fprintf(stderr, "Matrix dimensions incompatible for multiplication\n");
        return 1;
    }

    // Multiply matrices
    int **result = matrix_mul(mata, matb, sizeA[0], sizeA[1], sizeB[1]);

    // Print and save result
    print_matrix(result, sizeA[0], sizeB[1], "Matrix C");
    write_mat_file(result, sizeA[0], sizeB[1], "output_matrix.txt");

    // Free all allocated memory
    for (int i = 0; i < sizeA[0]; i++) free(mata[i]);
    for (int i = 0; i < sizeB[0]; i++) free(matb[i]);
    for (int i = 0; i < sizeA[0]; i++) free(result[i]);

    free(mata);
    free(matb);
    free(result);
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