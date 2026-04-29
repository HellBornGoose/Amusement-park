#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <semaphore.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/wait.h>
#include <time.h>

typedef struct {
    int V;
    int N;
    int K;
    int TV;
    int TN;
    int O;
} Parametrs;

typedef struct {
    int action_counter;
    int visitors_left;
    int car_number;

    sem_t print_mutex;
    sem_t can_start;
    sem_t start_board;
    sem_t board_finished;
    sem_t leave_ended;
    sem_t car_left;
    sem_t data_mutex;
    sem_t station_mutex;
    sem_t car_amount[10];

} SharedData;

int param_parsing(Parametrs *p, char *arg[]){
    p->V = atoi(arg[1]);
    p->N = atoi(arg[2]);
    p->K = atoi(arg[3]);
    p->TV = atoi(arg[4]);
    p->TN = atoi(arg[5]);
    p->O = atoi(arg[6]);

    if (((p->V <= 0) || (p->V >= 10)) || 
    ((p->N <= 0) || (p->N >= 10000)) || 
    ((p->K < 4)||(p->K > 40)) || 
    ((p->TV < 0)||(p->TV > 1000)) || 
    ((p->TN < 0) || (p->TN > 1000)) || 
    ((p->O <= 0) || (p->O > 100))) {
        fprintf(stderr, "Parametrs values error\n");
        return 1;
    }
    return 0;
}

void visitor_process(int id, int TN, SharedData *shared, FILE *out){
    //starting
    sem_wait(&shared->print_mutex);
    fprintf(out, "%d: N %d: started\n", shared->action_counter++, id);
    sem_post(&shared->print_mutex);
    int visitor_wait = (rand() % (TN + 1));
    usleep(visitor_wait);
    //waiting
    sem_wait(&shared->print_mutex);
    fprintf(out, "%d: N %d: queue\n", shared->action_counter++, id);
    sem_post(&shared->print_mutex);
    //waiting for boarding
    sem_wait(&shared->start_board);
    sem_wait(&shared->data_mutex);
    int my_car = shared->car_number;
    sem_post(&shared->data_mutex);
    //boarding
    sem_wait(&shared->print_mutex);
    fprintf(out, "%d: N %d: boarding\n", shared->action_counter++, id);
    sem_post(&shared->print_mutex);
    //boarding finished
    sem_post(&shared->board_finished);
    //waiting for leave
    sem_wait(&shared->car_amount[my_car - 1]);
    sem_wait(&shared->print_mutex);
    fprintf(out, "%d: N %d: leaving\n", shared->action_counter++, id);
    sem_post(&shared->print_mutex);
    sem_post(&shared->leave_ended);
    exit(0);
}
void car_process(int id, int K, int TV, SharedData *shared, FILE *out){
    //starting
    sem_wait(&shared->print_mutex);
    fprintf(out, "%d: V %d: started\n", shared->action_counter++, id);
    sem_post(&shared->print_mutex);
    //waiting for starting
    while(1){
        sem_wait(&shared->can_start);
        //boarding started
        sem_wait(&shared->station_mutex);
        if(shared->visitors_left <= 0){
            sem_post(&shared->car_left);
            sem_post(&shared->station_mutex);
            break;
        }
        sem_wait(&shared->print_mutex);
        fprintf(out, "%d: V %d: boarding started\n", shared->action_counter++, id);
        sem_post(&shared->print_mutex);
        //frontline initialization
        sem_wait(&shared->data_mutex);
        shared->car_number = id;
        int passengers = K; 
        if (shared->visitors_left < K) {
            passengers = shared->visitors_left;
        }
        shared->visitors_left -= passengers;
        int my_car = shared->car_number;
        sem_post(&shared->data_mutex);

        for(int i = 0; i < passengers; i++){
            sem_post(&shared->start_board);
        }
        for(int i = 0; i < passengers; i++){
            sem_wait(&shared->board_finished);
        }
        sem_wait(&shared->print_mutex);
        fprintf(out, "%d: V %d: boarding complete\n", shared->action_counter++, id);
        sem_post(&shared->print_mutex);
        sem_post(&shared->station_mutex);
        sem_post(&shared->car_left);
        int ride_time=((rand() % (TV/2 + 1)) + TV/2);
        usleep(ride_time);
        sem_wait(&shared->print_mutex);
        fprintf(out, "%d: V %d: leaving started\n", shared->action_counter++, id);
        sem_post(&shared->print_mutex);
        for(int i = 0; i < passengers; i++){
            sem_post(&shared->car_amount[my_car - 1]);
        }
        for(int i = 0; i < passengers; i++){
            sem_wait(&shared->leave_ended);
        }
        sem_wait(&shared->print_mutex);
        fprintf(out, "%d: V %d: leaving complete\n", shared->action_counter++, id);
        sem_post(&shared->print_mutex);
    }
    sem_wait(&shared->print_mutex);
    fprintf(out, "%d: V %d: closed\n", shared->action_counter++, id);
    sem_post(&shared->print_mutex);
    exit(0);
}

