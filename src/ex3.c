#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <sys/time.h> // Για τη μέτρηση του χρόνου

// Αυτή η δομή προκαλεί False Sharing γιατί τα πεδία είναι κολλητά στη μνήμη.
struct array_stats_s {
    long long int info_array_0;
    long long int info_array_1;
    long long int info_array_2;
    long long int info_array_3;
} array_stats;

// (optimized with padding) Προσθέτουμε padding ώστε κάθε δεδομένο να είναι σε ξεχωριστή cache line (64 bytes)
struct array_stats_s_optimized {
    long long int info_array_0;
    char pad0[64 - sizeof(long long int)];
    long long int info_array_1;
    char pad1[64 - sizeof(long long int)];    
    long long int info_array_2;
    char pad2[64 - sizeof(long long int)];
    long long int info_array_3;
    char pad3[64 - sizeof(long long int)];
} optimized_array_stats;


// Global μεταβλητές
int *arrays[4];
int N; // Το μέγεθος του κάθε πίνακα

// Δομή για να περνάμε ορίσματα στο κάθε νήμα
typedef struct {
    int thread_id; // 0, 1, 2, ή 3
} thread_args_t;

// Συνάρτηση για μέτρηση χρόνου
double get_time() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec + tv.tv_usec / 1000000.0;
}

// Η συνάρτηση που θα τρέχει το κάθε νήμα
void *thread_func(void *arg) {
    thread_args_t *args = (thread_args_t *)arg;
    int id = args->thread_id;
    int *my_array = arrays[id]; // Το νήμα παίρνει τον δικό του πίνακα
    
    for (int i=0; i<N; i++){
        if (my_array[i] != 0){
            if (id == 0){
                array_stats.info_array_0++;
            } else if (id == 1){
                array_stats.info_array_1++;
            } else if (id == 2){
                array_stats.info_array_2++;
            } else if (id == 3){
                array_stats.info_array_3++;
            }
        }
    }
    pthread_exit(NULL);
}

// Η βελτιωμένη συνάρτηση που θα τρέχει το κάθε νήμα (χωρίς False Sharing)
void *thread_func_good(void *arg) {
    thread_args_t *args = (thread_args_t *)arg;
    int id = args->thread_id;
    int *my_array = arrays[id];

    for (int i = 0; i < N; i++) {
        if (my_array[i] != 0) {
            if (id == 0){
                optimized_array_stats.info_array_0++;
            } 
            else if (id == 1){
                optimized_array_stats.info_array_1++;
            } 
            else if (id == 2){
                optimized_array_stats.info_array_2++;
            } 
            else if (id == 3){
                optimized_array_stats.info_array_3++;
            } 
        }
    }
    pthread_exit(NULL);
}

// Η Σειριακή Συνάρτηση
void serial_analysis() {
    array_stats.info_array_0 = 0;
    array_stats.info_array_1 = 0;
    array_stats.info_array_2 = 0;
    array_stats.info_array_3 = 0;

    for (int i=0; i<N; i++){
        if (arrays[0][i] != 0){
            array_stats.info_array_0++;
        }
        if (arrays[1][i] != 0){
            array_stats.info_array_1++;
        }
        if (arrays[2][i] != 0){
            array_stats.info_array_2++;
        }
        if (arrays[3][i] != 0){
            array_stats.info_array_3++;
        }
    }
}

int main(int argc, char *argv[]){
    if (argc != 2) {
        printf("Usage: %s <array_size_N>\n", argv[0]);
        return 1;
    }

    N=atoi(argv[1]);
    pthread_t threads[4];
    thread_args_t t_args[4];
    
    srand(time(NULL)); // Αρχικοποίηση τυχαίων αριθμών

    // --Αρχικοποίηση Πινάκων--
    printf("Initializing arrays with %d elements each...\n", N);
    double start_time = get_time();

    for (int i = 0; i < 4; i++){
        arrays[i] = (int *)malloc(N * sizeof(int));
        for (int j=0; j<N; j++){
            arrays[i][j] = rand() % 10; //γέμισμα με τυχαίους αριθμούς από 0 έως 9
        }
    }
    
    double end_time = get_time();
    printf("Initialization time: %f seconds\n", end_time - start_time);

    // --Σειριακή Εκτέλεση--
    start_time = get_time();
    serial_analysis();
    end_time = get_time();
    double serial_time = end_time - start_time;
    printf(" Serial Execution time: %f seconds\n", end_time - start_time);
    
    long long s0 = array_stats.info_array_0;
    long long s1 = array_stats.info_array_1;
    long long s2 = array_stats.info_array_2;
    long long s3 = array_stats.info_array_3;
    array_stats.info_array_0 = 0; 
    array_stats.info_array_1 = 0;
    array_stats.info_array_2 = 0;
    array_stats.info_array_3 = 0;

    // --Παράλληλη Εκτέλεση--
    printf("Starting Parallel Execution with 4 threads...\n");
    start_time = get_time();

    for (int i = 0; i < 4; i++){
        t_args[i].thread_id = i;
        if (pthread_create(&threads[i], NULL, thread_func, (void *)&t_args[i]) != 0){
            perror("Failed to create thread");
            return 1;
        }
    }
    for (int i = 0; i < 4; i++){
        pthread_join(threads[i], NULL);
    }

    end_time = get_time();
    double bad_time = end_time - start_time;
    printf(" Parallel Execution time: %f seconds\n", end_time - start_time);

    // --Επαλήθευση Αποτελεσμάτων--
    if (array_stats.info_array_0 == s0 && array_stats.info_array_1 == s1 && array_stats.info_array_2 == s2 && array_stats.info_array_3 == s3){
        printf("   Verification: SUCCESS! Serial and Parallel results match.\n");
    } else{
        printf("   Verification: FAILED! Results do not match.\n");
    }

    // --Βελτιωμένη Παράλληλη Εκτέλεση (χωρίς False Sharing)--

    optimized_array_stats.info_array_0 = 0;
    optimized_array_stats.info_array_1 = 0;
    optimized_array_stats.info_array_2 = 0;
    optimized_array_stats.info_array_3 = 0;

    printf("Starting Parallel Execution (Optimized)...\n");
    start_time = get_time();

    for (int i = 0; i < 4; i++){
        t_args[i].thread_id = i;
        if (pthread_create(&threads[i], NULL, thread_func_good, (void *)&t_args[i]) != 0){
            perror("Failed to create thread");
            return 1;
        }
    }
    for (int i = 0; i < 4; i++){
        pthread_join(threads[i], NULL);
    }

    end_time = get_time();
    double improved_time = end_time - start_time;
    printf(" Parallel (optimized) time:    %f seconds\n", improved_time);

    // Επαλήθευση 
    if (optimized_array_stats.info_array_0 == s0 && optimized_array_stats.info_array_1 == s1 && 
        optimized_array_stats.info_array_2 == s2 && optimized_array_stats.info_array_3 == s3){
        printf("   Verification (Optimized): SUCCESS\n");
    } else{
        printf("   Verification (Optimized): FAILED\n");
    }

    printf("\n--- RESULTS SUMMARY (N=%d) ---\n", N);
    printf("            Serial Time: %f\n", serial_time);
    printf("          Parallel Time: %f\n", bad_time);
    printf("Optimized Parallel Time: %f\n", improved_time);

    for(int i=0; i<4; i++){
        free(arrays[i]);
    }
    return 0;
}