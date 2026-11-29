/* plat.h - servicos basicos de plataforma (arquivos, tempo, log).
 * Implementado em plat_psp.c (PSP) e plat_host.c (PC, para testes). */
#ifndef PLAT_H
#define PLAT_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>

/* Inicializa a plataforma. Retorna false em falha fatal. */
bool plat_init(void);
void plat_shutdown(void);

/* true enquanto o jogo deve continuar rodando (HOME -> sair no PSP). */
bool plat_running(void);

/* Milissegundos desde o boot (equivalente a System.currentTimeMillis para medir intervalos). */
int64_t plat_millis(void);
int64_t plat_micros(void);   /* para medir tempo de quadro */
void plat_sleep_ms(int ms);
void plat_frame_tick(void);   /* fim de quadro: no PC com TB_FIXED_CLOCK=1 avanca o relogio 1/60 s */

/* Diretorios:
 *   assets -> dados somente leitura (equivale a context.getAssets())
 *   data   -> dados graváveis (equivale a context.getFilesDir()) */
const char *plat_base_dir(void);     /* pasta do EBOOT (PSP) ou diretorio atual (PC) */
const char *plat_assets_dir(void);
const char *plat_data_dir(void);

/* Le um arquivo inteiro. Retorna buffer alocado com malloc (o chamador libera) ou NULL.
 * *out_size recebe o tamanho. */
uint8_t *plat_read_file(const char *path, int32_t *out_size);
/* Le parte de um arquivo (offset/size). NULL se o arquivo nao existe. */
uint8_t *plat_read_file_part(const char *path, int32_t offset, int32_t size, int32_t *out_size);
bool plat_write_file(const char *path, const uint8_t *data, int32_t size);
/* Escreve 'size' bytes em 'offset' sem truncar (RandomAccessFile "rw"). */
bool plat_write_file_at(const char *path, const uint8_t *data, int32_t size, int32_t offset);
bool plat_file_exists(const char *path);
/* Chama cb para cada arquivo comum de 'dir'. Devolve quantos, ou -1 se nao conseguiu abrir. */
int plat_list_dir(const char *dir, void (*cb)(const char *name, void *ud), void *ud);
bool plat_delete_file(const char *path);
/* fopen com caminho UTF-8 (no Windows converte para UTF-16: pastas com acento, ex. C:\\Users\\Joao). */
FILE *plat_fopen(const char *path, const char *mode);

/* Monta "<dir>/<name>" num buffer estatico rotativo. */
const char *plat_path(const char *dir, const char *name);

/* Depuracao: pede ao PPSSPP uma captura de tela (devctl "kemulator:" 0x20). Numa PSP real e no PC
 * nao faz nada (no PC use TB_SHOT). */
void plat_debug_screenshot(void);

/* Ciclo de vida (onPause/onResume do Android). PSP: suspensao/retomada pelo callback de energia.
 * PC: TB_PAUSE="quadro_pausa:quadro_retomada" para testes. Chamar uma vez por quadro. */
#define PLAT_EVENT_NONE 0
#define PLAT_EVENT_PAUSE 1
#define PLAT_EVENT_RESUME 2
int plat_lifecycle_poll(void);

/* Mutex simples (semaforo no PSP, pthread no PC). */
typedef struct PlatMutex PlatMutex;
PlatMutex *plat_mutex_create(void);
void plat_mutex_lock(PlatMutex *m);
void plat_mutex_unlock(PlatMutex *m);
void plat_mutex_destroy(PlatMutex *m);

/* Heap em uso pelo malloc, em bytes (para acompanhar o consumo do jogo no log). */
int64_t plat_heap_used(void);

/* Data local (para NewsData.checkDate): ano, mes (1-12), dia. */
void plat_date(int *year, int *month, int *day);

void plat_log(const char *tag, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
#define LOGI(tag, ...) plat_log(tag, __VA_ARGS__)

#endif
