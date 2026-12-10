#include <fcntl.h>
#include <semaphore.h>
#include <stdlib.h>
#include <stdio.h>
#include <locale.h>
#include <sys/ucontext.h>
#include <ucontext.h>
#include <unistd.h>
#include <signal.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <time.h>
#include <sys/time.h>
#include <sys/types.h>

#include "aux.h"
#include "fila.h"

#define STACK_SIZE 1048576

FILE *file_lng;

static struct timeval inicio_prog, creation_client;
static struct fila fila_clientes;

int atendidos = 0, satisfeitos = 0;

sem_t *sem_atend, *sem_block;

pid_t pid_analista;

static ucontext_t ctx_atend;
static ucontext_t ctx_recep;
static char stack_atend[STACK_SIZE];
static char stack_recep[STACK_SIZE];
static ucontext_t ctx_main;

void define_idioma() {
    setlocale(LC_ALL, "pt_BR.UTF-8");
}

void desativa_modo_canon() {
    struct termios settings;
    int result;
    
    result = tcgetattr(STDIN_FILENO, &settings);
    if (result < 0) {
        printf("ERRO: O descritor de arquivo passado é inválido.\n");
        return;
    }
    
    settings.c_lflag &= ~ICANON;
    
    result = tcsetattr(STDIN_FILENO, TCSANOW, &settings);
    if (result < 0) {
        printf("ERRO: Erro no tcsetattr.\n");
        return;
    }
}

void nao_mostra_input() {
    struct termios settings;
    int result;
    
    result = tcgetattr(STDIN_FILENO, &settings);
    if (result < 0) {
        printf("ERRO: O descritor de arquivo passado é inválido.\n");
        return;
    }
    
    settings.c_lflag &= ~ECHO;
    
    result = tcsetattr(STDIN_FILENO, TCSANOW, &settings);
    if (result < 0) {
        printf("ERRO: Erro no tcsetattr.\n");
        return;
    }
}

int kbhit() {
    int bytes_waiting;
    ioctl(STDIN_FILENO, FIONREAD, &bytes_waiting);
    return bytes_waiting > 0;
}

int get_tempo(int* out){
    FILE *fp = fopen("../demanda.txt", "r");
    if (!fp) return 0; 

    int ok = (fscanf(fp, "%d", out) == 1);
    fclose(fp);
    if(ok) unlink("../demanda.txt");
    return ok;
}

char *args_cliente[] = {"build/cliente", NULL};
void create_cliente(){
    pid_t id = fork();
    
    if(id < 0){
        perror("Erro no fork");
        exit(1);
    }
    
    if(id == 0){
        execv("build/cliente", args_cliente);
        perror("Erro no execv");
        exit(1);
    } else {
        struct cliente_f new_c;
        new_c.prioridade = rand() % 2;
        gettimeofday(&creation_client, NULL);
        new_c.hora_chegada = (creation_client.tv_sec - inicio_prog.tv_sec) * 1000 
        + (creation_client.tv_usec - inicio_prog.tv_usec) / 1000;
        new_c.pid = id;
        while(!get_tempo(&(new_c.tempo)))
            usleep(100);
        add_fila(new_c, &fila_clientes);
    }
}

char *args_analista[] = {"build/analista", NULL};
void roda_analista(){
    pid_t id = fork();
    
    if(id < 0){
        perror("Erro no fork");
        exit(1);
    }
    
    if(id == 0){
        execv("build/analista", args_analista);
        perror("Erro no execv");
        exit(1);
    } else {
        pid_analista = id;
    }
}

static void recepcionista(){
    define_idioma();
    gettimeofday(&inicio_prog, NULL);
    
    sem_atend = sem_open("/sem_atend", O_CREAT, 0600, 0);
    sem_block = sem_open("/sem_block", O_CREAT, 0600, 0);

    int n, x;
    int cnt = 1;
    printf("ATENDIMENTO\n\n");
    printf("Informe o valor de N: ");
    scanf("%d", &n);
    if (n < 0) {
        printf("ERRO: N deve possuir um valor não-negativo.\n");
        return;
    }
    printf("Informe o valor de X: ");
    scanf("%d", &x);

    
    if (n == 0) {
        desativa_modo_canon();
        nao_mostra_input();
        int run = 1;
        while (run) {
            printf("%d\n", cnt++);
            sleep(1);
            while (kbhit()) {
                char pressed = getchar();
                if (pressed == 's') run = 0;
            }
            for (int i = 0; i < 10; i++) create_cliente();
            swapcontext(&ctx_recep, &ctx_atend);
        }
    } else while (n > 0) {
        int lim = n;
        if(n > 10) lim = 10;
        for(int i = 0; i < lim; i++) create_cliente();
        n -= lim;
        swapcontext(&ctx_recep, &ctx_atend);
    }
}

static void atendente() {
    while (1) {
        while (!empty_fila(&fila_clientes)) {
            struct cliente_f c = next_fila(&fila_clientes);
            kill(c.pid, SIGCONT);
            sem_wait(sem_block);
            // Escreve número do cliente no arquivo lng
            file_lng = fopen("lng.txt", "a");
            fprintf(file_lng, "%d\n", c.pid);
            fclose(file_lng);
            sem_post(sem_block);
            // TODO: calcula satisfação do cliente
        }
        kill(pid_analista, SIGCONT);
        swapcontext(&ctx_atend, &ctx_recep);
    }
}

int main() {
    srand(time(NULL));
    roda_analista();

    getcontext(&ctx_atend);
    ctx_atend.uc_stack.ss_sp = stack_atend;
    ctx_atend.uc_stack.ss_size = sizeof(stack_atend);
    ctx_atend.uc_link = &ctx_main;
    makecontext(&ctx_atend, (void (*)(void)) atendente, 0);
    
    getcontext(&ctx_recep);
    ctx_recep.uc_stack.ss_sp = stack_recep;
    ctx_recep.uc_stack.ss_size = sizeof(stack_recep);
    ctx_recep.uc_link = &ctx_main;
    makecontext(&ctx_recep, (void (*)(void)) recepcionista, 0);
    
    swapcontext(&ctx_main, &ctx_recep);
    return 0;
}
