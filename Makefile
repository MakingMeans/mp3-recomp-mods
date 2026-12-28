# Compila los mods de mods/<nombre>/ en mods/<nombre>/build/<mod_filename>.nrm.
#   make                  todos los mods
#   make MOD=rare_items   uno solo
#   make clean
CC := clang
LD := ld.lld
RECOMP_MOD_TOOL ?= RecompModTool
# Una ruta relativa se vuelve absoluta, porque RecompModTool corre dentro de la carpeta del mod.
RMT := $(if $(findstring /,$(RECOMP_MOD_TOOL)),$(abspath $(RECOMP_MOD_TOOL)),$(RECOMP_MOD_TOOL))

CFLAGS := -target mips -mips2 -mabi=32 -O2 -G0 -mno-abicalls -mno-odd-spreg -mno-check-zero-division \
          -fomit-frame-pointer -ffast-math -fno-unsafe-math-optimizations -fno-builtin-memset \
          -Wall -Wextra -Wno-unused-parameter -Wno-unsupported-floating-point-opt -nostdinc -ffunction-sections \
          -I include
LDFLAGS := -nostdlib -T mod.ld --unresolved-symbols=ignore-all --emit-relocs -e 0 --no-nmagic -gc-sections

ALL_MODS := $(notdir $(wildcard mods/*))
MOD ?= $(ALL_MODS)

all: $(MOD)

define MOD_RULES
mods/$(1)/build/%.o: mods/$(1)/src/%.c $$(wildcard include/*.h mods/$(1)/src/*.h)
	@mkdir -p $$(dir $$@)
	$$(CC) $$(CFLAGS) -I mods/$(1)/src -c $$< -o $$@

mods/$(1)/build/mod.elf: $$(patsubst mods/$(1)/src/%.c,mods/$(1)/build/%.o,$$(wildcard mods/$(1)/src/*.c)) mod.ld
	$$(LD) $$(filter %.o,$$^) $$(LDFLAGS) -Map mods/$(1)/build/mod.map -o $$@

$(1): mods/$(1)/build/mod.elf mods/$(1)/mod.toml
	cd mods/$(1) && $$(RMT) mod.toml build
endef

$(foreach m,$(ALL_MODS),$(eval $(call MOD_RULES,$(m))))

clean:
	rm -rf $(addprefix mods/,$(addsuffix /build,$(ALL_MODS)))

.PHONY: all clean $(ALL_MODS)
