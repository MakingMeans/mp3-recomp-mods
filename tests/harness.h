// Arnés mínimo para probar la lógica de los mods en el PC, sin el juego.
//
// Cada prueba (tests/test_<mod>.c) incluye este archivo, define los datos y funciones del juego que el mod usa (memoria
// de jugadores falsa, funciones que apuntan lo que se les pide) y llama a los hooks en el mismo orden en que los llama
// el juego según la decompilación. run.py la compila junto con el código del mod tal cual.
#ifndef MP3_TEST_HARNESS_H
#define MP3_TEST_HARNESS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int g_checks, g_fails;

#define CHECK(cond, ...)                                              \
    do {                                                              \
        g_checks++;                                                   \
        if (!(cond)) {                                                \
            g_fails++;                                                \
            printf("      FALLO (%s:%d): ", __FILE__, __LINE__);      \
            printf(__VA_ARGS__);                                      \
            printf("\n");                                             \
        }                                                             \
    } while (0)

// Aviso: algo a revisar que no cuenta como fallo.
#define WARN(cond, ...)                                     \
    do {                                                    \
        if (!(cond)) {                                      \
            printf("      AVISO (%s:%d): ", __FILE__, __LINE__); \
            printf(__VA_ARGS__);                            \
            printf("\n");                                  \
        }                                                   \
    } while (0)

#define RUN(test)                                                         \
    do {                                                                  \
        int before_ = g_fails;                                            \
        test();                                                           \
        printf("  %s %s\n", g_fails == before_ ? "ok   " : "FALLA", #test); \
    } while (0)

// Resumen final; devuelve el código de salida del programa de prueba.
int harness_done(const char *name);

// Opciones del menú Mods. cfg_load_toml lee los valores por defecto del mod.toml (y los id que existen); pedir una
// opción que no está en el mod.toml ni se fijó con cfg_set cuenta como fallo.
void cfg_reset(void);
void cfg_load_toml(const char *path);
void cfg_set(const char *key, unsigned value);
int cfg_default(const char *key, unsigned *value);  // 1 si el mod.toml la define

// rand8 del juego: primero devuelve los valores de la cola; después, una secuencia fija según la semilla.
void rng_queue(const unsigned char *values, int n);
void rng_seed(unsigned seed);
int rng_calls(void);

// Texto propio que el mod pasó al juego como número (MSG_PTR); NULL si el número es un mensaje del juego.
const char *msg_text(int handle);
// Texto del juego en forma legible: letras tal cual y los códigos como {XX}.
void text_escape(const char *s, char *out, int size);

// Registro de llamadas a funciones del juego, para comparar secuencias.
void log_reset(void);
void log_add(const char *fmt, ...);
int log_count(void);
const char *log_get(int i);
int log_find(const char *prefix, int from);  // índice de la primera entrada que empieza así, o -1

#endif
