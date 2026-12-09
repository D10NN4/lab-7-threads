#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

int MAX;

int **matA; 
int **matB; 

int **matSumResult;
int **matDiffResult; 
int **matProductResult;

//Structure to pass arguments to thread
typedef struct {
  int thread_id;
  int total_threads;
} thread_arg_t;

void fillMatrix(int **matrix) {
    for(int i = 0; i<MAX; i++) {
        for(int j = 0; j<MAX; j++) {
            matrix[i][j] = rand()%10+1;
        }
    }
}

void printMatrix(int **matrix) {
    for(int i = 0; i<MAX; i++) {
        for(int j = 0; j<MAX; j++) {
            printf("%5d", matrix[i][j]);
        }
        printf("\n");
    }
    printf("\n");
}

// Fetches the appropriate coordinates from the argument, and sets
// the cell of matSumResult at the coordinates to the sum of the
// values at the coordinates of matA and matB.
void* computeSum(void* args) { // pass in the number of the ith thread
    thread_arg_t *t_args = (thread_arg_t*) args;
    int thread_id = t_args->thread_id;
    int total_threads = t_args->total_threads;
    
    int total_cells = MAX * MAX;
    int cells_per_thread = total_cells / total_threads;
    int start = thread_id * cells_per_thread;
    int end = (thread_id == total_threads - 1) ? total_cells : start + cells_per_thread;

    for (int k = start; k < end; k++) {
        int i = k / MAX;
        int j = k % MAX;
        matSumResult[i][j] = matA[i][j] + matB[i][j];
    }

    free(args);
    return NULL;
}

// Fetches the appropriate coordinates from the argument, and sets
// the cell of matSumResult at the coordinates to the difference of the
// values at the coordinates of matA and matB.
void* computeDiff(void* args) { // pass in the number of the ith thread
    thread_arg_t *t_args = (thread_arg_t *)args;
    int thread_id = t_args->thread_id;
    int total_threads = t_args->total_threads;

    int rows_per_thread = MAX / total_threads;
    int start_row = thread_id * rows_per_thread;
    int end_row = (thread_id == total_threads - 1) ? MAX : start_row + rows_per_thread;

    for (int i = start_row; i < end_row; i++) {
        for (int j = 0; j < MAX; j++) {
            matDiffResult[i][j] = matA[i][j] - matB[i][j];
        }
    }
    free(t_args);
    return NULL;
}

// Fetches the appropriate coordinates from the argument, and sets
// the cell of matSumResult at the coordinates to the inner product
// of matA and matB.
void* computeProduct(void* args) { // pass in the number of the ith thread
    thread_arg_t *t_args = (thread_arg_t *)args;
    int thread_id = t_args->thread_id;
    int total_threads = t_args->total_threads;

    int rows_per_thread = MAX / total_threads;
    int start_row = thread_id * rows_per_thread;
    int end_row = (thread_id == total_threads - 1) ? MAX : start_row + rows_per_thread;

    for (int i = start_row; i < end_row; i++) {
        for (int j = 0; j < MAX; j++) {
            int sum = 0;
            for (int k = 0; k < MAX; k++) {
                sum += matA[i][k] * matB[k][j];
            }
            matProductResult[i][j] = sum;
        }
    }
    free(t_args);
    return NULL;
}

// Helper function to dynamically allocate a 2D MAX x MAX matrix
int** allocateMatrix() {
    int **matrix = (int **)malloc(MAX * sizeof(int *));
    for (int i = 0; i < MAX; i++) {
        matrix[i] = (int *)malloc(MAX * sizeof(int));
    }
    return matrix;
}

// Helper function to free a 2D MAX x MAX matrix
void freeMatrix(int **matrix) {
    for (int i = 0; i < MAX; i++) {
        free(matrix[i]);
    }
    free(matrix);
}

// Spawn a thread to fill each cell in each result matrix.
// How many threads will you spawn?
int main(int argc, char *argv[]) {
    srand(time(0));  // Do Not Remove. Just ignore and continue below.
    
    // 0. Get the matrix size from the command line and assign it to MAX
    if (argc > 1) {
        MAX = atoi(argv[1]);
    } else {
        MAX = 20;
    }

    int num_threads = 10;
    
    // 1. Fill the matrices (matA and matB) with random values.
    matA = allocateMatrix();
    matB = allocateMatrix();
    matSumResult = allocateMatrix();
    matDiffResult = allocateMatrix();
    matProductResult = allocateMatrix();

    fillMatrix(matA);
    fillMatrix(matB);
    
    // 2. Print the initial matrices.
    printf("Matrix A:\n");
    printMatrix(matA);
    printf("Matrix B:\n");
    printMatrix(matB);
    
    // 3. Create pthread_t objects for our threads.
    pthread_t threads[num_threads];
    
    // 4. Create a thread for each cell of each matrix operation.
    // 
    // You'll need to pass in the coordinates of the cell you want the thread
    // to compute.
    // 
    // One way to do this is to malloc memory for the thread number i, populate the coordinates
    // into that space, and pass that address to the thread. The thread will use that number to calcuate 
    // its portion of the matrix. The thread will then have to free that space when it's done with what's in that memory.
    for (int i = 0; i < num_threads; i++) {
        thread_arg_t *args = (thread_arg_t *)malloc(sizeof(thread_arg_t));
        args->thread_id = i;
        args->total_threads = num_threads;
        pthread_create(&threads[i], NULL, computeSum, (void *)args);
    }
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }

    // --- Parallel Subtraction ---
    for (int i = 0; i < num_threads; i++) {
        thread_arg_t *args = (thread_arg_t *)malloc(sizeof(thread_arg_t));
        args->thread_id = i;
        args->total_threads = num_threads;
        pthread_create(&threads[i], NULL, computeDiff, (void *)args);
    }
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }

    // --- Parallel Dot Product ---
    for (int i = 0; i < num_threads; i++) {
        thread_arg_t *args = (thread_arg_t *)malloc(sizeof(thread_arg_t));
        args->thread_id = i;
        args->total_threads = num_threads;
        pthread_create(&threads[i], NULL, computeProduct, (void *)args);
    }
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }
    
    // 5. Wait for all threads to finish.
    
    // 6. Print the results.
    printf("Results:\n");
    printf("Sum:\n");
    printMatrix(matSumResult);
    printf("Difference:\n");
    printMatrix(matDiffResult);
    printf("Product:\n");
    printMatrix(matProductResult);

    // 7. Clean up allocated memory
    freeMatrix(matA);
    freeMatrix(matB);
    freeMatrix(matSumResult);
    freeMatrix(matDiffResult);
    freeMatrix(matProductResult);

    return 0;
  
}