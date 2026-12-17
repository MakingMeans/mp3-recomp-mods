// Tipos básicos y funciones del runtime que usan los mods del monorepo.
#ifndef MP3_MODS_MP3_H
#define MP3_MODS_MP3_H

#include "modding.h"

typedef signed char s8;
typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;
typedef float f32;

// Opción del menú Mods (Enum: índice de la opción; Number: valor entero).
RECOMP_IMPORT("*", u32 recomp_get_config_u32(const char *key));

// Tipos de casilla (include/enums.h de la decompilación)
#define SPACE_BLUE 1
#define SPACE_RED 2
#define SPACE_ITEM 6

// SpaceData: el tipo está en el byte 1.
#define SPACE_TYPE(space) ((space)[1])

#endif
