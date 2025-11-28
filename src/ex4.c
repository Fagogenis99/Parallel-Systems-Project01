#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/time.h>
#include <unistd.h>

// Ορισμός των τύπων κλειδώματος που θα υποστηρίζει το πρόγραμμα
#define LOCK_GLOBAL_MUTEX 1
#define LOCK_GLOBAL_RW    2
#define LOCK_FINE_MUTEX   3
#define LOCK_FINE_RW      4

// --GLOBAL--
int *accounts;          // Ο πίνακας με τα υπόλοιπα των λογαριασμών [cite: 60]
int N_accounts;         // Πλήθος λογαριασμών
int M_transactions;     // Συναλλαγές ανά νήμα
int read_percentage;    // Ποσοστό ερωτήσεων υπολοίπου (0-100)
int lock_type;          // Ποιο κλείδωμα διαλέξαμε
int num_threads;        // Αριθμός νημάτων

// Δήλωση των Κλειδωμάτων (Θα χρησιμοποιήσεις μόνο όποιο ταιριάζει στο lock_type)
pthread_mutex_t global_mutex;
pthread_rwlock_t global_rwlock;
pthread_mutex_t *account_mutexes; // Πίνακας από mutexes (Fine-Grained)
pthread_rwlock_t *account_rwlocks; // Πίνακας από rwlocks (Fine-Grained)

// Δομή για να περνάμε το ID στο νήμα
typedef struct {
    int thread_id;
} thread_args_t;

double get_time() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec + tv.tv_usec / 1000000.0;
}

void *bank_thread(void *arg) {
    thread_args_t *args = (thread_args_t *)arg;
    unsigned int seed = time(NULL) ^ args->thread_id; // Seed για την rand_r

    for (int i = 0; i < M_transactions; i++) {
        // Τυχαία απόφαση για το είδος της συναλλαγής
        int r = rand_r(&seed) % 100;
        
        if (r < read_percentage) { 
            // ΕΡΩΤΗΣΗ ΥΠΟΛΟΙΠΟΥ (Balance Inquiry)
            int account_id = rand_r(&seed) % N_accounts;

            // ΚΛΕΙΔΩΣΕ (Lock)
            if (lock_type == LOCK_GLOBAL_MUTEX) {
                pthread_mutex_lock(&global_mutex);
            } else if (lock_type == LOCK_GLOBAL_RW) {
                pthread_rwlock_rdlock(&global_rwlock);
            } else if (lock_type == LOCK_FINE_MUTEX) {
                pthread_mutex_lock(&account_mutexes[account_id]);
            } else if (lock_type == LOCK_FINE_RW) {
                pthread_rwlock_rdlock(&account_rwlocks[account_id]);
            }
            int balance = accounts[account_id]; // Η ανάγνωση

            // [cite_start]
            usleep(10); // Παράδειγμα καθυστέρησης 10 μικροδευτερολέπτων

            // ΞΕΚΛΕΙΔΩΣΕ (Unlock)
            if (lock_type == LOCK_GLOBAL_MUTEX) {
                pthread_mutex_unlock(&global_mutex);
            } else if (lock_type == LOCK_GLOBAL_RW) {
                pthread_rwlock_unlock(&global_rwlock);
            } else if (lock_type == LOCK_FINE_MUTEX) {
                pthread_mutex_unlock(&account_mutexes[account_id]);
            } else if (lock_type == LOCK_FINE_RW) {
                pthread_rwlock_unlock(&account_rwlocks[account_id]);
            }
        } else {
            // ΜΕΤΑΦΟΡΑ ΧΡΗΜΑΤΩΝ (Transfer)
            int src = rand_r(&seed) % N_accounts;
            int dest = rand_r(&seed) % N_accounts;
            int amount = (rand_r(&seed) % 100) + 1;

            // Απέφυγε μεταφορά στον ίδιο λογαριασμό
            if (src == dest) continue;

            if (lock_type == LOCK_GLOBAL_MUTEX) {
                pthread_mutex_lock(&global_mutex);
            } else if (lock_type == LOCK_GLOBAL_RW) {
                pthread_rwlock_wrlock(&global_rwlock);
            } else if (lock_type == LOCK_FINE_MUTEX) {
                // Κλείδωμα με σταθερή σειρά για αποφυγή deadlock
                if (src < dest) {
                    pthread_mutex_lock(&account_mutexes[src]);
                    pthread_mutex_lock(&account_mutexes[dest]);
                } else {
                    pthread_mutex_lock(&account_mutexes[dest]);
                    pthread_mutex_lock(&account_mutexes[src]);
                }
            } else if (lock_type == LOCK_FINE_RW) {
                // Κλείδωμα με σταθερή σειρά για αποφυγή deadlock
                if (src < dest) {
                    pthread_rwlock_wrlock(&account_rwlocks[src]);
                    pthread_rwlock_wrlock(&account_rwlocks[dest]);
                } else {
                    pthread_rwlock_wrlock(&account_rwlocks[dest]);
                    pthread_rwlock_wrlock(&account_rwlocks[src]);
                }
            }
            accounts[src] -= amount;
            accounts[dest] += amount;

            if (lock_type == LOCK_GLOBAL_MUTEX) {
                pthread_mutex_unlock(&global_mutex);
            } 
            else if (lock_type == LOCK_GLOBAL_RW) {
                pthread_rwlock_unlock(&global_rwlock);
            } 
            else if (lock_type == LOCK_FINE_MUTEX) {
                // Εδώ απλά ξεκλειδώνουμε και τους δύο
                pthread_mutex_unlock(&account_mutexes[src]);
                pthread_mutex_unlock(&account_mutexes[dest]);
            } 
            else if (lock_type == LOCK_FINE_RW) {
                // Ομοίως για RWLocks
                pthread_rwlock_unlock(&account_rwlocks[src]);
                pthread_rwlock_unlock(&account_rwlocks[dest]);
            }
        }
    }
    
    pthread_exit(NULL);
}


