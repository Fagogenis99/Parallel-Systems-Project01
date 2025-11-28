/*pthreds program where all of our threads upadate a shared variable with 3 different synchronization approaches
  -mutex locks
  -read-write locks
  -atomic instryctions
  usage: ./ex2 threads iterations method*/
#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <stdatomic.h>
#include <string.h>
#include <sys/time.h>

//global variables
long long thread_count = 0;
long long reps = 0; //shorter for iterations
long long counter = 0; 

pthread_mutex_t mutex;
pthread_rwlock_t rwlock;



typedef enum{
    MUTEX = 0,
    RWLOCK, 
    ATOMIC
} method_t;

method_t method; //choose method each time
const char *name = NULL; //string as given in command line

//function prototypes
double GetTime(void); //to get time
int verify_results(void); //verification of same results
void* Thread_work(void* rank); //thread function

int main(int argc, char *argv[]){
    if(argc != 4){ //error handling
        perror("correct usage ./ex2 <thread number> <iterations> <mutex/rwlock/atomic>\n");
        exit(-1);
    }

    long long thread;
    thread_count = strtol(argv[1], NULL, 10);
    reps = strtol(argv[2], NULL, 10);
    name = argv[3];
    double start, end;

    if(thread_count <= 0 || reps <= 0){
        perror("error! threads and iterationd must be >= 0\n");
        exit(-1);
    }

    if(strcmp(name, "mutex") == 0)
        method = MUTEX;
    else if(strcmp(name, "rwlock") == 0)
        method = RWLOCK;
    else if(strcmp(name, "atomic") == 0)
        method = ATOMIC;
    else{
        perror("error! You have typed an unknown method\n");
        exit(-1);
    }

    pthread_t* thread_handles = malloc(thread_count * sizeof(pthread_t));
    if(thread_handles == NULL){
        perror("memory allocation failed\n");
        exit(-1);
    }

    start = GetTime();
    counter = 0; //initializing the shared variable

    if(method == MUTEX){
        int m = pthread_mutex_init(&mutex, NULL);
        if(m != 0){
            perror("mutex initialization failed\n");
            free(thread_handles);
            exit(-1);
        }
    }
    else if(method == RWLOCK){
        int rw = pthread_rwlock_init(&rwlock, NULL);
        if(rw != 0){
            perror("read-write lock initialization has failed\n");
            free(thread_handles);
            exit(-1);
        }
    }
    //atomic needs no initialization excpept counter = 0
    end = GetTime();
    double init_time = end - start;

    //exec time
    start = GetTime();

    for(thread = 0; thread < thread_count; thread++)
        pthread_create(&thread_handles[thread], NULL, Thread_work, (void*) thread);
    
    //printf("Hello from the main thread\n"); 

    for(thread = 0; thread < thread_count; thread++)
        pthread_join(thread_handles[thread], NULL);
    
    end = GetTime();

    double exec_time = end - start;

    if(method == MUTEX)
        pthread_mutex_destroy(&mutex);
    else if(method == RWLOCK)
        pthread_rwlock_destroy(&rwlock);
    
    int ok = verify_results();

    long long num = thread_count * reps; //num of expected increments
    printf("exercise 1.2 - shared variable (counter) addition\n");
    printf("Threads:                %lld\n", thread_count);
    printf("Iterattions per thread: %lld\n", reps);
    printf("Method used:            %s\n", name);
    printf("Initialization time:    %f\n", init_time);
    printf("Execution time:         %f\n", exec_time);
    printf("Counter Final:          %lld\n", counter);
    printf("Expected number(num):   %lld\n", num);
    printf("Verification:           %s\n", ok ? "OK" : "FAIL");

    //for csv parsing
    printf("CSV, %lld, %lld, %s, %f, %f, %s\n",
           thread_count,
           reps,
           name,
           init_time,
           exec_time,
           ok ? "OK" : "FAIL");

    free(thread_handles);

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
    //return 0;
}

//function implementations
double GetTime(void){
    struct timeval time;
    gettimeofday(&time, NULL);
    return time.tv_sec + time.tv_usec/ 1000000.0;
}

int verify_results(void){
    long long num = thread_count * reps;
    if(counter != num){
        fprintf(stderr, "error: expected %lld, but got %lld\n", num, counter); 
        return 0; //false
    }
    return 1; //true
}

void* Thread_work(void *rank){
    long long my_rank = (long long) rank;
    long long i;

    if(method == MUTEX){
        for(i = 0; i < reps; i++){
            pthread_mutex_lock(&mutex);
            counter++; //critical section
            pthread_mutex_unlock(&mutex);
        }
    }
    else if(method == RWLOCK){ //all threads here are writers so we only use write lock operation
        for(i = 0; i < reps; i++){
            pthread_rwlock_wrlock(&rwlock);
            counter++; //critical section
            pthread_rwlock_unlock(&rwlock);  //rwlock has not been defined yet on main 
        }
    }
    else if(method == ATOMIC){
        for(i = 0; i < reps; i++)
            __atomic_fetch_add(&counter, 1, __ATOMIC_SEQ_CST); //atomic increment
    }

    return NULL; //void*
}




