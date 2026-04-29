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

typedef struct { //start parametrs
    int V;
    int N;
    int K;
    int TV;
    int TN;
    int O;
} Parametrs;

typedef struct { //structure I`ll work with through all over the project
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

int parse_arg(char *argum, int *error_flag){
    char *end;
    long result = strtol(argum, &end, 10);
    if(*end != '\0' || argum == end){
        *error_flag = 1;
    }
    return (int)result;
}

int param_parsing(Parametrs *p, char *arg[]){ //function for parametrs parsing and aplying to the variables
    int error_flag = 0;
    p->V = parse_arg(arg[1], &error_flag);
    p->N = parse_arg(arg[2], &error_flag);
    p->K = parse_arg(arg[3], &error_flag);
    p->TV = parse_arg(arg[4], &error_flag);
    p->TN = parse_arg(arg[5], &error_flag);
    p->O = parse_arg(arg[6], &error_flag);
    if(error_flag != 0){
        fprintf(stderr, "Parametrs values error\n");
        return 1;
    }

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
    sem_wait(&shared->car_amount[my_car - 1]); //from his car only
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
            passengers = shared->visitors_left;//if passengers amount not enough for full car
        } 
        shared->visitors_left -= passengers; //reducing passengers
        int my_car = shared->car_number;
        sem_post(&shared->data_mutex);
        //boarding
        for(int i = 0; i < passengers; i++){
            sem_post(&shared->start_board);
        }
        for(int i = 0; i < passengers; i++){
            sem_wait(&shared->board_finished);
        }
        sem_wait(&shared->print_mutex);
        fprintf(out, "%d: V %d: boarding complete\n", shared->action_counter++, id);
        sem_post(&shared->print_mutex);
        //car leaving for a ride
        sem_post(&shared->station_mutex);
        sem_post(&shared->car_left);
        int ride_time=((rand() % (TV/2 + 1)) + TV/2); //ride time
        usleep(ride_time);
        //car arrived to start and leaving started
        sem_wait(&shared->print_mutex);
        fprintf(out, "%d: V %d: leaving started\n", shared->action_counter++, id);
        sem_post(&shared->print_mutex);
        for(int i = 0; i < passengers; i++){
            sem_post(&shared->car_amount[my_car - 1]); //EVERY passenger leaves from HIS car
        }
        for(int i = 0; i < passengers; i++){
            sem_wait(&shared->leave_ended);
        }
        //leaving completed
        sem_wait(&shared->print_mutex);
        fprintf(out, "%d: V %d: leaving complete\n", shared->action_counter++, id);
        sem_post(&shared->print_mutex);
    }
    //passengers ended, so we are closing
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
            break; //stop if there is no passengers
        }
        //next car going if someone is there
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
    //if arguments count not enough
    if (argc != 7) {
        fprintf(stderr, "Error: argument count error\n");
        return 1;
    }
    //openning file
    FILE *out= fopen("proj2.out", "w");
    if(out == NULL){
        fprintf(stderr, "Error: file opening error");
        return 1;
    }
    setbuf(out, NULL); 
    Parametrs params;
    int result = param_parsing(&params, argv); //parsing params and taking result of out parsing
    if (result == 1) {
        fclose(out);
        return 1;
    }
    SharedData *shared = mmap(NULL, sizeof(SharedData), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0); //map initialization

    if (shared == MAP_FAILED) {
        fprintf(stderr, "Error: mmap error\n"); //if map failed
        fclose(out);
        return 1;
    }
    srand(time(NULL));
    //initialization SharedData structure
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
    //launching forks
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
    //all processes are ended
    wait(NULL);
    wait(NULL);
    for(int i = 1; i <=params.V; i++){
        wait(NULL);
    }
    for(int i = 1; i <=params.N; i++){
        wait(NULL);
    }
    //semafor destruction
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
    munmap(shared, sizeof(SharedData)); //closing map
    fclose(out); //closing file
    return 0;
}
