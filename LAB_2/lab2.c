#include <windows.h>
#include "stdio.h"

typedef struct {
    double re;
    double im;
} Complex;


Complex Addition (Complex c1, Complex c2) {
    Complex result;
    result.im = c1.im + c2.im;
    result.re = c1.re + c2.re;
    return result;
}

Complex Multiple (Complex c1, Complex c2) {
    Complex result;
    result.re = ((c1.re * c2.re) - (c1.im * c2.im));
    result.im = ((c1.re * c2.im) + (c1.im * c2.re));
    return result;
}

double timer() {
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000 / (double)f.QuadPart;
}

typedef struct {
    Complex* A;
    Complex* B;
    Complex* result;
    int n;
    long* next_row;
} ThreadArgs;

void Multiple_seq(int n, Complex (*A)[n], Complex (*B)[n], Complex (*result)[n]) {
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            Complex sum = {0.0, 0.0};

            for (int k = 0; k < n; k++) {
                sum = Addition(sum, Multiple(A[i][k], B[k][j]));
            }

            result[i][j] = sum;
        }
    }
}

DWORD WINAPI Multiple_parallel(LPVOID params) {
    ThreadArgs* args = params;
    int n = args->n;
    Complex (*A)[n] = (Complex (*)[n])args->A;
    Complex (*B)[n] = (Complex (*)[n])args->B;
    Complex(*result)[n] = (Complex (*)[n])args->result;

    while(1) {
        int i = InterlockedIncrement(args->next_row) - 1;

        if (i >= n) {
            break;
        }
        
        for (int j = 0; j < n; j++) {
            Complex sum = {0.0, 0.0};

            for (int k = 0; k < n; k++) {
                sum = Addition(sum, Multiple(A[i][k], B[k][j]));
            }

            result[i][j] = sum;
        }
        
    }

    return 0;
} 

double Create_threads(int n, Complex (*A)[n], Complex (*B)[n], Complex (*result)[n], int max_threads) {

    long next_row = 0;

    ThreadArgs args = {
        .A = (Complex*)A,
        .B = (Complex*)B,
        .result = (Complex*)result, 
        .n = n,
        .next_row = &next_row
    };

    HANDLE* threads = malloc(sizeof(HANDLE) * max_threads);

    if (!threads) {
        return -1;
    }

    for (int i = 0; i < max_threads; i++) {
        threads[i] = CreateThread(NULL, 0, Multiple_parallel, &args, CREATE_SUSPENDED, NULL);
    }

    printf("Threads(%d) created! Press Enter to start...\n", max_threads);
    getchar();

    printf("Calculating parallel... Please wait...\n");
    double start_time = timer();

    for (int i = 0; i < max_threads; i++) {
        ResumeThread(threads[i]);
    }

    for (int i = 0; i < max_threads; i++) {
        WaitForSingleObject(threads[i], INFINITE);
    }
    
    double end_time = timer();

    for (int i = 0; i < max_threads; i++) {
        CloseHandle(threads[i]);
    }

    free(threads);
    return end_time - start_time;
}

int load_matrices (const char* filename, Complex** A_out, Complex** B_out, int* n_out) {
    FILE* file = fopen(filename, "r");

    if (!file) {
        printf("Cannot open the file! Exiting...\n");
        return -1;
    }

    int n = 0;
    if (fscanf(file, "%d", &n) != 1 || n <= 0) {
        printf("Error reading matrices! Exiting...\n");
        fclose(file);
        return -1;
    }

    unsigned long long matrix_size = (unsigned long long)n * (unsigned long long)n;
    Complex* A = malloc(sizeof(Complex) * matrix_size);
    Complex* B = malloc(sizeof(Complex) * matrix_size);

    if (!A || !B) {
        printf("Error memory allocation for matrix! Exiting...\n");
        free(A);
        free(B);
        fclose(file);
        return -1;
    }

    for (int i = 0; i < matrix_size; i++) {
        if (fscanf(file, "%lf %lf", &A[i].re, &A[i].im) != 2) {
            printf("Error parsing matrix A! Exiting...\n");
            free(A);
            free(B);
            fclose(file);
            return -1;
        }
    }

    for (int i = 0; i < matrix_size; i++) {
        if (fscanf(file, "%lf %lf", &B[i].re, &B[i].im) != 2) {
            printf("Error parsing matrix B! Exiting...\n");
            free(A);
            free(B);
            fclose(file);
            return -1;
        }
    }

    fclose(file);
    *A_out = A;
    *B_out = B;
    *n_out = n;
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 3) {
        printf("Usage: filename max_threads\n");
        return 1;
    }

    char* filename = argv[1];
    int max_threads = atoi(argv[2]);
    int n = 0;
    Complex* A = NULL;
    Complex* B = NULL;

    if (load_matrices(filename, &A, &B, &n) != 0) {
        printf("Error! Exiting...\n");
        return 1;
    }

    unsigned long long matrix_size = (unsigned long long)n * (unsigned long long)n;
    Complex* result_seq = malloc(sizeof(Complex) * matrix_size); //послед
    Complex* result_par = malloc(sizeof(Complex) * matrix_size); //параллел

    if (!result_seq || !result_par) {
        printf("Error memory allocation for result matrices!\n");
        free(A);
        free(B);
        free(result_seq);
        free(result_par);
        return 1;
    }

    printf("Calculating sequentially... Please wait...\n");
    double t1 = timer();
    Multiple_seq(n, (Complex (*)[n])A, (Complex (*)[n])B, (Complex (*)[n])result_seq);
    double seq_time = timer() - t1;
    printf("Sequential calculation complete in %lf ms\n\n\n", seq_time);


    double par_time = Create_threads(n, (Complex (*)[n])A, (Complex (*)[n])B, (Complex (*)[n])result_par, max_threads);

    if (par_time < 0) {
        free(A);
        free(B);
        free(result_seq);
        free(result_par);
        return 1;
    }

    printf("Parallel calculation complete in %lf ms\n\n\n", par_time);

    double speedup = seq_time / par_time;
    double efficiency = speedup / max_threads;

    printf("Speedup (S = T_seq/T_par): %.3f\n", speedup);
    printf("Efficiency (E = S/p):      %.3f\n", efficiency);

    free(A);
    free(B);
    free(result_seq);
    free(result_par);
    return 0;
}