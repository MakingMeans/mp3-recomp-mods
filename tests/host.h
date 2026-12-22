// Se incluye antes que nada al compilar un mod para el PC (pruebas): las macros del runtime de N64Recomp no hacen
// nada, así que los hooks y parches quedan como funciones normales que las pruebas llaman a mano. Las funciones y
// datos del juego los pone cada prueba (tests/test_<mod>.c).
//
// Los textos propios se pasan al juego como un número de 32 bits (MSG_PTR en los mods). Para que eso funcione en un
// PC de 64 bits, run.py enlaza las pruebas en direcciones bajas (por debajo de 4 GB).
#ifndef MP3_TEST_HOST_H
#define MP3_TEST_HOST_H

// Para el código de los mods que distingue el PC (por ejemplo, qué punteros son válidos).
#define MP3_HOST_TEST 1

// El modding.h de verdad queda vacío por su guarda.
#define __MODDING_H__
#define EXTERNC
#define RECOMP_IMPORT(mod, func) func
#define RECOMP_EXPORT
#define RECOMP_PATCH
#define RECOMP_FORCE_PATCH
#define RECOMP_HOOK(func)
#define RECOMP_HOOK_RETURN(func)
#define RECOMP_CALLBACK(mod, event)

#endif