void car_generator(int V, int O, SharedData *shared, FILE *out){
    //starting
    sem_wait(&shared->print_mutex);
    fprintf(out, "%d: D: started\n", shared->action_counter++);
    sem_post(&shared->print_mutex);
    while(1){
        if(shared->visitors_left <= 0){
            break;
        }
        sem_wait(&shared->print_mutex);
        fprintf(out, "%d: D: next cart\n", shared->action_counter++);
        sem_post(&shared->print_mutex);
        sem_post(&shared->can_start);
        sem_wait(&shared->car_left);
        usleep(O);
    }
    //closing
    sem_wait(&shared->print_mutex);
    fprintf(out, "%d: D: closing\n", shared->action_counter++);
    sem_post(&shared->print_mutex);
    for(int i = 0; i < V; i++){
        sem_post(&shared->can_start);
    }
    for(int i = 0; i < V; i++){
        wait(NULL);
    }
    exit(0);
}

int main(int argc, char *argv[]){
    if (argc != 7) {
        fprintf(stderr, "Error: argument count error\n");
        return 1;
    }
    FILE *out= fopen("proj2.out", "w");
    if(out == NULL){
        fprintf(stderr, "Error: file opening error");
        return 1;
    }
    setbuf(out, NULL);
    Parametrs params;
    int result = param_parsing(&params, argv);
    if (result == 1) {
        fclose(out);
        return 1;
    }
    SharedData *shared = mmap(NULL, sizeof(SharedData), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    if (shared == MAP_FAILED) {
        fprintf(stderr, "Error: mmap error\n");
        fclose(out);
        return 1;
    }
    srand(time(NULL));
    shared->action_counter = 1;
    shared->visitors_left = params.N;
    if ((sem_init(&shared->print_mutex, 1, 1) == -1) ||
    (sem_init(&shared->can_start, 1, 0) == -1) ||
    (sem_init(&shared->start_board, 1, 0) == -1) ||
    (sem_init(&shared->board_finished, 1, 0) == -1) ||
    (sem_init(&shared->leave_ended, 1, 0) == -1) ||
    (sem_init(&shared->data_mutex, 1, 1) == -1) ||
    (sem_init(&shared->car_left, 1, 0) == -1) ||
    (sem_init(&shared->station_mutex, 1, 1) == -1) ) {
      fprintf(stderr, "Error: sem_init failed\n");
      munmap(shared, sizeof(SharedData));
      fclose(out);
      return 1;
    }
    for(int i = 0; i < params.V; i++){
        if(sem_init(&shared->car_amount[i], 1, 0)== -1){
            fprintf(stderr, "Error: sem_init failed\n");
            munmap(shared, sizeof(SharedData));
            fclose(out);
            return 1;
        }
    }
    pid_t car_fork = fork();
    if(car_fork < 0){
        fprintf(stderr, "Error: fork calling error\n");
        exit(1);
    }
    if(car_fork == 0){
        car_generator(params.V, params.O, shared, out);
    }
    for(int i = 1; i <=params.V; i++){
        pid_t pidV = fork();
		if (pidV == 0) {
			car_process(i, params.K, params.TV, shared, out);
		}
        if(pidV < 0){
            fprintf(stderr, "Error: fork calling error\n");
            exit(1);
        }
    }
    for(int i = 1; i <=params.N; i++){
        pid_t pidN = fork();
		if (pidN == 0) {
			visitor_process(i, params.TN, shared, out);
		}
        if(pidN < 0){
            fprintf(stderr, "Error: fork calling error\n");
            exit(1);
        }
    }
    
    wait(NULL);
    wait(NULL);
    for(int i = 1; i <=params.V; i++){
        wait(NULL);
    }
    for(int i = 1; i <=params.N; i++){
        wait(NULL);
    }

    sem_destroy(&shared->print_mutex);
    sem_destroy(&shared->can_start);
    sem_destroy(&shared->start_board);
    sem_destroy(&shared->board_finished);
    sem_destroy(&shared->leave_ended);
    sem_destroy(&shared->data_mutex);
    sem_destroy(&shared->station_mutex);
    for(int i = 0; i < params.V; i++){
        sem_destroy(&shared->car_amount[i]);
    }
    munmap(shared, sizeof(SharedData));
    fclose(out);
    return 0;
}