int main(int argc, char *argv[]) {
    if (argc != 6) {
        printf("Usage: %s <N_accounts> <M_trans> <Read_%%> <Lock_Type> <Threads>\n", argv[0]);
        printf("Lock Types: 1=Global_Mutex, 2=Global_RW, 3=Fine_Mutex, 4=Fine_RW\n");
        return 1;
    }

    N_accounts = atoi(argv[1]);
    M_transactions = atoi(argv[2]);
    read_percentage = atoi(argv[3]);
    lock_type = atoi(argv[4]);
    num_threads = atoi(argv[5]);

    accounts = (int *)malloc(N_accounts * sizeof(int));
    pthread_t *threads = (pthread_t *)malloc(num_threads * sizeof(pthread_t));
    thread_args_t *t_args = (thread_args_t *)malloc(num_threads * sizeof(thread_args_t));

    long long initial_sum = 0;
    srand(time(NULL));
    for (int i = 0; i < N_accounts; i++) {
        accounts[i] = (rand() % 1000) + 100;
        initial_sum += accounts[i];
    }
    printf("Initial Sum Of Money: %lld\n", initial_sum);

    // ΑΡΧΙΚΟΠΟΙΗΣΗ ΚΛΕΙΔΩΜΑΤΩΝ (Init)
    if (lock_type == LOCK_GLOBAL_MUTEX){
        pthread_mutex_init(&global_mutex, NULL);
    } else if (lock_type == LOCK_GLOBAL_RW){
        pthread_rwlock_init(&global_rwlock, NULL);
    } else if (lock_type == LOCK_FINE_MUTEX){
        account_mutexes = (pthread_mutex_t *)malloc(N_accounts * sizeof(pthread_mutex_t));
        for (int i = 0; i < N_accounts; i++){
            pthread_mutex_init(&account_mutexes[i], NULL);
        }
    } else if (lock_type == LOCK_FINE_RW){
        account_rwlocks = (pthread_rwlock_t *)malloc(N_accounts * sizeof(pthread_rwlock_t));
        for (int i = 0; i < N_accounts; i++){
            pthread_rwlock_init(&account_rwlocks[i], NULL);
        }
    } else{
        printf("Invalid Lock Type!\n");
        return 1;
    }

    // --ΕΚΤΕΛΕΣΗ--
    printf("Starting simulation with Lock Type %d...\n", lock_type);
    double start = get_time();

    for (int i = 0; i < num_threads; i++) {
        t_args[i].thread_id = i;
        if (pthread_create(&threads[i], NULL, bank_thread, &t_args[i]) != 0) {
            perror("Thread create failed");
            exit(1);
        }
    }

    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }

    double end = get_time();
    printf("Execution Time: %f seconds\n", end - start);

    // --- ΕΠΑΛΗΘΕΥΣΗ (VERIFICATION) ---
    long long final_sum = 0;
    for (int i = 0; i < N_accounts; i++) {
        final_sum += accounts[i];
    }
    printf("Final Sum Of Money:   %lld\n", final_sum);

    if (initial_sum == final_sum) {
        printf("Verification: SUCCESS!\n");
    } else {
        printf("Verification: FAILED! Money was lost/gained.\n");
    }

    // ΚΑΤΑΣΤΡΟΦΗ ΚΛΕΙΔΩΜΑΤΩΝ (Destroy) & FREE
    if (lock_type == LOCK_GLOBAL_MUTEX) {
        pthread_mutex_destroy(&global_mutex);
    } 
    else if (lock_type == LOCK_GLOBAL_RW) {
        pthread_rwlock_destroy(&global_rwlock);
    } 
    else if (lock_type == LOCK_FINE_MUTEX) {
        // Πρώτα καταστρέφουμε κάθε κλειδί ξεχωριστά
        for (int i = 0; i < N_accounts; i++) {
            pthread_mutex_destroy(&account_mutexes[i]);
        }
        // Μετά απελευθερώνουμε τη μνήμη του πίνακα
        free(account_mutexes);
    } 
    else if (lock_type == LOCK_FINE_RW) {
        // Ομοίως για τα RW locks
        for (int i = 0; i < N_accounts; i++) {
            pthread_rwlock_destroy(&account_rwlocks[i]);
        }
        free(account_rwlocks);
    }
    
    free(accounts);
    free(threads);
    free(t_args);

    return 0;
}