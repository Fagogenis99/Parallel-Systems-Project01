#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/time.h>

// Ορισμός τύπου barrier
#define BARRIER_PTHREAD  1
#define BARRIER_COND     2
#define BARRIER_SENSE    3

// Global μεταβλητές
int num_threads;
int num_iterations;
int barrier_type;

// ΔΟΜΕΣ ΔΕΔΟΜΕΝΩΝ (STRUCTS)

//Pthread Barrier
pthread_barrier_t p_barrier;

//Condition Variable Barrier
typedef struct {
    pthread_mutex_t lock;
    pthread_cond_t  cond;
    int count;        // Πόσοι έφτασαν
    int limit;        // Πόσους περιμένουμε
    int phase;        // "Γενιά" ή "Φάση" για να είναι επαναχρησιμοποιούμενο
} my_cond_barrier_t;

my_cond_barrier_t my_cond_bar;

//Sense Reversal Barrier
typedef struct {
    int count;           // Πόσοι έφτασαν
    int limit;           // Πόσους περιμένουμε
    volatile int global_sense;    // Η κοινόχρηστη σημαία (0 ή 1)
    pthread_mutex_t lock;// Για προστασία του count
} my_sense_barrier_t;

my_sense_barrier_t my_sense_bar;

// Thread-Local μεταβλητή για το Sense Barrier
// Κάθε νήμα έχει το δικό του αντίγραφο αυτής της μεταβλητής!
__thread int my_local_sense = 0; 

// συναρτήσεις αρχικοποίησης
void init_cond_barrier(my_cond_barrier_t *b, int num_threads) {
    pthread_mutex_init(&b->lock, NULL);
    pthread_cond_init(&b->cond, NULL);
    b->count = 0;
    b->limit = num_threads;
    b->phase = 0;
}

void init_sense_barrier(my_sense_barrier_t *b, int num_threads) {
    b->count = 0;
    b->limit = num_threads;
    b->global_sense = 0;
    pthread_mutex_init(&b->lock, NULL);
}

//συναρτήσεις barrier

void wait_cond_barrier(my_cond_barrier_t *b) {
    pthread_mutex_lock(&b->lock);
    int my_phase = b->phase;
    b->count++;
    if (b->count==b->limit){
        b->count=0;
        b->phase++;
        pthread_cond_broadcast(&b->cond);
    }
    else{
        while (b->phase == my_phase){
            pthread_cond_wait(&b->cond, &b->lock);
        }
    }
    pthread_mutex_unlock(&b->lock);
}

void wait_sense_barrier(my_sense_barrier_t *b){
    my_local_sense = !my_local_sense;
    pthread_mutex_lock(&b->lock);
    b->count++;
    int is_last = (b->count == b->limit);
    pthread_mutex_unlock(&b->lock);
    if (is_last) {
        //Τελευταίος
        b->count = 0;
        b->global_sense = my_local_sense;
    } else {
        while (b->global_sense != my_local_sense) {
            //busy wait
        }
    }
}

void *thread_func(void *arg) {
    // Εκτέλεση Loop για πολλές επαναλήψεις
    for (int i = 0; i < num_iterations; i++) {
        switch (barrier_type) {
            case BARRIER_PTHREAD:
                pthread_barrier_wait(&p_barrier);
                break;
            
            case BARRIER_COND:
                wait_cond_barrier(&my_cond_bar);
                break;
            
            case BARRIER_SENSE:
                wait_sense_barrier(&my_sense_bar);
                break;
        }
    }
    return NULL;
}

double get_time() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec + tv.tv_usec / 1000000.0;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Usage: %s <num_threads> <num_iterations>\n", argv[0]);
        return 1;
    }
    num_threads = atoi(argv[1]);
    num_iterations = atoi(argv[2]);
    
    pthread_t *threads = malloc(num_threads * sizeof(pthread_t));
    printf("Running Barrier Test: %d Threads, %d Iterations\n\n", num_threads, num_iterations);

    //PTHREAD BARRIER
    barrier_type = BARRIER_PTHREAD;
    pthread_barrier_init(&p_barrier, NULL, num_threads);
    
    double start = get_time();
    for(int i=0; i<num_threads; i++) pthread_create(&threads[i], NULL, thread_func, NULL);
    for(int i=0; i<num_threads; i++) pthread_join(threads[i], NULL);
    double time_pthread = get_time() - start;
    
    pthread_barrier_destroy(&p_barrier);
    printf("Pthread Barrier Time:    %f sec\n", time_pthread);

    //COND VAR BARRIER
    barrier_type = BARRIER_COND;
    init_cond_barrier(&my_cond_bar, num_threads);
    
    start = get_time();
    for(int i=0; i<num_threads; i++) pthread_create(&threads[i], NULL, thread_func, NULL);
    for(int i=0; i<num_threads; i++) pthread_join(threads[i], NULL);
    double time_cond = get_time() - start;
    
    printf("Cond Var Barrier Time:   %f sec\n", time_cond);

    // SENSE REVERSAL BARRIER
    barrier_type = BARRIER_SENSE;
    init_sense_barrier(&my_sense_bar, num_threads);

    start = get_time();
    for(int i=0; i<num_threads; i++) pthread_create(&threads[i], NULL, thread_func, NULL);
    for(int i=0; i<num_threads; i++) pthread_join(threads[i], NULL);
    double time_sense = get_time() - start;
    
    printf("Sense Reversal Time:     %f sec\n", time_sense);
    printf("\n--- RESULTS ---\n");
    printf("Pthread: %f | Cond: %f | Sense: %f\n", time_pthread, time_cond, time_sense);

    free(threads);
    return 0;
}