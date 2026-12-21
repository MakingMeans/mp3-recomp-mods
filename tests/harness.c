// Implementación del arnés de pruebas (ver harness.h).
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"

int g_checks, g_fails;

int harness_done(const char *name) {
    printf("%s: %d comprobaciones, %d fallos\n", name, g_checks, g_fails);
    return g_fails ? 1 : 0;
}

// ---- Opciones ----
#define MAX_CFG 48
typedef struct {
    char key[40];
    unsigned value;
    int set;          // fijada por la prueba
    int known;        // existe en el mod.toml
    unsigned dflt;    // valor por defecto del mod.toml
} Cfg;
static Cfg cfg[MAX_CFG];
static int ncfg;

static Cfg *cfg_find(const char *key, int create) {
    int i;
    for (i = 0; i < ncfg; i++) {
        if (strcmp(cfg[i].key, key) == 0) {
            return &cfg[i];
        }
    }
    if (!create || ncfg >= MAX_CFG) {
        return NULL;
    }
    memset(&cfg[ncfg], 0, sizeof cfg[ncfg]);
    snprintf(cfg[ncfg].key, sizeof cfg[ncfg].key, "%s", key);
    return &cfg[ncfg++];
}

void cfg_reset(void) {
    int i;
    for (i = 0; i < ncfg; i++) {
        cfg[i].set = 0;
    }
}

void cfg_set(const char *key, unsigned value) {
    Cfg *c = cfg_find(key, 1);
    if (c) {
        c->value = value;
        c->set = 1;
    }
}

int cfg_default(const char *key, unsigned *value) {
    Cfg *c = cfg_find(key, 0);
    if (!c || !c->known) {
        return 0;
    }
    *value = c->dflt;
    return 1;
}

// Saca la cadena entre comillas que sigue a "=" (o la primera de la línea si from es NULL).
static int quoted(const char *s, char *out, int size, const char **end) {
    const char *a = strchr(s, '"');
    const char *b;
    int n;
    if (!a) {
        return 0;
    }
    b = strchr(a + 1, '"');
    if (!b) {
        return 0;
    }
    n = (int)(b - a - 1);
    if (n >= size) {
        n = size - 1;
    }
    memcpy(out, a + 1, (size_t)n);
    out[n] = 0;
    if (end) {
        *end = b + 1;
    }
    return 1;
}

// Lector mínimo del mod.toml: solo las [[manifest.config_options]] con id, options (en una línea) y default.
void cfg_load_toml(const char *path) {
    FILE *f = fopen(path, "r");
    char line[1024];
    char id[40] = "";
    char options[32][64];
    int noptions = 0;
    char dflt[64] = "";
    int haveDefault = 0, numeric = 0, inOption = 0;
    long dnum = 0;

    if (!f) {
        g_fails++;
        printf("      FALLO: no se pudo abrir %s (las pruebas se ejecutan desde la raíz del repo)\n", path);
        return;
    }
    for (;;) {
        int eof = fgets(line, sizeof line, f) == NULL;
        int newBlock = !eof && (strncmp(line, "[[", 2) == 0 || line[0] == '[');
        if ((eof || newBlock) && inOption && id[0]) {
            Cfg *c = cfg_find(id, 1);
            if (c) {
                c->known = 1;
                c->dflt = 0;
                if (haveDefault && numeric) {
                    c->dflt = (unsigned)dnum;
                } else if (haveDefault) {
                    int k, found = 0;
                    for (k = 0; k < noptions; k++) {
                        if (strcmp(options[k], dflt) == 0) {
                            c->dflt = (unsigned)k;
                            found = 1;
                        }
                    }
                    if (!found) {
                        g_fails++;
                        printf("      FALLO: %s: el default \"%s\" de \"%s\" no está entre sus options\n", path, dflt, id);
                    }
                }
            }
        }
        if (eof) {
            break;
        }
        if (newBlock) {
            inOption = strncmp(line, "[[manifest.config_options]]", 27) == 0;
            id[0] = 0;
            noptions = 0;
            haveDefault = numeric = 0;
            continue;
        }
        if (!inOption) {
            continue;
        }
        if (strncmp(line, "id", 2) == 0 && strchr(line, '=')) {
            quoted(line, id, sizeof id, NULL);
        } else if (strncmp(line, "options", 7) == 0) {
            const char *p = strchr(line, '[');
            while (p && noptions < 32 && quoted(p, options[noptions], 64, &p)) {
                noptions++;
            }
        } else if (strncmp(line, "default", 7) == 0) {
            const char *eq = strchr(line, '=');
            haveDefault = 1;
            if (eq && strchr(eq, '"')) {
                quoted(eq, dflt, sizeof dflt, NULL);
                numeric = 0;
            } else if (eq) {
                dnum = strtol(eq + 1, NULL, 10);
                numeric = 1;
            }
        }
    }
    fclose(f);
}

unsigned int recomp_get_config_u32(const char *key) {
    Cfg *c = cfg_find(key, 0);
    if (c && c->set) {
        return c->value;
    }
    if (c && c->known) {
        return c->dflt;
    }
    g_fails++;
    printf("      FALLO: el mod pide la opción \"%s\", que no está en su mod.toml\n", key);
    return 0;
}

// ---- rand8 ----
static unsigned char queue[4096];
static int qn, qi, calls;
static unsigned lcg = 12345u;

void rng_queue(const unsigned char *values, int n) {
    if (n > (int)sizeof queue) {
        n = (int)sizeof queue;
    }
    memcpy(queue, values, (size_t)n);
    qn = n;
    qi = 0;
}

void rng_seed(unsigned seed) {
    lcg = seed;
    qn = qi = 0;
}

int rng_calls(void) {
    return calls;
}

unsigned char rand8(void) {
    calls++;
    if (qi < qn) {
        return queue[qi++];
    }
    lcg = lcg * 1103515245u + 12345u;
    return (unsigned char)(lcg >> 16);
}

// ---- Textos propios ----
const char *msg_text(int handle) {
    unsigned u = (unsigned)handle;
    // Los mensajes del juego son 0xBBMM (banco y número); cualquier valor mayor es la dirección de un texto propio.
    return u >= 0x10000u ? (const char *)(uintptr_t)u : NULL;
}

void text_escape(const char *s, char *out, int size) {
    int n = 0;
    for (; *s && n < size - 5; s++) {
        unsigned char c = (unsigned char)*s;
        if (c >= 0x20 && c < 0x7F) {
            out[n++] = (char)c;
        } else {
            n += snprintf(out + n, (size_t)(size - n), "{%02X}", c);
        }
    }
    out[n] = 0;
}

// ---- Registro ----
#define MAX_LOG 2048
static char logs[MAX_LOG][220];
static int nlog;

void log_reset(void) {
    nlog = 0;
}

void log_add(const char *fmt, ...) {
    va_list ap;
    if (nlog >= MAX_LOG) {
        return;
    }
    va_start(ap, fmt);
    vsnprintf(logs[nlog++], sizeof logs[0], fmt, ap);
    va_end(ap);
}

int log_count(void) {
    return nlog;
}

const char *log_get(int i) {
    return i >= 0 && i < nlog ? logs[i] : "";
}

int log_find(const char *prefix, int from) {
    int i;
    size_t n = strlen(prefix);
    for (i = from < 0 ? 0 : from; i < nlog; i++) {
        if (strncmp(logs[i], prefix, n) == 0) {
            return i;
        }
    }
    return -1;
}
