/*Polynomial Multiplication using pthread.h 
 Serial(naive) + Parallel algorithms
 -we follow the Foster way with partitioning, communication, aggregation, mapping steps each time*/
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <string.h>
#include <sys/time.h>

//global variables that are accesible by all threads
long thread_count; //number of threads
int n; //degree of polynomials 
int deg; //2*n =  degree of result polynomial
int *A = NULL; //first polynomial
int *B = NULL; //second polynomial
int *C_serial = NULL; //result polynomial for serial algorithm
int *C_parallel = NULL; //result polynomial for parallel algorithm

//pthread_t *thread_handles; 

//function prototypes follow
double GetTime(void); //to get time
void init_rand_poly(int P[], int degree);
void serial(void); //for serial multiplication
void *parallel(void* rank); //for parallel multiplication(thread function definition)
int verify_results(void); //verification of same results

int main(int argc, char *argv[]){
    if(argc != 3){ perror("correct usage: ./a.out <degree of polynomials> <number of threads>\n"); exit(-1); }

    long thread;
    pthread_t *thread_handles; 
    n = atoi(argv[1]);
    thread_count = strtol(argv[2], NULL, 10);

    if(n < 0 || thread_count <= 0){ perror("we must have n >= 0 and threads > 0\n"); exit(-1); }

    deg = 2*n; //degree of result polynomial

    //craeting a seed for rand() before threads are created ensuring thread safety
    srand((unsigned int)time(NULL));

    thread_handles = malloc(thread_count * sizeof(pthread_t));
    A = malloc((n + 1) * sizeof(int));
    B = malloc((n + 1) * sizeof(int));
    C_serial = malloc((deg + 1) * sizeof(int));
    C_parallel = malloc((deg + 1) * sizeof(int));

    if(thread_handles == NULL || A == NULL || B == NULL || C_serial == NULL || C_parallel == NULL){
        perror("memory allocation failed\n");
        free(thread_handles);
        free(A); 
        free(B); 
        free(C_serial); 
        free(C_parallel); 
        exit(-1);
    }

    double start, end;

    //initialization
    start = GetTime();
    init_rand_poly(A, n);
    init_rand_poly(B, n);
    end = GetTime();
    double init_time = end - start;
    //printf("Initialization time: %e seconds\n", init_time); //debug

    //serial part
    start = GetTime();
    serial();
    end = GetTime();
    double serial_time = end - start;
    //printf("Serial multiplication time: %e seconds\n", serial_time); //debug

    //parallel
    start = GetTime();
    for(thread = 0; thread < thread_count; thread++)
        pthread_create(&thread_handles[thread], NULL, parallel, (void*)thread); //creating threads
    
    //debug
    //printf("Hello from the main thread\n");

    for(thread = 0; thread < thread_count; thread++)
        pthread_join(thread_handles[thread], NULL); //thread joining
    
    end = GetTime();
    double parallel_time = end - start;
    //printf("Parallel multiplication time with %ld threads: %e seconds\n", thread_count, parallel_time); //debug

    int ok = verify_results();
    
    //oytput
    printf("Polynomial multiplication (degree n=%d)\n", n);
    printf("Threads:                   %ld\n", thread_count);
    printf("Initialization time:       %f s\n", init_time);
    printf("Serial multiplication:     %f s\n", serial_time);
    printf("Parallel multiplication:   %f s\n", parallel_time);
    printf("Verification:              %s\n", ok ? "OK" : "FAIL");

    //csv line for script parsing
    printf("CSV,%d,%ld,%f,%f,%f,%s\n",
           n, thread_count, init_time, serial_time, parallel_time,
           ok ? "OK" : "FAIL");
    
    //cleanup
    free(thread_handles);
    free(A); 
    free(B);        
    free(C_serial);
    free(C_parallel);

    return 0;
}

//implementaition of functions
double GetTime(void){
    struct timeval time;
    gettimeofday(&time, NULL);
    return time.tv_sec + time.tv_usec/ 1000000.0;
}

//initialize polynomial with random != 0 coefficients
void init_rand_poly(int P[], int degree){
    for(int i = 0; i <= degree; i++){
        int x = 0;
        while(x == 0) //ensure non-zero coefficient
            x = rand() % 10; //coefficients between 1 and 9
        P[i] = x;
    }
}

//serial multiplication that takes O(n^2) time
void serial(void){
    for(int k = 0; k <= deg; k++)
        C_serial[k] = 0; //initialization
    
    for(int i = 0; i <=n; i++){
        for(int j = 0; j <=n; j++){
            C_serial[i + j] += A[i] * B[j];
        }
    }
}

//Thread Work function for parallel multiplication
void* parallel(void* rank){
    //partitioning step
    long my_rank = (long) rank;
    //decompose data on blocks of coefficients
    long long total_c = deg + 1; //C[0..2n]
    long long local_c = total_c / thread_count; //number of coefficients per thread
    long long my_first_k = my_rank * local_c;
    long long my_last_k = (my_rank + 1) * local_c -1;

    //last thread takes the remaining coefficients
    if(my_rank == thread_count - 1)
        my_last_k = total_c - 1;
    //check bounds
    if(my_first_k > my_last_k) return NULL; //nothing to do

    //communication + agglomeration + mapping steps
    for(long long k = my_first_k; k <= my_last_k; k++){
        long long C_local = 0; //initialization
        int i_min = (k - n) > 0 ? (k - n) : 0;
        int i_max = (k < n) ? k : n;

        for(int i = i_min; i <= i_max; i++){
            int j = (int)k - i;
            C_local += (long long)A[i] * (long long)B[j];
        }

        C_parallel[k] = (int)C_local; //store result
    }

    return NULL; //return nothing because of void* type
}

int verify_results(void){
    for(int i = 0; i < deg; i++){
        if(C_serial[i] != C_parallel[i]){
            fprintf(stderr, "mismatch for polynomilas at degree = %d: serial = %d, parallel = %d\n", i, C_serial[i], C_parallel[i]);
            return 0; //false
        }
    }
    return 1; //true
}