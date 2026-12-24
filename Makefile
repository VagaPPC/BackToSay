# BackToSay - build and tests (Linux cross build).
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   make PLATFORM=os3 every 68k build (os4 and mos come in Phases 4 and 5)
#   make check        everything that must pass before a push
#   make test-host    espeak-ng on Linux with sanitizers (T=tests/host/x.c: one test)
#   make check-data   big-endian voice data against the 68k compiler (slow)
#   make oracle       questions to the original narrator and translator (local)
#   make timing       drawer to measure the original narrator on an Amiga
#   make test-vamos   68k build in vamos: same phonemes as on Linux
#   make test-vamos-unit  the tests of tests/host, on 68k
#   make test-vamos-device  our narrator.device, with a silent AHI, and our
#                     translator.library
#   make effects      WAV files of each effect, to tune them by ear
#   make try          drawer to hear our narrator.device on an Amiga
#   make os3          the measuring program for 68020, variant OPT= FPU=
#   make os3-all      the four variants (O2 or Os, with or without FPU)
#   make bench        prepare the measuring kit for Amiberry and real machines
#   make dist         archive for testers (Linux only); make dist-src: sources
#   make clean
#
# Settings for this computer (paths, number of jobs) go in local.mk, which
# git ignores.

AMIGA_CROSS ?= $(HOME)/Documenti/progettiLLM/CrossCompilazioneAmiga
-include local.mk
-include $(AMIGA_CROSS)/env.mk

ESPEAK_SRC ?= third_party/espeak-ng
VAMOS      ?= vamos
OPT        ?= O2
FPU        ?= 0
# emoji names in the dictionaries: 1 as upstream, 0 to save memory
EMOJI      ?= 1
JOBS       ?= 8
B          := build
# make V=1 shows every command
Q          := $(if $(V),,@)

MAKEFLAGS  += -j$(JOBS) --output-sync=target
SHELL      := /bin/bash
.SHELLFLAGS := -eu -o pipefail -c
.DELETE_ON_ERROR:
.DEFAULT_GOAL := $(if $(PLATFORM),platform-$(PLATFORM),help)

# Languages of release 1.0. The others are only used by upstream's crash tests.
LANGS      := en it fr de es el pl
TEST_LANGS := $(LANGS) ab ar fa he hu ja ka ml mr pt quc ru sw te uk

# Test texts: tests/texts/LANGUAGE-SIZE.txt. voice_of gives the language.
SIZES      := short medium long
TEXTS      := $(foreach l,$(LANGS),$(SIZES:%=$l-%))
voice_of    = $(firstword $(subst -, ,$1))

# ------------------------------------------------------------- sources ----
LIB    := $(ESPEAK_SRC)/src/libespeak-ng
UCD    := $(ESPEAK_SRC)/src/ucd-tools/src
RT     := common mnemonics error dictionary encoding intonation langopts \
          numbers phoneme phonemelist readclause setlengths ssml soundicon \
          synthdata synthesize tr_languages translate translateword voices \
          wavegen speech espeak_api klatt
COMP   := compiledata compiledict spect ieee80
CORE   := $(patsubst src/core/%.c,%,$(wildcard src/core/*.c))
ENGINE := voice_params translate_text follow_events
UCDS   := case categories ctype proplist scripts tostring
LIBC   := $(patsubst src/libc/common/%.c,%,$(wildcard src/libc/common/*.c))
LIBC3  := memory softfloat
INCS   := -Isrc/core -Isrc/engine -I$(ESPEAK_SRC)/src/include/compat \
          -I$(ESPEAK_SRC)/src/include -I$(UCD)/include -I$(LIB)
# -fwrapv: upstream relies on signed integers that wrap around.
ECFLAGS := -std=gnu99 -fwrapv -w $(INCS) -DLIBESPEAK_NG_EXPORT=1 \
           -DPATH_ESPEAK_DATA='"espeak-ng-data"'
# the core sees neither espeak-ng nor Amiga headers
COREWARN := -std=c99 -pedantic -Wall -Wextra -Werror -Isrc/core
OURWARN := -std=gnu99 -Wall -Wextra -Werror $(INCS)
# The C library itself: the compiler must not turn its loops into calls to the
# functions they are.
LIBCFLAGS := -std=gnu99 -ffreestanding -fno-tree-loop-distribute-patterns -Wall -Wextra -Werror

# $(call objects,directory): run time objects; $(call compobjects,...): data compiler
objects     = $(RT:%=$1/%.o) $(UCDS:%=$1/ucd_%.o)
# our own code: the portable core and what joins it to espeak-ng
coreobjects = $(CORE:%=$1/core_%.o) $(ENGINE:%=$1/%.o) $1/stubs.o
compobjects = $(COMP:%=$1/%.o) $1/cli.o

# $(call rules,directory,compiler,flags)
# -MD and not -MMD: the headers of src/libc count as system ones.
define rules
$1/%.o: $(LIB)/%.c src/engine/config.h Makefile | $1 source
	$(Q)$2 $3 $(ECFLAGS) $$(FILEFLAGS) -MD -MP -c -o $$@ $$<
$1/ucd_%.o: $(UCD)/%.c Makefile | $1 source
	$(Q)$2 $3 $(ECFLAGS) -MD -MP -c -o $$@ $$<
$1/cli.o: $(ESPEAK_SRC)/src/espeak-ng.c src/engine/config.h Makefile | $1 source
	$(Q)$2 $3 $(ECFLAGS) -MD -MP -c -o $$@ $$<
$1/core_%.o: src/core/%.c Makefile | $1
	$(Q)$2 $3 $(COREWARN) -MD -MP -c -o $$@ $$<
$(ENGINE:%=$1/%.o): $1/%.o: src/engine/%.c src/engine/config.h Makefile | $1 source
	$(Q)$2 $3 $(OURWARN) -MD -MP -c -o $$@ $$<
$1/stubs.o: src/engine/stubs.c Makefile | $1 source
	$(Q)$2 $3 $(OURWARN) -MD -MP -c -o $$@ $$<
$1/ttsbench.o: tools/bench/ttsbench.c Makefile | $1 source
	$(Q)$2 $3 $(OURWARN) -Isrc/libc/common -MD -MP -c -o $$@ $$<
$1:
	mkdir -p $$@
-include $(wildcard $1/*.d)
endef

.PHONY: help check guides test-host test-host-crash test-host-texts test-host-unit \
        test-vamos test-vamos-unit test-vamos-device check-data oracle timing effects os3 os3-all bench bench-os4 bench-mos dist dist-src data-host data-os3 clean source need-68k \
        need-vamos need-os4 need-mos os4 mos try-os4 try-os4-results try-mos try-mos-results platform-os3 platform-os4 platform-mos FORCE
help:
	@sed -n 's/^#   make/make/p' Makefile

source:
	@test -f $(LIB)/speech.c || { echo "espeak-ng sources not found in '$(ESPEAK_SRC)': add the submodule or set ESPEAK_SRC in local.mk" >&2; exit 1; }
need-68k:
	@test -x "$(M68K_CC)" || { echo "68k compiler not found: '$(M68K_CC)' (see $(AMIGA_CROSS)/env.mk)" >&2; exit 1; }
need-os4:
	@test -x "$(OS4_CC)" || { echo "OS4 compiler not found: '$(OS4_CC)' (see $(AMIGA_CROSS)/env.mk)" >&2; exit 1; }
need-mos:
	@test -x "$(MOS_CC)" || { echo "MorphOS compiler not found: '$(MOS_CC)' (see $(AMIGA_CROSS)/env.mk)" >&2; exit 1; }
need-vamos:
	@command -v "$(VAMOS)" >/dev/null || { echo "vamos not found: '$(VAMOS)' (pip install 'amitools[vamos]', then set VAMOS)" >&2; exit 1; }

check: $(B)/gen/lvo.ok test-host test-vamos os3-all guides $(if $(wildcard $(OS4_CC)),os4) $(if $(wildcard $(MOS_CC)),mos)

# ---------------------------------------------------------------- host ----
# tool: plain build that compiles the voice data. host: sanitizers, for tests.
HOSTCC ?= gcc
SAN    := -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer
$(eval $(call rules,$(B)/tool,$(HOSTCC),-O2))
$(eval $(call rules,$(B)/host,$(HOSTCC),-O1 -g $(SAN)))

$(B)/tool/espeak-ng: $(call objects,$(B)/tool) $(call compobjects,$(B)/tool)
	$(Q)$(HOSTCC) -o $@ $^ -lm
# upstream's crash script expects this path inside its working directory
$(B)/host/run/src/espeak-ng: $(call objects,$(B)/host) $(call compobjects,$(B)/host)
	mkdir -p $(@D)
	$(Q)$(HOSTCC) $(SAN) -o $@ $^ -lm
$(B)/host/ttsbench: $(call objects,$(B)/host) $(B)/host/stubs.o $(B)/host/ttsbench.o
	$(Q)$(HOSTCC) $(SAN) -o $@ $^ -lm


# ---------------------------------------------------------- voice data ----
# The sources are copied first: the compiler writes reports next to them and
# third_party is read-only for us.
PHON := intonations phontab phonindex phondata
# Our own voices, for every language: used as LANGUAGE+NAME.
VOICES := $(notdir $(wildcard data/voices/*))
DATA_LE := data-le$(if $(filter 1,$(EMOJI)),,-noemoji)
DATA_BE := data-be$(if $(filter 1,$(EMOJI)),,-noemoji)

# Changes only when the sources move: voice data is slow to rebuild and does
# not depend on the rest of this Makefile.
$(B)/data-config: FORCE | source
	@mkdir -p $(@D)
	@echo '$(abspath $(ESPEAK_SRC)) $(TEST_LANGS)' > $@.new
	@cmp -s $@.new $@ || cp $@.new $@
FORCE:

# $(call data,directory,run command before the compiler,compiler,prerequisites,languages)
# The command runs in DIR/dictsource or DIR/phsource; DIR is the data path.
define data
$1/.sources: $(B)/data-config
	mkdir -p $1/espeak-ng-data $1/dictsource
	cp -r $(ESPEAK_SRC)/phsource $1/
	cp -r $(ESPEAK_SRC)/espeak-ng-data/lang $(ESPEAK_SRC)/espeak-ng-data/voices $1/espeak-ng-data/
	touch $$@
$1/.phonemes: $1/.sources $(COMP:%=$(LIB)/%.c) | $4
	cd $1/phsource && $2 $3 --path=.. --compile-intonations
	cd $1/phsource && $2 $3 --path=.. --compile-phonemes
	for f in $(PHON); do test -s $1/espeak-ng-data/$$$$f; done
	touch $$@
$1/espeak-ng-data/%_dict: $1/.phonemes
	cd $1/dictsource && for f in $$*_rules $$*_list $$*_listx extra/$$*_listx $(if $(filter 1,$(EMOJI)),$$*_emoji); do \
	  if [ -f $(abspath $(ESPEAK_SRC))/dictsource/$$$$f ]; then cp $(abspath $(ESPEAK_SRC))/dictsource/$$$$f .; fi; done
	cd $1/dictsource && $2 $3 --path=.. --compile=$$*
	test -s $$@
$(VOICES:%=$1/espeak-ng-data/voices/!v/%): $1/espeak-ng-data/voices/!v/%: data/voices/% $1/.sources
	cp $$< '$$@'
$1/.ready: $(5:%=$1/espeak-ng-data/%_dict) $(VOICES:%=$1/espeak-ng-data/voices/!v/%)
	touch $$@
endef
$(eval $(call data,$(B)/$(DATA_LE),,$(abspath $(B)/tool/espeak-ng),$(B)/tool/espeak-ng,$(TEST_LANGS)))
data-host: $(B)/$(DATA_LE)/.ready

# The effects by ear: the same sentences with each effect, into WAV files.
EFFECTS := none robot retro alien elvish warrior grave monday rockstar child
EFFECT_EN := Hello! This is BackToSay, speaking with an effect. Can you hear me well?
EFFECT_IT := Ciao! Sono BackToSay, e parlo con un effetto. Mi senti bene?
$(B)/host/effectwav: tools/effects/effectwav.c $(call objects,$(B)/host) $(call coreobjects,$(B)/host)
	$(Q)$(HOSTCC) -O1 -g $(SAN) $(OURWARN) -Isrc/core -o $@ $< $(call objects,$(B)/host) $(call coreobjects,$(B)/host) -lm
effects: $(B)/host/effectwav $(B)/$(DATA_LE)/.ready
	mkdir -p $(B)/effects
	@for e in $(EFFECTS); do \
	  for v in en:gmw/en:male it:roa/it:female; do \
	    l=$${v%%:*}; rest=$${v#*:}; path=$${rest%%:*}; sex=$${rest#*:}; \
	    if [ $$l = en ]; then t="$(EFFECT_EN)"; else t="$(EFFECT_IT)"; fi; \
	    $(B)/host/effectwav $(B)/$(DATA_LE) $$path+bts-$$sex $$e "$$t" $(B)/effects/$$l-$$e.wav || exit 1; \
	  done; \
	done
	@echo "effects: WAV files in $(B)/effects"

# ---------------------------------------------------------- host tests ----
export ASAN_OPTIONS  := detect_leaks=0
export UBSAN_OPTIONS := print_stacktrace=1
UNIT := $(wildcard tests/host/*.c)
T    ?= $(UNIT)

ifeq ($(origin T),command line)
test-host: test-host-unit
else
test-host: test-host-crash test-host-texts test-host-unit
	@echo "test-host: passed"
endif

test-host-unit: $(patsubst tests/host/%.c,$(B)/host/unit/%.ok,$(T))
$(B)/host/unit/%: tests/host/%.c tests/host/check.h $(call objects,$(B)/host) $(call coreobjects,$(B)/host)
	mkdir -p $(@D)
	$(Q)$(HOSTCC) -O1 -g $(SAN) $(OURWARN) -DTESTS_DIR='"$(abspath tests)"' -o $@ $(filter-out %.h,$^) -lm
$(B)/host/unit/%.ok: $(B)/host/unit/% $(B)/$(DATA_LE)/.ready $(wildcard tests/compat/expected/* tests/texts/en-*)
	cd $(B)/$(DATA_LE) && $(abspath $<) > $(abspath $(@:.ok=.out)) || { cat $(abspath $(@:.ok=.out)); exit 1; }
	@tail -n 1 $(@:.ok=.out)
	touch $@

test-host-crash: $(B)/host/crash.ok
$(B)/host/crash.ok: $(B)/host/run/src/espeak-ng $(B)/$(DATA_LE)/.ready $(wildcard $(ESPEAK_SRC)/tests/crash_vectors/*)
	ln -sfn $(abspath $(B)/$(DATA_LE)/espeak-ng-data) $(B)/host/run/espeak-ng-data
	cd $(B)/host/run && bash $(abspath $(ESPEAK_SRC))/tests/crash.test > ../crash.log 2>&1 \
	  || { tail -n 40 ../crash.log >&2; exit 1; }
	@echo "crash vectors: $$(grep -c '^testing' $(B)/host/crash.log) passed"
	touch $@

test-host-texts: $(TEXTS:%=$(B)/host/phonemes/%.txt)
$(B)/host/phonemes/%.txt: tests/texts/%.txt $(B)/host/ttsbench $(B)/$(DATA_LE)/.ready
	mkdir -p $(@D)
	$(B)/host/ttsbench -d $(B)/$(DATA_LE) -v $(call voice_of,$*) -f $< -p > $@
	test -s $@
	$(B)/host/ttsbench -d $(B)/$(DATA_LE) -v $(call voice_of,$*) -f $< -l host > $(@D)/$*.csv

# Our C library once more, on Linux, next to the one of the system: the test
# must print the same lines with both. files.c and pool.c talk to dos and
# exec: only on the Amiga.
$(B)/host/unit/test_libc.ok: $(B)/host/unit/libc-ours.out
$(B)/host/unit/libc-ours.out: tests/host/test_libc.c tests/host/check.h tests/host/libc_names.h $(wildcard src/libc/common/*.c src/libc/include/*.h src/libc/include/*/*.h) $(B)/host/unit/test_libc Makefile
	$(Q)$(HOSTCC) -O1 -g $(SAN) $(LIBCFLAGS) -nostdinc -isystem src/libc/include -isystem $(shell $(HOSTCC) -print-file-name=include) -include tests/host/libc_names.h -DNO_FILES -Wno-format-security -o $(@:.out=) $< $(filter-out src/libc/common/files.c src/libc/common/pool.c,$(filter src/libc/common/%,$^))
	$(@:.out=) > $@
	$(B)/host/unit/test_libc | grep -v '^files' | diff -u - $@

# ---------------------------------------------------------------- sfd ----
# The single source of every function of our library and devices (amiga-abi
# skill): src/<component>/common/<name>.sfd. sfdc, in the 68k toolchain,
# makes from it at build time what each system needs; never edit those
# files. Only our functions: the open, close and expunge of each system are
# written once in its glue, as sfdc's own versions of them do not compile
# (a stray comma in the prototype of LibInit).
SFDC := $(M68K_TC)/bin/sfdc
GEN   = $(B)/gen
define sfd
$(GEN)/$1_table.h: $2 | $(GEN)
	$(Q)$(SFDC) --quiet --mode=functable --gateprefix=gate_ -o $$@ $$<
$(GEN)/$1_proto.h: $2 | $(GEN)
	$(Q)$(SFDC) --quiet --mode=libproto --libarg=first --libprefix=lib_ -o $$@ $$<
$(GEN)/$1_os3_gates.c: $2 | $(GEN)
	$(Q)$(SFDC) --quiet --mode=gatestubs --libarg=first --gateprefix=gate_ --libprefix=lib_ -o $$@ $$<
$(GEN)/$1_os4_gates.c: $2 $(GEN)/os4/proto/$1.h $(GEN)/os4/clib/$1_protos.h $(GEN)/os4/interfaces/$1.h | $(GEN)
	$(Q)$(SFDC) --quiet --target=ppc-amigaos --mode=gatestubs --libarg=first --gateprefix=gate_ --libprefix=lib_ -o $$@ $$<
$(GEN)/$1_mos_gates.c: $2 | $(GEN)
	$(Q)$(SFDC) --quiet --target=ppc-morphos --mode=gatestubs --libarg=first --gateprefix=gate_ --libprefix=lib_ -o $$@ $$<
$(GEN)/os4/proto/$1.h: $2
	@mkdir -p $$(@D)
	$(Q)$(SFDC) --quiet --target=ppc-amigaos --mode=proto -o $$@ $$<
$(GEN)/os4/clib/$1_protos.h: $2
	@mkdir -p $$(@D)
	$(Q)$(SFDC) --quiet --target=ppc-amigaos --mode=clib -o $$@ $$<
$(GEN)/os4/interfaces/$1.h: $2
	@mkdir -p $$(@D)
	$(Q)$(SFDC) --quiet --target=ppc-amigaos --mode=interface -o $$@ $$<
endef
$(eval $(call sfd,backtosay,src/backtosay/common/backtosay.sfd))
$(eval $(call sfd,translator,src/translator/common/translator.sfd))
$(eval $(call sfd,narrator,src/narrator/common/narrator.sfd))
$(GEN):
	mkdir -p $@
# The 68k callers jump to the offsets of backtosay.h, written by hand.
$(GEN)/lvo.ok: tools/abi/check_lvo.py src/backtosay/common/backtosay.sfd src/backtosay/common/backtosay.h | $(GEN)
	$(Q)python3 $^
	@touch $@

# ----------------------------------------------------------------- os3 ----
# Never -ffast-math: it makes gcc emit fcos and fetox (see docs/espeak-libc.md).
VARIANTS  := O2-soft O2-fpu Os-soft Os-fpu
VARIANT   := $(OPT)-$(if $(filter 1,$(FPU)),fpu,soft)
CPU_soft  := -m68020
# -m68020-60: no fmovecr nor fintrz, which the 68040 and 68060 trap and
# emulate; -mcpu=68020 keeps the libraries of the 68020 with FPU.
CPU_fpu   := -m68020-60 -m68881 -mcpu=68020
LIBS_soft  = -L$(M68K_TC)/m68k-amigaos/libnix/lib/libm020 -L$(M68K_TC)/m68k-amigaos/lib/libm020
LIBS_fpu   = -L$(M68K_TC)/m68k-amigaos/libnix/lib/libm020/libm881 -L$(M68K_TC)/m68k-amigaos/lib/libm020/libm881
cpu        = $(CPU_$(lastword $(subst -, ,$1)))
libs       = $(LIBS_$(lastword $(subst -, ,$1))) $(M68K_LDFLAGS)

# Nothing of the compiler's C library, not even its headers: src/libc.
GCCINC    := $(if $(wildcard $(M68K_CC)),$(shell $(M68K_CC) -print-file-name=include))
OURLIBC    = -nostdinc -isystem src/libc/include -isystem $(GCCINC) -isystem $(M68K_TC)/m68k-amigaos/ndk-include
# $(call link,variant,program,objects): start.c gives arguments and stack.
# With an FPU no object may call a floating point function of libgcc, such as
# the ones from and to long long: they leave the result in another register
# than the one this compiler reads.
M68K_NM   := $(M68K_CC:%gcc=%nm)
nofloatcalls = $(if $(findstring fpu,$1),@for o in $2; do ! $(M68K_NM) -u $$$$o | grep -E '___[a-z]+[sdx]f' || { echo "$$$$o: wrong results with an FPU: see docs/espeak-libc.md" >&2; exit 1; }; done)
define link
$(call nofloatcalls,$1,$3)
	$(Q)$(M68K_CC) $(call cpu,$1) -nostdlib -s -o $2 $(B)/os3/$1/libc3_start.o $3 -lgcc
endef
libcobjects = $(LIBC:%=$1/libc_%.o) $(LIBC3:%=$1/libc3_%.o)

define os3variant
$(call rules,$(B)/os3/$1,$(M68K_CC),-$(firstword $(subst -, ,$1)) $(call cpu,$1) -fomit-frame-pointer -Isrc/engine/os3 $(OURLIBC))
$(B)/os3/$1/libc_%.o: src/libc/common/%.c Makefile | $(B)/os3/$1
	$(Q)$(M68K_CC) -$(firstword $(subst -, ,$1)) $(call cpu,$1) -fomit-frame-pointer $(LIBCFLAGS) $(OURLIBC) -MD -MP -c -o $$@ $$<
$(B)/os3/$1/libc3_%.o: src/libc/os3/%.c Makefile | $(B)/os3/$1
	$(Q)$(M68K_CC) -$(firstword $(subst -, ,$1)) $(call cpu,$1) -fomit-frame-pointer -fno-toplevel-reorder $(LIBCFLAGS) -Isrc/libc/common $(OURLIBC) -MD -MP -c -o $$@ $$<
$(B)/os3/$1/ttsbench: $(B)/os3/$1/libc3_start.o $(call objects,$(B)/os3/$1) $(B)/os3/$1/stubs.o $(B)/os3/$1/ttsbench.o $(call libcobjects,$(B)/os3/$1)
	$(call link,$1,$$@,$$(filter-out %_start.o,$$^))
endef
$(foreach v,$(VARIANTS),$(eval $(call os3variant,$v)))

# The library with the engine, one for each variant, and the device, which has
# nothing to gain from them. AHI's header is not in the NDK. The lists of exec
# look at the same memory as different structures: no strict aliasing.
$(B)/bts_build.h: FORCE
	@mkdir -p $(@D)
	@{ echo "#define BTS_BUILD \"$$(git rev-list --count HEAD)\""; echo "#define BTS_DATE \"$$(git log -1 --format=%cd --date=format:%d.%m.%Y)\""; } > $@.new
	@cmp -s $@.new $@ || cp $@.new $@
MODFLAGS = $(OURWARN) -include $(B)/bts_build.h -fomit-frame-pointer -fno-toplevel-reorder -fno-strict-aliasing -Iinclude -Isrc -Isrc/backtosay/common -Isrc/engine -Isrc/libc/common $(OURLIBC) -idirafter $(M68K_TC)/m68k-amigaos/include
LIBRARY := os3/library os3/paula common/entries common/queue common/speak common/play common/events common/log common/settings
define modules
$(B)/os3/$1/lib_%.o: src/backtosay/%.c $(B)/bts_build.h $(GEN)/backtosay_table.h $(GEN)/backtosay_proto.h $(GEN)/backtosay_os3_gates.c Makefile | $(B)/os3/$1 source
	@mkdir -p $$(@D)
	$(Q)$(M68K_CC) -$(firstword $(subst -, ,$1)) $(call cpu,$1) $$(MODFLAGS) -I$(GEN) -MD -MP -c -o $$@ $$<
-include $(wildcard $(B)/os3/$1/lib_*/*.d)
# log.c writes the time of the build in the debug log: made again with any
# source of the library, it tells apart trial builds of one commit
$(B)/os3/$1/lib_common/log.o: $(wildcard src/backtosay/*/*.c src/backtosay/*/*.h)
$(B)/os3/$1/backtosay.library: $(LIBRARY:%=$(B)/os3/$1/lib_%.o) $(call objects,$(B)/os3/$1) $(call coreobjects,$(B)/os3/$1) $(call libcobjects,$(B)/os3/$1)
	$(call nofloatcalls,$1,$$^)
	$(Q)$(M68K_CC) $(call cpu,$1) -nostdlib -s -o $$@ $$^ -lgcc
endef
$(foreach v,$(VARIANTS),$(eval $(call modules,$v)))
$(B)/os3/narrator.device: src/narrator/os3/device.c src/narrator/common/entries.c src/narrator/common/narrator.c $(wildcard src/narrator/common/*.h src/backtosay/common/backtosay.h src/version.h) $(B)/bts_build.h $(GEN)/narrator_table.h $(GEN)/narrator_proto.h $(GEN)/narrator_os3_gates.c Makefile | $(B)/os3/O2-soft
	$(Q)$(M68K_CC) -O2 $(CPU_soft) $(MODFLAGS) -I$(GEN) -nostdlib -s -o $@ $(filter-out $(GEN)/%,$(filter %.c,$^)) -lgcc
# translator.library: the accent names of src/core, and from our libc only
# the string functions they call (--gc-sections drops the rest).
$(B)/os3/translator.library: src/translator/os3/library.c src/translator/common/entries.c src/translator/common/translator.c src/core/accents.c src/core/effect_names.c src/core/languages.c src/libc/common/string.c $(wildcard src/translator/common/*.h src/core/accents.h src/core/languages.h src/backtosay/common/backtosay.h src/version.h) $(B)/bts_build.h $(GEN)/translator_table.h $(GEN)/translator_proto.h $(GEN)/translator_os3_gates.c Makefile | $(B)/os3/O2-soft
	$(Q)$(M68K_CC) -O2 $(CPU_soft) $(MODFLAGS) -Isrc/translator/common -I$(GEN) -ffunction-sections -nostdlib -s -Wl,--gc-sections -o $@ $(filter-out $(GEN)/%,$(filter %.c,$^)) -lgcc
# Say: a command, no C library (src/say/common/say.c).
$(B)/os3/Say: src/say/os3/start.c src/say/common/say.c src/say/common/speech.c src/say/common/window.c src/gui/common/gui.c src/gui/common/boing.c src/core/languages.c src/core/accents.c src/core/charsets.c src/core/prefs.c src/core/effects.c src/core/effect_names.c src/core/narrator_params.c src/libc/common/string.c src/libc/common/format.c $(wildcard src/say/common/*.h src/gui/common/*.h src/core/*.h src/version.h) $(B)/bts_build.h $(B)/prefs/prefs_strings.h Makefile | $(B)/os3/O2-soft
	$(Q)$(M68K_CC) -Os $(CPU_soft) $(MODFLAGS) -Isrc/core -Isrc/gui/common -Isrc/say/common -I$(B)/prefs -Wno-int-conversion -Wno-pointer-sign -ffunction-sections -nostdlib -s -Wl,--gc-sections -o $@ $(filter %.c,$^) -L$(M68K_TC)/m68k-amigaos/lib -lmui -lamiga -lgcc
# speak-handler: SPEAK:, no C library (src/speak/common/handler.c).
$(B)/os3/speak-handler: src/speak/os3/start.c src/speak/common/handler.c src/say/common/speech.c src/core/speak_stream.c src/core/languages.c src/core/accents.c src/core/effect_names.c src/core/charsets.c src/libc/common/string.c $(wildcard src/speak/common/*.h src/say/common/speech.h src/core/speak_stream.h src/core/languages.h src/core/accents.h src/core/charsets.h src/version.h) $(B)/bts_build.h Makefile | $(B)/os3/O2-soft
	$(Q)$(M68K_CC) -Os $(CPU_soft) $(MODFLAGS) -ffunction-sections -nostdlib -s -Wl,--gc-sections -o $@ $(filter %.c,$^) -lgcc
# BTSCheck: for the installer, what the processor has and the language of
# the Locale. check.c first: the program starts at its first instruction.
# For the 68000: it is the program that must say no on one.
$(B)/os3/BTSCheck: src/installer/os3/check.c src/core/languages.c src/libc/common/string.c src/core/languages.h src/version.h $(B)/bts_build.h Makefile | $(B)/os3/O2-soft
	$(Q)$(M68K_CC) -Os -m68000 $(MODFLAGS) -ffunction-sections -nostdlib -s -Wl,--gc-sections -o $@ $(filter %.c,$^) -lgcc
# The BackToSay preferences: MUI, with the C library of the compiler, since
# it is a program like any other (src/prefs/common/prefs.c). Its strings come
# from src/prefs/catalogs; -Wno-int-conversion because the MUI macros put
# pointers in tag lists, -Wno-pointer-sign because its names are STRPTR.
CATCOMP := python3 tools/catalogs/catcomp.py
PREFS_CD := src/prefs/catalogs/BackToSay.cd
PREFS_LANGUAGES := $(basename $(notdir $(wildcard src/prefs/catalogs/*.ct)))
$(B)/prefs/prefs_strings.h: $(PREFS_CD) tools/catalogs/catcomp.py
	@mkdir -p $(@D)
	$(Q)$(CATCOMP) header $< $@
$(B)/prefs/Catalogs/%/BackToSay.catalog: src/prefs/catalogs/%.ct $(PREFS_CD) tools/catalogs/catcomp.py
	@mkdir -p $(@D)
	$(Q)$(CATCOMP) catalog $(PREFS_CD) $< $@
PREFS_CATALOGS := $(PREFS_LANGUAGES:%=$(B)/prefs/Catalogs/%/BackToSay.catalog)
$(B)/os3/BackToSay: src/prefs/common/prefs.c src/gui/common/gui.c src/core/prefs.c src/core/languages.c src/core/narrator_params.c src/core/effects.c src/core/effect_names.c src/core/debug_log.c $(wildcard src/core/*.h src/gui/common/*.h) src/backtosay/common/backtosay.h src/version.h $(B)/bts_build.h $(B)/prefs/prefs_strings.h Makefile | $(B)/os3/O2-soft
	$(Q)$(M68K_CC) -Os $(CPU_soft) -noixemul -std=gnu99 -Wall -Wextra -Werror -Wno-int-conversion -Wno-pointer-sign -include $(B)/bts_build.h -Iinclude -Isrc -Isrc/core -Isrc/gui/common -Isrc/say/common -Isrc/backtosay/common -I$(B)/prefs -s -o $@ $(filter %.c,$^) $(M68K_TC)/m68k-amigaos/libnix/lib/libm020/swapstack.o $(LIBS_soft) -L$(M68K_TC)/m68k-amigaos/lib -lmui -lamiga
MODULES := $(B)/os3/narrator.device $(B)/os3/translator.library $(B)/os3/Say $(B)/os3/speak-handler $(B)/os3/BackToSay $(PREFS_CATALOGS) $(VARIANTS:%=$(B)/os3/%/backtosay.library)

# gcc 6.5.0b stops with an internal error on this file at -O2 (peephole2 pass).
$(VARIANTS:%=$(B)/os3/%/langopts.o) $(B)/os3/libnix/langopts.o: FILEFLAGS := -fno-peephole2

platform-os3: os3-all
platform-os4: os4
platform-mos:
	@echo "PLATFORM=$(PLATFORM) is not available yet (docs/plan.md, Phase 5)" >&2; exit 1
os3: need-68k $(B)/os3/$(VARIANT)/ttsbench $(B)/os3/$(VARIANT)/backtosay.library $(B)/os3/narrator.device $(B)/os3/translator.library
os3-all: need-68k $(VARIANTS:%=$(B)/os3/%/ttsbench) $(MODULES)
	@ls -l $(VARIANTS:%=$(B)/os3/%/ttsbench) $(MODULES) | awk '{print $$5, $$NF}'

# ----------------------------------------------------------------- os4 ----
# Native PowerPC, which always has an FPU: one build, -O2. Our small C
# library as on OS3, its calls to exec and dos through the interfaces
# (__USE_INLINE__). -fsigned-char: char is signed on the 68k and on Linux,
# where the references are made, unsigned here (docs/espeak-libc.md).
OS4GCCINC := $(if $(wildcard $(OS4_CC)),$(shell $(OS4_CC) -print-file-name=include))
OS4LIBC    = -nostdinc -isystem src/libc/include -isystem $(OS4GCCINC) -isystem $(OS4_SDKINC) -D__USE_INLINE__
OS4FLAGS  := -O2 -fsigned-char
LIBC4     := memory
$(eval $(call rules,$(B)/os4,$(OS4_CC),$(OS4FLAGS) -Isrc/engine/os4 $(OS4LIBC)))
$(B)/os4/libc_%.o: src/libc/common/%.c Makefile | $(B)/os4
	$(Q)$(OS4_CC) $(OS4FLAGS) $(LIBCFLAGS) -Isrc/libc/common $(OS4LIBC) -MD -MP -c -o $@ $<
$(B)/os4/libc4_%.o: src/libc/os4/%.c Makefile | $(B)/os4
	$(Q)$(OS4_CC) $(OS4FLAGS) $(LIBCFLAGS) -Isrc/libc/common $(OS4LIBC) -MD -MP -c -o $@ $<
libc4objects = $(LIBC:%=$1/libc_%.o) $(LIBC4:%=$1/libc4_%.o)
# start.c first: _start is where the program begins. Not stripped: the
# symbols help to read a crash on the X5000.
$(B)/os4/ttsbench: $(B)/os4/libc4_start.o $(call objects,$(B)/os4) $(B)/os4/stubs.o $(B)/os4/ttsbench.o $(call libc4objects,$(B)/os4)
	$(Q)$(OS4_CC) -nostdlib -nostartfiles -o $@ $^ -lgcc
# backtosay.library: the same parts as on OS3, with the glue of OS4
# (interfaces and 68k entry points from backtosay.sfd). Old timeval names in
# timer.device requests, as on OS3. Not stripped, as ttsbench.
OS4LIBRARY := os4/library $(filter-out os3/%,$(LIBRARY))
OS4MODFLAGS = $(OURWARN) -Wno-pointer-sign -include $(B)/bts_build.h -fno-strict-aliasing -D__USE_OLD_TIMEVAL__ -Iinclude -Isrc -Isrc/backtosay/common -Isrc/engine -Isrc/engine/os4 -Isrc/libc/common -I$(GEN) -I$(GEN)/os4 $(OS4LIBC)
$(B)/os4/lib_%.o: src/backtosay/%.c $(B)/bts_build.h $(GEN)/backtosay_table.h $(GEN)/backtosay_proto.h $(GEN)/backtosay_os4_gates.c Makefile | $(B)/os4 source
	@mkdir -p $(@D)
	$(Q)$(OS4_CC) $(OS4FLAGS) $(OS4MODFLAGS) -MD -MP -c -o $@ $<
-include $(wildcard $(B)/os4/lib_*/*.d)
$(B)/os4/backtosay.library: $(OS4LIBRARY:%=$(B)/os4/lib_%.o) $(call objects,$(B)/os4) $(call coreobjects,$(B)/os4) $(call libc4objects,$(B)/os4)
	$(Q)$(OS4_CC) -nostdlib -nostartfiles -o $@ $^ -lgcc
# narrator.device and translator.library: small, no C library but the
# string functions of translator.library, as on OS3. Their glue for OS4
# keeps the 68k vectors of the old programs.
OS4DEVFLAGS = $(OS4FLAGS) $(OS4MODFLAGS) -ffunction-sections -nostdlib -nostartfiles -Wl,--gc-sections
$(B)/os4/narrator.device: src/narrator/os4/device.c src/narrator/common/entries.c src/narrator/common/narrator.c $(wildcard src/narrator/common/*.h src/backtosay/common/backtosay.h src/version.h) $(B)/bts_build.h $(GEN)/narrator_proto.h $(GEN)/os4/interfaces/backtosay.h Makefile | $(B)/os4
	$(Q)$(OS4_CC) $(OS4DEVFLAGS) -o $@ $(filter-out $(GEN)/%,$(filter %.c,$^)) -lgcc
$(B)/os4/translator.library: src/translator/os4/library.c src/translator/common/entries.c src/translator/common/translator.c src/core/accents.c src/core/effect_names.c src/core/languages.c src/libc/common/string.c $(wildcard src/translator/common/*.h src/core/accents.h src/core/languages.h src/backtosay/common/backtosay.h src/version.h) $(B)/bts_build.h $(GEN)/translator_table.h $(GEN)/translator_proto.h $(GEN)/translator_os4_gates.c $(GEN)/os4/interfaces/backtosay.h Makefile | $(B)/os4
	$(Q)$(OS4_CC) $(OS4DEVFLAGS) -Isrc/translator/common -o $@ $(filter-out $(GEN)/%,$(filter %.c,$^)) -lgcc
# Say and speak-handler: the same sources as on OS3, no C library, with
# the start of OS4 (src/say/os4, src/speak/os4). MUI from its SDK, next to
# the native one of OS4; -Wno-int-conversion as on OS3, for the pointers
# in the tag lists of MUI.
OS4MUI = -isystem $(OS4_SDKINC)/../../MUI/C/include
OS4SAYSRC := src/say/os4/start.c src/say/common/say.c src/say/common/speech.c src/say/common/window.c src/gui/common/gui.c src/gui/common/boing.c src/core/languages.c src/core/accents.c src/core/charsets.c src/core/prefs.c src/core/effects.c src/core/effect_names.c src/core/narrator_params.c src/libc/common/string.c src/libc/common/format.c
$(B)/os4/Say: $(OS4SAYSRC) $(wildcard src/say/common/*.h src/gui/common/*.h src/core/*.h src/version.h) $(B)/bts_build.h $(B)/prefs/prefs_strings.h $(GEN)/os4/interfaces/backtosay.h $(GEN)/os4/interfaces/translator.h Makefile | $(B)/os4
	$(Q)$(OS4_CC) $(OS4DEVFLAGS) $(OS4MUI) -Isrc/core -Isrc/gui/common -Isrc/say/common -I$(B)/prefs -Wno-int-conversion -o $@ $(OS4SAYSRC) -lgcc
OS4SPEAKSRC := src/speak/os4/start.c src/speak/common/handler.c src/say/common/speech.c src/core/speak_stream.c src/core/languages.c src/core/accents.c src/core/effect_names.c src/core/charsets.c src/libc/common/string.c
$(B)/os4/speak-handler: $(OS4SPEAKSRC) $(wildcard src/speak/common/*.h src/say/common/speech.h src/core/*.h src/version.h) $(B)/bts_build.h $(GEN)/os4/interfaces/translator.h Makefile | $(B)/os4
	$(Q)$(OS4_CC) $(OS4DEVFLAGS) -o $@ $(OS4SPEAKSRC) -lgcc
# The BackToSay preferences: a program like any other, on clib4 as the
# rule of OS4 allows (libnix on OS3), with the same sources. Not stripped.
OS4PREFSSRC := src/prefs/common/prefs.c src/gui/common/gui.c src/gui/common/boing.c src/core/prefs.c src/core/languages.c src/core/narrator_params.c src/core/effects.c src/core/effect_names.c src/core/debug_log.c
$(B)/os4/BackToSay: $(OS4PREFSSRC) $(wildcard src/core/*.h src/gui/common/*.h src/say/common/exec_calls.h) src/backtosay/common/backtosay.h src/version.h $(B)/bts_build.h $(B)/prefs/prefs_strings.h $(GEN)/os4/interfaces/backtosay.h Makefile | $(B)/os4
	$(Q)$(OS4_CC) -mcrt=clib4 -O2 -std=gnu99 -Wall -Wextra -Werror -Wno-int-conversion -Wno-pointer-sign -D__USE_INLINE__ -include $(B)/bts_build.h -Iinclude -Isrc -Isrc/core -Isrc/gui/common -Isrc/say/common -Isrc/backtosay/common -I$(B)/prefs -I$(GEN)/os4 $(OS4MUI) -o $@ $(OS4PREFSSRC)
OS4MODULES := $(B)/os4/backtosay.library $(B)/os4/narrator.device $(B)/os4/translator.library $(B)/os4/Say $(B)/os4/speak-handler $(B)/os4/BackToSay
os4: need-os4 $(B)/os4/ttsbench $(OS4MODULES)
	@ls -l $(B)/os4/ttsbench $(OS4MODULES) | awk '{print $$5, $$NF}'

# ----------------------------------------------------------------- mos ----
# Native PowerPC on MorphOS, with an FPU as on OS4: one build, -O2, our small
# C library calling exec and dos as on OS3 (src/libc/mos). The loader starts
# at __start, the first function of the first object: -fno-toplevel-reorder
# keeps it there. -fsigned-char as on OS4. -G 0 and -fno-common: every
# variable in .data or .bss, which backtosay.library copies and clears at
# each start of its worker (src/backtosay/mos/library.c).
MOSGCCINC := $(if $(wildcard $(MOS_CC)),$(shell $(MOS_CC) -print-file-name=include))
MOSLIBC    = -nostdinc -isystem src/libc/include -isystem $(MOSGCCINC) -isystem $(MOS_TC)/os-include
MOSFLAGS  := -O2 -fsigned-char -noixemul -G 0 -fno-common
LIBCM     := memory
$(eval $(call rules,$(B)/mos,$(MOS_CC),$(MOSFLAGS) -Isrc/engine/mos $(MOSLIBC)))
$(B)/mos/libc_%.o: src/libc/common/%.c Makefile | $(B)/mos
	$(Q)$(MOS_CC) $(MOSFLAGS) $(LIBCFLAGS) -Isrc/libc/common $(MOSLIBC) -MD -MP -c -o $@ $<
$(B)/mos/libcm_%.o: src/libc/mos/%.c Makefile | $(B)/mos
	$(Q)$(MOS_CC) $(MOSFLAGS) -fno-toplevel-reorder $(LIBCFLAGS) -Isrc/libc/common $(MOSLIBC) -MD -MP -c -o $@ $<
libcmobjects = $(LIBC:%=$1/libc_%.o) $(LIBCM:%=$1/libcm_%.o)
# start.c first. Not stripped, as on OS4: the symbols help to read a crash.
$(B)/mos/ttsbench: $(B)/mos/libcm_start.o $(call objects,$(B)/mos) $(B)/mos/stubs.o $(B)/mos/ttsbench.o $(call libcmobjects,$(B)/mos)
	$(Q)$(MOS_CC) -noixemul -nostdlib -nostartfiles -o $@ $^ -lgcc
# backtosay.library: the same parts as on OS3, with the glue of MorphOS
# (one table of native gates from backtosay.sfd, which the 68k callers
# reach through the emulation). Not stripped, as ttsbench.
MOSLIBRARY := mos/library $(filter-out os3/%,$(LIBRARY))
MOSMODFLAGS = $(OURWARN) -Wno-pointer-sign -include $(B)/bts_build.h -fno-toplevel-reorder -fno-strict-aliasing -Iinclude -Isrc -Isrc/backtosay/common -Isrc/engine -Isrc/engine/mos -Isrc/libc/common -I$(GEN) $(MOSLIBC)
$(B)/mos/lib_%.o: src/backtosay/%.c $(B)/bts_build.h $(GEN)/backtosay_table.h $(GEN)/backtosay_proto.h $(GEN)/backtosay_mos_gates.c Makefile | $(B)/mos source
	@mkdir -p $(@D)
	$(Q)$(MOS_CC) $(MOSFLAGS) $(MOSMODFLAGS) -MD -MP -c -o $@ $<
-include $(wildcard $(B)/mos/lib_*/*.d)
$(B)/mos/backtosay.library: $(MOSLIBRARY:%=$(B)/mos/lib_%.o) $(call objects,$(B)/mos) $(call coreobjects,$(B)/mos) $(call libcmobjects,$(B)/mos)
	$(Q)$(MOS_CC) -noixemul -nostdlib -nostartfiles -o $@ $^ -lgcc
	$(Q)! $(MOS_TC)/bin/ppc-morphos-readelf -S $@ | grep -E ' \.s(data|bss) ' || { echo "$@: small data left: see MOSFLAGS" >&2; rm -f $@; exit 1; }
	$(Q)$(MOS_TC)/bin/ppc-morphos-readelf -s $@ | grep -cE ': 00000000 +4 OBJECT +LOCAL +DEFAULT +[0-9]+ bss_first$$' >/dev/null || { echo "$@: bss_first is not the start of .bss" >&2; rm -f $@; exit 1; }
# narrator.device and translator.library: small, no C library but the
# string functions of translator.library, as on OS3; the glue of MorphOS
# keeps one table for the old 68k programs and the native ones.
MOSDEVFLAGS = $(MOSFLAGS) $(MOSMODFLAGS) -ffunction-sections -nostdlib -nostartfiles -Wl,--gc-sections
$(B)/mos/narrator.device: src/narrator/mos/device.c src/narrator/common/entries.c src/narrator/common/narrator.c $(wildcard src/narrator/common/*.h src/backtosay/common/backtosay.h src/version.h) $(B)/bts_build.h $(GEN)/narrator_table.h $(GEN)/narrator_proto.h $(GEN)/narrator_mos_gates.c Makefile | $(B)/mos
	$(Q)$(MOS_CC) $(MOSDEVFLAGS) -o $@ $(filter-out $(GEN)/%,$(filter %.c,$^)) -lgcc
$(B)/mos/translator.library: src/translator/mos/library.c src/translator/common/entries.c src/translator/common/translator.c src/core/accents.c src/core/effect_names.c src/core/languages.c src/libc/common/string.c $(wildcard src/translator/common/*.h src/core/accents.h src/core/languages.h src/backtosay/common/backtosay.h src/version.h) $(B)/bts_build.h $(GEN)/translator_table.h $(GEN)/translator_proto.h $(GEN)/translator_mos_gates.c Makefile | $(B)/mos
	$(Q)$(MOS_CC) $(MOSDEVFLAGS) -Isrc/translator/common -o $@ $(filter-out $(GEN)/%,$(filter %.c,$^)) -lgcc
# Say and speak-handler: the same sources as on OS3, no C library, with
# the start of MorphOS (src/say/mos, src/speak/mos). -Wno-int-conversion as
# on OS3, for the pointers in the tag lists of MUI. The calls with a
# variable number of arguments (MUI_NewObject, DoMethod...) come from the
# stubs of the SDK, libaboxstubs and libabox, which are no C library.
MOSSAYSRC := src/say/mos/start.c src/say/common/say.c src/say/common/speech.c src/say/common/window.c src/gui/common/gui.c src/gui/common/boing.c src/core/languages.c src/core/accents.c src/core/charsets.c src/core/prefs.c src/core/effects.c src/core/effect_names.c src/core/narrator_params.c src/libc/common/string.c src/libc/common/format.c
$(B)/mos/Say: $(MOSSAYSRC) $(wildcard src/say/common/*.h src/gui/common/*.h src/core/*.h src/version.h) $(B)/bts_build.h $(B)/prefs/prefs_strings.h Makefile | $(B)/mos
	$(Q)$(MOS_CC) $(MOSDEVFLAGS) -Isrc/core -Isrc/gui/common -Isrc/say/common -I$(B)/prefs -Wno-int-conversion -o $@ $(MOSSAYSRC) -laboxstubs -labox -lgcc
MOSSPEAKSRC := src/speak/mos/start.c src/speak/common/handler.c src/say/common/speech.c src/core/speak_stream.c src/core/languages.c src/core/accents.c src/core/effect_names.c src/core/charsets.c src/libc/common/string.c
$(B)/mos/speak-handler: $(MOSSPEAKSRC) $(wildcard src/speak/common/*.h src/say/common/speech.h src/core/*.h src/version.h) $(B)/bts_build.h Makefile | $(B)/mos
	$(Q)$(MOS_CC) $(MOSDEVFLAGS) -o $@ $(MOSSPEAKSRC) -lgcc
# The BackToSay preferences: a program like any other, on the libnix of
# the compiler, as on OS3, with the same sources. Not stripped.
MOSPREFSSRC := src/prefs/common/prefs.c src/gui/common/gui.c src/gui/common/boing.c src/core/prefs.c src/core/languages.c src/core/narrator_params.c src/core/effects.c src/core/effect_names.c src/core/debug_log.c
$(B)/mos/BackToSay: $(MOSPREFSSRC) $(wildcard src/core/*.h src/gui/common/*.h src/say/common/exec_calls.h) src/backtosay/common/backtosay.h src/version.h $(B)/bts_build.h $(B)/prefs/prefs_strings.h Makefile | $(B)/mos
	$(Q)$(MOS_CC) -noixemul -O2 -std=gnu99 -Wall -Wextra -Werror -Wno-int-conversion -Wno-pointer-sign -include $(B)/bts_build.h -Iinclude -Isrc -Isrc/core -Isrc/gui/common -Isrc/say/common -Isrc/backtosay/common -I$(B)/prefs -o $@ $(MOSPREFSSRC) -laboxstubs -labox
MOSMODULES := $(B)/mos/backtosay.library $(B)/mos/narrator.device $(B)/mos/translator.library $(B)/mos/Say $(B)/mos/speak-handler $(B)/mos/BackToSay
# Each file must carry __abox__ as a variable: with the bare symbol of the
# linker MorphOS starts it through ppc.library, without its command line.
mos: need-mos $(B)/mos/ttsbench $(MOSMODULES)
	$(Q)for f in $(B)/mos/ttsbench $(filter-out %.catalog,$(MOSMODULES)); do \
	  $(MOS_TC)/bin/ppc-morphos-readelf -s $$f | grep -cE ' 4 OBJECT +GLOBAL +DEFAULT +ABS __abox__$$' >/dev/null || \
	  { echo "$$f: __abox__ is not a variable (src/say/mos/start.c)" >&2; exit 1; }; done
	@ls -l $(B)/mos/ttsbench $(MOSMODULES) | awk '{print $$5, $$NF}'

# -------------------------------------------------------- vamos (68k) ----
# $(call vrun,cpu,volume definitions[,stack KB]): vamos has an FPU only with the
# 68040. Our programs get the 4 KB of a real Shell, so a stack that is not
# enlarged fails here and not on the Amiga; the upstream compiler needs 256.
vrun = $(VAMOS) -q -C $1 -H disable -m 16384 -s $(or $3,4) $2 --
vcpu = $(if $(findstring fpu,$1),68040,68020)

# The compiler of the voice data writes files and parses options: it stays on
# the C library of the compiler (libnix), with its own objects.
$(eval $(call rules,$(B)/os3/libnix,$(M68K_CC),-O2 $(CPU_soft) -noixemul -fomit-frame-pointer -Isrc/engine/os3))
$(B)/os3/libnix/espeak-ng: $(call objects,$(B)/os3/libnix) $(call compobjects,$(B)/os3/libnix) tools/bench/os3_compat.c
	$(Q)$(M68K_CC) -O2 $(CPU_soft) -noixemul -s -o $@ $^ $(LIBS_soft) $(M68K_LDFLAGS) -lm

# Big-endian voice data for 68k and PPC, made on Linux. Phoneme tables and
# spectra have a byte order, set by ESPEAK_DATA_BYTE_ORDER in our fork.
# Dictionaries have none: the ones made for Linux are used.
BE := $(abspath $(B)/$(DATA_BE))
$(B)/tool/compiledata_be.o: $(LIB)/compiledata.c src/engine/config.h Makefile | $(B)/tool source
	$(Q)$(HOSTCC) -O2 $(ECFLAGS) -DESPEAK_DATA_BYTE_ORDER=BIG_ENDIAN -MD -MP -c -o $@ $<
$(B)/tool/espeak-ng-be: $(call objects,$(B)/tool) $(subst /compiledata.o,/compiledata_be.o,$(call compobjects,$(B)/tool))
	$(Q)$(HOSTCC) -o $@ $^ -lm

$(B)/$(DATA_BE)/.phonemes: $(B)/data-config $(COMP:%=$(LIB)/%.c) | $(B)/tool/espeak-ng-be
	@grep -q ESPEAK_DATA_BYTE_ORDER $(LIB)/compiledata.c || { echo "'$(ESPEAK_SRC)' cannot write big-endian data: use the backtosay branch of our fork" >&2; exit 1; }
	mkdir -p $(BE)/espeak-ng-data/voices
	cp -r $(ESPEAK_SRC)/phsource $(BE)/
	cp -r $(ESPEAK_SRC)/espeak-ng-data/voices/'!v' $(BE)/espeak-ng-data/voices/
	@# only our languages: espeak-ng reads every voice file it finds
	cd $(ESPEAK_SRC)/espeak-ng-data && for l in $(LANGS); do \
	  find lang -type f \( -name "$$l" -o -name "$$l-*" \) -print0 | xargs -0 cp --parents -t $(BE)/espeak-ng-data/; done
	cd $(BE)/phsource && $(abspath $(B)/tool/espeak-ng-be) --path=.. --compile-intonations
	cd $(BE)/phsource && $(abspath $(B)/tool/espeak-ng-be) --path=.. --compile-phonemes
	for f in $(PHON); do test -s $(BE)/espeak-ng-data/$$f; done
	touch $@
# The language packs (src/core/languages.h): the dictionary, and a small
# file in Languages/ that the preferences read, with the version of the
# engine the dictionary was built with.
ENGINE_VERSION := espeak-ng $(shell sed -n 's/^ *VERSION \([0-9.]*\).*/\1/p' $(ESPEAK_SRC)/CMakeLists.txt | head -n 1) $(shell git -C $(ESPEAK_SRC) rev-parse --short=8 HEAD 2>/dev/null)
$(B)/$(DATA_BE)/.ready: $(B)/$(DATA_BE)/.phonemes $(LANGS:%=$(B)/$(DATA_LE)/espeak-ng-data/%_dict) $(VOICES:%=data/voices/%) $(LANGS:%=data/languages/%.txt) tools/languages/make_pack.py
	cp $(LANGS:%=$(B)/$(DATA_LE)/espeak-ng-data/%_dict) $(BE)/espeak-ng-data/
	cp $(VOICES:%=data/voices/%) '$(BE)/espeak-ng-data/voices/!v/'
	mkdir -p $(BE)/Languages
	for l in $(LANGS); do python3 tools/languages/make_pack.py data/languages/$$l.txt $(BE)/Languages/$$l "$(ENGINE_VERSION)" || exit 1; done
	touch $@
data-os3: $(B)/$(DATA_BE)/.ready

# Proof of the big-endian data: the 68k compiler, which writes its own byte
# order, must give the same files. Slow (two minutes), so not part of check:
# run it at every espeak-update.
NATIVE := $(abspath $(B)/data-native)
check-data: $(B)/$(DATA_BE)/.ready $(B)/os3/libnix/espeak-ng need-vamos
	mkdir -p $(NATIVE)/espeak-ng-data
	cp -r $(ESPEAK_SRC)/phsource $(NATIVE)/
	cp -r $(BE)/espeak-ng-data/lang $(BE)/espeak-ng-data/voices $(NATIVE)/espeak-ng-data/
	cd $(NATIVE)/phsource && $(call vrun,68020,-V bts:$(NATIVE),256) $(abspath $(B)/os3/libnix/espeak-ng) --path=bts:espeak-ng-data --compile-intonations
	cd $(NATIVE)/phsource && $(call vrun,68020,-V bts:$(NATIVE),256) $(abspath $(B)/os3/libnix/espeak-ng) --path=bts:espeak-ng-data --compile-phonemes=bts:phsource
	for f in $(PHON); do cmp $(BE)/espeak-ng-data/$$f $(NATIVE)/espeak-ng-data/$$f; done
	@echo "check-data: passed"

# Phonemes: every text, 68020 without FPU. Audio: every kind of voice
# (plain, our two, breath, Klatt) on the four variants, against Linux.
AUDIO := en en+bts-male en+bts-female en+f5 en+klatt4
$(B)/vamos/ref:
	mkdir -p $@
$(B)/vamos/phonemes-%.ok: tests/texts/%.txt $(B)/host/phonemes/%.txt $(B)/os3/O2-soft/ttsbench $(B)/$(DATA_BE)/.ready | $(B)/vamos/ref need-vamos
	$(call vrun,68020,-V bts:$(BE)) $(B)/os3/O2-soft/ttsbench -d bts:espeak-ng-data -v $(call voice_of,$*) -f $< -p > $(@:.ok=.txt)
	diff -u $(B)/host/phonemes/$*.txt $(@:.ok=.txt)
	touch $@
$(B)/vamos/ref/%.wav: tests/texts/en-medium.txt $(B)/host/ttsbench $(B)/$(DATA_LE)/.ready | $(B)/vamos/ref
	$(B)/host/ttsbench -d $(B)/$(DATA_LE) -v $* -f $< -w $@ > /dev/null

define audio
$(B)/vamos/$1-$2.ok: $(B)/vamos/ref/$2.wav $(B)/os3/$1/ttsbench $(B)/$(DATA_BE)/.ready tests/vamos/wavcmp.py | need-vamos
	$(call vrun,$(call vcpu,$1),-V bts:$(BE) -V out:$(abspath $(B)/vamos)) $(B)/os3/$1/ttsbench -d bts:espeak-ng-data -v $2 -f tests/texts/en-medium.txt -l $1 -w out:$1-$2.wav > $$(@:.ok=.csv)
	python3 tests/vamos/wavcmp.py $$< $$(@:.ok=.wav) $(if $(findstring fpu,$1),32,0)
	touch $$@
endef
$(foreach v,$(VARIANTS),$(foreach a,$(AUDIO),$(eval $(call audio,$v,$a))))

# vamos with the tasks and the pools that 68k devices need.
VAMOS_TASKS = $(dir $(VAMOS))python tests/compat/vamos_tasks.py -q -C 68020 -m 8192 -s 64
O := $(B)/oracle

# The tests of tests/host once more, on 68k: they must print the same lines.
UNITS := $(UNIT:tests/host/%.c=%)
define unit68k
$(B)/os3/$1/$2: tests/host/$2.c tests/host/check.h tests/vamos/unit_main.c $(call objects,$(B)/os3/$1) $(call coreobjects,$(B)/os3/$1) $(call libcobjects,$(B)/os3/$1) $(B)/os3/$1/libc3_start.o Makefile
	$(Q)$(M68K_CC) -O2 $(call cpu,$1) $(OURWARN) $(OURLIBC) -Dmain=test_main -DTESTS_DIR='"project:tests"' -DDATA_DIR='"bts:espeak-ng-data"' -c -o $$@.o $$<
	$(Q)$(M68K_CC) -O2 $(call cpu,$1) $(OURWARN) -Isrc/libc/common $(OURLIBC) -c -o $$@-main.o tests/vamos/unit_main.c
	$(call link,$1,$$@,$$@-main.o $$@.o $$(filter-out %_start.o,$$(filter %.o,$$^)))
$(B)/vamos/unit-$1-$2.ok: $(B)/os3/$1/$2 $(B)/host/unit/$2.ok $(B)/$(DATA_BE)/.ready | $(B)/vamos/ref need-vamos
	$(call vrun,$(call vcpu,$1),-V bts:$(BE) -V project:$(CURDIR)) $$< > $$(@:.ok=.log) 2>&1 || { tail -n 20 $$(@:.ok=.log); exit 1; }
	grep -v '^stack used:' $$(@:.ok=.log) > $$(@:.ok=.out)
	diff -u $(B)/host/unit/$2.out $$(@:.ok=.out)
	touch $$@
endef
$(foreach v,$(VARIANTS),$(foreach u,$(UNITS),$(eval $(call unit68k,$v,$u))))
test-vamos-unit: need-68k need-vamos $(foreach v,$(VARIANTS),$(UNITS:%=$(B)/vamos/unit-$v-%.ok))
	@sed -n 's/^stack used: //p' $(B)/vamos/unit-*.log | sort -n | tail -n 1 | sed 's/^/test-vamos-unit: passed, stack used at most /'

# Our narrator.device, with the library where AmigaOS looks for it. While it
# speaks: every variant. Its answers, to the questions of make oracle: the ones
# of 37.7, except the lines in OURS: the shapes (tests/host checks them), the
# lengths of a request that no program should have (NAR-053) and the length of
# the speech, which must be within 10% (NAR-070).
OURS := ^(version|voice: rate|mouth \[|old mouths: write (7[2-9]|8[0-6]|9|100)|sex [23]:|open unit 1:)
LENGTHS := ^voice: rate
define device
$(B)/os3/$1/Libs/backtosay.library: $(B)/os3/$1/backtosay.library
	mkdir -p $$(@D)
	ln -sfn $(BE) $$(@D)/BackToSay
	cp $$< $$@
ours-$1 = timeout 300 $(VAMOS_TASKS:68020=$(call vcpu,$1)) -V org:$(B)/os3 -a LIBS:org:$1/Libs --
$(B)/vamos/device-$1.ok: $(O)/test_narrator $(B)/os3/narrator.device $(B)/os3/$1/Libs/backtosay.library $(B)/$(DATA_BE)/.ready | $(B)/vamos/ref need-vamos
	$$(ours-$1) $$< org:narrator.device < /dev/null > $$(@:.ok=.out) 2> $$(@:.ok=.log) || { cat $$(@:.ok=.out); tail -n 5 $$(@:.ok=.log); exit 1; }
	touch $$@
endef
$(foreach v,$(VARIANTS),$(eval $(call device,$v)))
$(B)/vamos/answers.ok: $(O)/narrator_oracle $(B)/os3/narrator.device $(B)/os3/O2-soft/Libs/backtosay.library $(B)/$(DATA_BE)/.ready tests/compat/expected/narrator-37.7.txt | $(B)/vamos/ref need-vamos
	$(ours-O2-soft) $< org:narrator.device < /dev/null > $(@:.ok=.out) 2> $(@:.ok=.log) || { tail -n 5 $(@:.ok=.log); exit 1; }
	diff -u <(grep -vE '$(OURS)' tests/compat/expected/narrator-37.7.txt) <(grep -vE '^#|$(OURS)' $(@:.ok=.out))
	paste <(grep '$(LENGTHS)' tests/compat/expected/narrator-37.7.txt) <(grep '$(LENGTHS)' $(@:.ok=.out)) | \
	    awk '{ d = $$11 / $$5; n++; if (d < 0.9 || d > 1.1) { print; bad = 1 } } END { exit bad || n != 10 }'
	touch $@
# Our translator.library: the answers of 37.1, except the phonemes (lines that
# start with "text", TRN-004) and with no writing outside the buffer (TRN-006).
TRN_OURS := ^(version|text|bug)
define translator
$(B)/vamos/translator-$1.ok: $(O)/translator_oracle $(B)/os3/translator.library $(B)/os3/$1/Libs/backtosay.library $(B)/$(DATA_BE)/.ready tests/compat/expected/translator-37.1.txt | $(B)/vamos/ref need-vamos
	$$(ours-$1) $$< org:translator.library < /dev/null > $$(@:.ok=.out) 2> $$(@:.ok=.log) || { tail -n 5 $$(@:.ok=.log); exit 1; }
	diff -u <(grep -vE '$(TRN_OURS)' tests/compat/expected/translator-37.1.txt) <(grep -vE '^#|$(TRN_OURS)' $$(@:.ok=.out))
	! grep '^bug' $$(@:.ok=.out)
	touch $$@
endef
$(foreach v,$(VARIANTS),$(eval $(call translator,$v)))
# Our Say, with the fake narrator and translator of say_oracle.c: the answers
# of 37.4, and ours where they differ on purpose.
$(B)/vamos/say.ok: $(O)/say_oracle $(B)/os3/Say tests/compat/expected/say-37.4.txt tests/compat/expected/say-ours.txt | need-vamos
	$(call say_files,$(B)/vamos/say-files)
	timeout 120 $(VAMOS_TASKS) -V org:$(B)/os3 -V files:$(B)/vamos/say-files -- $< org:Say files: < /dev/null > $(@:.ok=.out) 2> $(@:.ok=.log) || { tail -n 5 $(@:.ok=.log); exit 1; }
	diff -u <($(SAY_SAME) tests/compat/expected/say-37.4.txt) <($(SAY_NORM) $(@:.ok=.out) | $(SAY_SAME))
	diff -u tests/compat/expected/say-ours.txt <($(SAY_NORM) $(@:.ok=.out) | $(SAY_OURS))
	touch $@
# Our speak-handler, with the same fakes (speak_oracle.c): the answers of
# 37.4, and ours where they differ on purpose. Ours opens the library and
# the device after the startup, 37.4 before (SPK-001): those lines are
# compared without their place.
SPK_ORDER := grep -vE '^  open (translator.library version 0|narrator.device unit 0 flags 0)$$'

$(B)/vamos/speak.ok: $(O)/speak_oracle $(B)/os3/speak-handler tests/compat/expected/speak-37.4.txt tests/compat/expected/speak-ours.txt | need-vamos
	timeout 300 $(VAMOS_TASKS) -V org:$(B)/os3 -- $< org:speak-handler < /dev/null > $(@:.ok=.out) 2> $(@:.ok=.log) || { tail -n 5 $(@:.ok=.log); exit 1; }
	diff -u <($(SAY_SAME) tests/compat/expected/speak-37.4.txt | $(SPK_ORDER)) <($(SAY_SAME) $(@:.ok=.out) | $(SPK_ORDER))
	diff -u tests/compat/expected/speak-ours.txt <($(SAY_OURS) $(@:.ok=.out))
	touch $@
# The debug log (src/core/debug_log.h): ENV:BackToSay/Debug turns it on, as
# the preferences write it, the tests of our narrator.device pass the same
# with it on, and the texts are in it only with TEXT.
LOGDIR = $(B)/vamos/log
LOGRUN = timeout 300 $(VAMOS_TASKS) -V org:$(B)/os3 -a LIBS:org:O2-soft/Libs -V envvol:$(LOGDIR)/env -a ENV:envvol: -V out:$(LOGDIR)/out --
LOGSET = printf '%s\n' > $(LOGDIR)/env/BackToSay/Debug
$(B)/vamos/log.ok: $(O)/test_narrator $(B)/os3/narrator.device $(B)/os3/O2-soft/Libs/backtosay.library $(B)/$(DATA_BE)/.ready | $(B)/vamos/ref need-vamos
	rm -rf $(LOGDIR) && mkdir -p $(LOGDIR)/env/BackToSay $(LOGDIR)/out
	$(LOGSET) 'FILE="out:text.log" SIZE=262144 TEXT'
	$(LOGRUN) $< org:narrator.device < /dev/null > $(LOGDIR)/text.out 2> $(LOGDIR)/text.vlog || { tail -n 5 $(LOGDIR)/text.out; exit 1; }
	for line in 'debug log on' 'Kickstart' 'worker started' 'write 1 from "test_narrator"' 'rate 150 pitch 110' 'write 1 done: 0 ok' 'CMD_STOP' 'AbortIO of a CMD_WRITE' 'IOERR_ABORTED' 'Translate from' 'DHIHS IHZ' 'open by' 'close by' 'worker ends'; do \
		grep -qF "$$line" $(LOGDIR)/out/text.log || { echo "log: no \"$$line\"" >&2; exit 1; }; done
	$(LOGSET) 'FILE=out:plain.log'
	$(LOGRUN) $< org:narrator.device < /dev/null > $(LOGDIR)/plain.out 2> $(LOGDIR)/plain.vlog || { tail -n 5 $(LOGDIR)/plain.out; exit 1; }
	grep -qF 'TEXT is off' $(LOGDIR)/out/plain.log
	! grep -F 'DHIHS' $(LOGDIR)/out/plain.log
	$(LOGSET) 'FILE=out:small.log SIZE=16384 TEXT'
	$(LOGRUN) $< org:narrator.device < /dev/null > $(LOGDIR)/small.out 2> $(LOGDIR)/small.vlog || { tail -n 5 $(LOGDIR)/small.out; exit 1; }
	test -s $(LOGDIR)/out/small.log.old && test $$(stat -c %s $(LOGDIR)/out/small.log) -le 16384 && test $$(stat -c %s $(LOGDIR)/out/small.log.old) -le 16384
	rm $(LOGDIR)/env/BackToSay/Debug
	$(LOGRUN) $< org:narrator.device < /dev/null > $(LOGDIR)/off.out 2> $(LOGDIR)/off.vlog || { tail -n 5 $(LOGDIR)/off.out; exit 1; }
	test "$$(ls $(LOGDIR)/out)" = "$$(printf 'plain.log\nsmall.log\nsmall.log.old\ntext.log')"
	touch $@
# The preferences (src/core/prefs.h, NAR-075, NAR-087): read by the worker,
# with the AHI unit they name. Their effect on the voice is checked by
# tests/host/test_prefs.c; here what keeps the sound passes the tests.
PREFDIR = $(B)/vamos/prefs
$(B)/vamos/prefs.ok: $(O)/test_narrator $(B)/os3/narrator.device $(B)/os3/O2-soft/Libs/backtosay.library $(B)/$(DATA_BE)/.ready | $(B)/vamos/ref need-vamos
	rm -rf $(PREFDIR) && mkdir -p $(PREFDIR)/env/BackToSay $(PREFDIR)/out
	printf 'FILE="out:prefs.log"\n' > $(PREFDIR)/env/BackToSay/Debug
	printf '# test\nVOICE=MALE\nRATE=150\nPITCH=NATURAL\nVOLUME=100\nAHIUNIT=2\nFACTORY=OFF\n' > $(PREFDIR)/env/BackToSay/BackToSay.prefs
	timeout 300 $(VAMOS_TASKS) -V org:$(B)/os3 -a LIBS:org:O2-soft/Libs -V envvol:$(PREFDIR)/env -a ENV:envvol: -V out:$(PREFDIR)/out -- $< org:narrator.device < /dev/null > $(PREFDIR)/test.out 2> $(PREFDIR)/test.vlog || { tail -n 5 $(PREFDIR)/test.out; exit 1; }
	grep -qF 'preferences: voice system-male, rate 150, pitch 0 (natural), volume 100%, AHI unit 2, factory requests keep their own values' $(PREFDIR)/out/prefs.log
	grep -qF 'opened, unit 2,' $(PREFDIR)/out/prefs.log
	! grep -F 'unit 0,' $(PREFDIR)/out/prefs.log
	touch $@
# audio.device instead of AHI (NAR-090), with the audio.device of
# fake_paula.h: the same sound in 8 bits, the channels of the masks.
PAULADIR = $(B)/vamos/paula
$(B)/vamos/paula.ok: $(O)/test_paula $(B)/os3/narrator.device $(B)/os3/O2-soft/Libs/backtosay.library $(B)/$(DATA_BE)/.ready | $(B)/vamos/ref need-vamos
	rm -rf $(PAULADIR) && mkdir -p $(PAULADIR)/env/BackToSay $(PAULADIR)/out
	printf 'FILE="out:paula.log"\n' > $(PAULADIR)/env/BackToSay/Debug
	timeout 300 $(VAMOS_TASKS) -V org:$(B)/os3 -a LIBS:org:O2-soft/Libs -V envvol:$(PAULADIR)/env -a ENV:envvol: -V out:$(PAULADIR)/out -- $< org:narrator.device < /dev/null > $(PAULADIR)/test.out 2> $(PAULADIR)/test.vlog || { cat $(PAULADIR)/test.out; tail -n 5 $(PAULADIR)/test.vlog; exit 1; }
	grep -qF 'audio.device 37.0 opened, channels 3, period 160, priority 5' $(PAULADIR)/out/paula.log
	touch $@
# Unit 1 says the sample of every pack in its language (U1-003); without
# the Polish dictionary, Polish is spoken in English (U1-004). Devitt's
# functions of translator.library, and unit 0 saying the text it kept
# (TRN-016 to TRN-021).
LANGDIR = $(B)/vamos/languages
LANGRUN = timeout 600 $(VAMOS_TASKS) -V envvol:$(LANGDIR)/env -a ENV:envvol: -V out:$(LANGDIR)/out
$(B)/vamos/languages.ok: $(O)/test_text $(O)/test_accents $(B)/os3/narrator.device $(B)/os3/translator.library $(B)/os3/O2-soft/Libs/backtosay.library $(B)/$(DATA_BE)/.ready | need-vamos
	rm -rf $(LANGDIR) && mkdir -p $(LANGDIR)/env/BackToSay $(LANGDIR)/out $(LANGDIR)/nopl/BackToSay/espeak-ng-data
	printf 'FILE="out:all.log"\n' > $(LANGDIR)/env/BackToSay/Debug
	$(LANGRUN) -V org:$(B)/os3 -a LIBS:org:O2-soft/Libs -- $< org:narrator.device $(LANGS) < /dev/null > $(LANGDIR)/all.out 2> $(LANGDIR)/all.vlog || { cat $(LANGDIR)/all.out; exit 1; }
	for l in $(LANGS); do grep -q "^$$l: error 0" $(LANGDIR)/all.out || exit 1; done
	! grep -F 'so in English' $(LANGDIR)/out/all.log
	for p in gmw/en roa/it roa/fr gmw/de roa/es grk/el zlw/pl; do grep -qF "voice $$p+bts-male loaded" $(LANGDIR)/out/all.log || exit 1; done
	printf 'FILE="out:accents.log"\n' > $(LANGDIR)/env/BackToSay/Debug
	$(LANGRUN) -V org:$(B)/os3 -a LIBS:org:O2-soft/Libs -- $(O)/test_accents org:narrator.device org:translator.library < /dev/null > $(LANGDIR)/accents.out 2> $(LANGDIR)/accents.vlog || { cat $(LANGDIR)/accents.out; exit 1; }
	grep -qF 'the text of a Translate()' $(LANGDIR)/out/accents.log
	cp $(B)/os3/O2-soft/backtosay.library $(LANGDIR)/nopl/
	cd $(BE) && cp -r Languages $(abspath $(LANGDIR))/nopl/BackToSay/ && cp -r espeak-ng-data/lang espeak-ng-data/voices $(PHON:%=espeak-ng-data/%) $(patsubst %,espeak-ng-data/%_dict,$(filter-out pl,$(LANGS))) $(abspath $(LANGDIR))/nopl/BackToSay/espeak-ng-data/
	printf 'FILE="out:nopl.log"\n' > $(LANGDIR)/env/BackToSay/Debug
	$(LANGRUN) -V org:$(B)/os3 -V nopl:$(LANGDIR)/nopl -a LIBS:nopl: -- $< org:narrator.device pl < /dev/null > $(LANGDIR)/nopl.out 2> $(LANGDIR)/nopl.vlog || { cat $(LANGDIR)/nopl.out; exit 1; }
	grep -qF 'no dictionary for pl' $(LANGDIR)/out/nopl.log
	grep -q '^pl: error 0, [0-9]\{5\} ms' $(LANGDIR)/nopl.out
	grep -qF 'so in English' $(LANGDIR)/out/nopl.log
	@cat $(LANGDIR)/all.out
	touch $@
# BTSCheck as the Installer runs it: no 68020, the FPU, and AHI, which vamos
# has not (the Installer then warns, and on AmigaOS 3 offers audio.device)
$(B)/vamos/btscheck.ok: $(B)/os3/BTSCheck | need-vamos
	$(Q)mkdir -p $(@D)
	$(Q)rc=0; $(VAMOS) -q -C 68000 $< >/dev/null || rc=$$?; test $$rc = 20
	$(Q)rc=0; $(VAMOS) -q -C 68020 $< >/dev/null || rc=$$?; test $$rc = 0
	$(Q)rc=0; $(VAMOS) -q -C 68020 $< AHI >/dev/null || rc=$$?; test $$rc = 10
	$(Q)rc=0; $(VAMOS) -q -C 68020 $< LANGUAGE >/dev/null || rc=$$?; test $$rc = 0
	$(Q)touch $@
test-vamos-device: need-68k need-vamos $(B)/vamos/btscheck.ok $(VARIANTS:%=$(B)/vamos/device-%.ok) $(B)/vamos/answers.ok $(VARIANTS:%=$(B)/vamos/translator-%.ok) $(B)/vamos/say.ok $(B)/vamos/speak.ok $(B)/vamos/log.ok $(B)/vamos/prefs.ok $(B)/vamos/paula.ok $(B)/vamos/languages.ok
	@echo "test-vamos-device: passed ($(words $(VARIANTS)) variants; $$(grep -cvE '^#|$(OURS)' $(B)/vamos/answers.out) answers as narrator 37.7, $$(grep -cvE '^#|$(TRN_OURS)' $(B)/vamos/translator-O2-soft.out) as translator 37.1, $$(grep -c '^== ' $(B)/vamos/say.out) questions to Say as 37.4, $$(grep -c '^== ' $(B)/vamos/speak.out) to SPEAK: as 37.4)"

test-vamos: need-68k need-vamos test-vamos-unit test-vamos-device $(TEXTS:%=$(B)/vamos/phonemes-%.ok) $(foreach v,$(VARIANTS),$(AUDIO:%=$(B)/vamos/$v-%.ok))
	@echo "test-vamos: passed ($(words $(TEXTS)) texts in $(words $(LANGS)) languages, $(words $(VARIANTS)) variants)"

# -------------------------------------------------------------- oracle ----
# The same questions to the original Commodore files, read where they are and
# never copied. ORACLE, in local.mk, lists them as KIND:VERSION:FILE. The
# answers must be those in tests/compat/expected, which the contract cites.
$(O):
	mkdir -p $@
ASKERS := $(patsubst %.c,$(O)/%,$(notdir $(wildcard tests/compat/*.c)))
$(ASKERS): $(O)/%: tests/compat/%.c
$(O)/test_narrator: tests/vamos/test_narrator.c
$(O)/test_text: tests/vamos/test_text.c
$(O)/test_accents: tests/vamos/test_accents.c
$(O)/test_paula: tests/vamos/test_paula.c
$(ASKERS) $(O)/test_narrator $(O)/test_text $(O)/test_accents $(O)/test_paula: $(wildcard tests/compat/*.h) Makefile $(B)/os3/O2-soft/ttsbench | $(O)
	$(Q)$(M68K_CC) $(CPU_soft) -noixemul -O2 -Wall -Wno-pointer-sign -Iinclude -s -o $@ $(filter %.c,$^) $(call libs,O2-soft)
# The same programs for 68000, for the drawer of MorphOS: its emulation
# misreads at least one 68020 form that gcc writes, an operand in memory
# indirect followed by a displacement (move.l ([bd],od),d16(An) stopped
# narrator_oracle with an illegal instruction in the middle of it), and
# the 68000 has none of those forms. Step 5 keeps the Say of OS3 as it
# ships.
O68 := $(O)/m68000
$(O68):
	mkdir -p $@
$(O68)/%: tests/compat/%.c $(wildcard tests/compat/*.h) Makefile | $(O68)
	$(Q)$(M68K_CC) -m68000 -noixemul -O2 -Wall -Wno-pointer-sign -Iinclude -s -o $@ $< $(M68K_LDFLAGS)
	$(Q)! $(M68K_CC:%gcc=%objdump) -d $@ | grep -q '(\[' || { echo "$@: memory indirect left" >&2; rm -f $@; exit 1; }
# Say: its own messages become "(message)", so that no text of the original
# enters the repository and ours may say it in other words (SAY-011). Lines
# of "==~" questions have intended differences: ours are in say-ours.txt.
SAY_NORM := sed -E '/^(==|  |end)/!s/.*/  (message)/'
SAY_SAME := awk '/^==~/ { skip = 1; next } /^==/ { skip = 0 } !skip'
SAY_OURS := awk '/^==~/ { f = 1 } /^(== |end)/ { f = 0 } f'
say_files = rm -rf $1 && mkdir -p $1
define original
oracle: $(O)/$1-$2.ok
.PHONY: $(O)/$1-$2.ok
$(O)/$1-$2.ok: $(O)/$1_oracle need-vamos
	@test -f '$3' || { echo "original not found: $3" >&2; exit 1; }
	$(if $(filter say,$1),$(call say_files,$(O)/say-files))
	timeout 120 $(VAMOS_TASKS) -V org:$(dir $3) $(if $(filter say,$1),-V files:$(O)/say-files) -- $(O)/$1_oracle org:$(notdir $3) $(if $(filter say,$1),files:) < /dev/null > $(O)/$1-$2.out 2> $(O)/$1-$2.log || { tail -n 5 $(O)/$1-$2.log >&2; exit 1; }
	grep -v '^#' $(O)/$1-$2.out $(if $(filter say,$1),| $(SAY_NORM)) > $(O)/$1-$2.txt
	diff -u tests/compat/expected/$1-$2.txt $(O)/$1-$2.txt
$(if $(filter narrator,$1),
oracle: $(O)/timing-$2.ok
.PHONY: $(O)/timing-$2.ok
$(O)/timing-$2.ok: $(O)/narrator_timing need-vamos
	timeout 120 $(VAMOS_TASKS) -V org:$(dir $3) -- $(O)/narrator_timing org:$(notdir $3) $2 -vamos < /dev/null > $(O)/timing-$2.txt 2> $(O)/timing-$2.log
	grep -q '^end' $(O)/timing-$2.txt)
endef
$(foreach o,$(ORACLE),$(eval $(call original,$(word 1,$(subst :, ,$o)),$(word 2,$(subst :, ,$o)),$(word 3,$(subst :, ,$o)))))
oracle: need-68k
	@test -n '$(ORACLE)' || { echo "set ORACLE in local.mk: KIND:VERSION:FILE of the original files" >&2; exit 1; }
	@echo "oracle: passed ($(words $(ORACLE)) original files)"

# The native narrator.device, translator.library and backtosay.library on
# the X5000, in build/try-os4: the 68k oracle programs ask them through
# their 68k vectors (not test_narrator: its fake AHI and timer.device go
# into the lists of the system), ttsbench-os4 measures the native engine, and
# our Say for OS3 speaks, then the native Say and speak-handler (mounted as
# BTSPEAK:, tools/try/MountList) give the return codes of
# tests/compat/expected/native-os4.txt. tools/try/RunTryOS4 writes the
# results to files;
# with the drawer back here, try-os4-results compares them as the vamos
# tests do.
TRY4 := $(B)/try-os4
try-os4: need-68k need-os4 $(OS4MODULES) $(B)/os4/ttsbench $(O)/narrator_oracle $(O)/translator_oracle $(O)/narrator_timing $(B)/os3/Say $(B)/$(DATA_BE)/.ready $(PREFS_CATALOGS) $(GUIDE_LANGUAGES:%=$(B)/guide/%.guide)
	mkdir -p $(TRY4)/Devs $(TRY4)/Libs $(TRY4)/Data/BackToSay/espeak-ng-data
	cp $(B)/os4/narrator.device $(TRY4)/Devs/
	cp $(B)/os4/translator.library $(B)/os4/backtosay.library $(TRY4)/Libs/
	cp -r $(BE)/espeak-ng-data/lang $(BE)/espeak-ng-data/voices $(PHON:%=$(BE)/espeak-ng-data/%) $(LANGS:%=$(BE)/espeak-ng-data/%_dict) $(TRY4)/Data/BackToSay/espeak-ng-data/
	cp -r $(BE)/Languages $(TRY4)/Data/BackToSay/
	cp $(B)/os4/ttsbench $(TRY4)/ttsbench-os4
	cp $(O)/narrator_oracle $(O)/translator_oracle $(O)/narrator_timing $(B)/os3/Say $(TRY4)/
	cp $(B)/os4/Say $(TRY4)/Say-os4
	mkdir -p $(TRY4)/L
	cp $(B)/os4/speak-handler $(TRY4)/L/
	cp tests/texts/en-medium.txt tools/try/RunTryOS4 tools/try/MountList tools/try/say-input.txt $(TRY4)/
	@# the windows: the preferences, their catalogs in PROGDIR:Catalogs, the
	@# manuals for HELP: and the logo of the About, as make dist puts them
	cp $(B)/os4/BackToSay $(TRY4)/
	cp $(OS4_SDK)/clib4/clib4.library $(TRY4)/Libs/ # the preferences need it
	cp $(GUI_IMAGES) $(TRY4)/Data/BackToSay/
	for ct in $(PREFS_LANGUAGES); do \
	  name=$$(sed -n 's/^## language //p' src/prefs/catalogs/$$ct.ct | iconv -f UTF-8 -t LATIN1) && \
	  mkdir -p "$(TRY4)/Catalogs/$$name" && \
	  cp $(B)/prefs/Catalogs/$$ct/BackToSay.catalog "$(TRY4)/Catalogs/$$name/" || exit 1; \
	done
	for g in $(GUIDE_LANGUAGES); do \
	  if [ $$g = english ]; then name=english; else \
	  name=$$(sed -n 's/^## language //p' src/prefs/catalogs/$$g.ct | iconv -f UTF-8 -t LATIN1); fi && \
	  mkdir -p "$(TRY4)/Help/$$name" && \
	  cp $(B)/guide/$$g.guide "$(TRY4)/Help/$$name/BackToSay.guide" || exit 1; \
	done
	@echo "On the X5000: CD to the drawer try-os4, then Execute RunTryOS4"
try-os4-results:
	@test -f $(TRY4)/results-os4.txt || { echo "no $(TRY4)/results-os4.txt: run RunTryOS4 on the X5000 first" >&2; exit 1; }
	cat $(TRY4)/results-os4.txt
	diff -u <(grep -vE '$(OURS)' tests/compat/expected/narrator-37.7.txt) <(tr -d '\r' < $(TRY4)/answers-os4.txt | grep -vE '^#|$(OURS)')
	diff -u <(grep -vE '$(TRN_OURS)' tests/compat/expected/translator-37.1.txt) <(tr -d '\r' < $(TRY4)/translator-os4.txt | grep -vE '^#|$(TRN_OURS)')
	! grep '^bug' $(TRY4)/translator-os4.txt
	diff -u tests/compat/expected/native-os4.txt <(tr -d '\r' < $(TRY4)/native-os4.txt)
	@echo "try-os4-results: the 68k programs get the answers of AmigaOS 3; native Say and SPEAK: as expected"
# The same drawer for MorphOS, in build/try-mos, made with the same steps
# by tools/try/RunTryMOS, with the 68k test programs built for 68000
# ($(O68));
# the native Say and speak-handler give the return codes of the same
# tests/compat/expected/native-os4.txt.
TRYM := $(B)/try-mos
try-mos: need-68k need-mos $(MOSMODULES) $(B)/mos/ttsbench $(O68)/narrator_oracle $(O68)/translator_oracle $(O68)/narrator_timing $(B)/os3/Say $(B)/$(DATA_BE)/.ready $(PREFS_CATALOGS) $(GUIDE_LANGUAGES:%=$(B)/guide/%.guide)
	mkdir -p $(TRYM)/Devs $(TRYM)/Libs $(TRYM)/Data/BackToSay/espeak-ng-data
	cp $(B)/mos/narrator.device $(TRYM)/Devs/
	cp $(B)/mos/translator.library $(B)/mos/backtosay.library $(TRYM)/Libs/
	cp -r $(BE)/espeak-ng-data/lang $(BE)/espeak-ng-data/voices $(PHON:%=$(BE)/espeak-ng-data/%) $(LANGS:%=$(BE)/espeak-ng-data/%_dict) $(TRYM)/Data/BackToSay/espeak-ng-data/
	cp -r $(BE)/Languages $(TRYM)/Data/BackToSay/
	cp $(B)/mos/ttsbench $(TRYM)/ttsbench-mos
	cp $(O68)/narrator_oracle $(O68)/translator_oracle $(O68)/narrator_timing $(B)/os3/Say $(TRYM)/
	cp $(B)/mos/Say $(TRYM)/Say-mos
	mkdir -p $(TRYM)/L
	cp $(B)/mos/speak-handler $(TRYM)/L/
	cp tests/texts/en-medium.txt tools/try/RunTryMOS tools/try/WindowsMOS tools/try/CommandsMOS tools/try/commands.txt tools/try/MountList tools/try/say-input.txt $(TRYM)/
	@# the windows: the preferences, their catalogs in PROGDIR:Catalogs, the
	@# manuals for HELP: and the logo of the About, as make dist puts them
	cp $(B)/mos/BackToSay $(TRYM)/
	cp $(GUI_IMAGES) $(TRYM)/Data/BackToSay/
	for ct in $(PREFS_LANGUAGES); do \
	  name=$$(sed -n 's/^## language //p' src/prefs/catalogs/$$ct.ct | iconv -f UTF-8 -t LATIN1) && \
	  mkdir -p "$(TRYM)/Catalogs/$$name" && \
	  cp $(B)/prefs/Catalogs/$$ct/BackToSay.catalog "$(TRYM)/Catalogs/$$name/" || exit 1; \
	done
	for g in $(GUIDE_LANGUAGES); do \
	  if [ $$g = english ]; then name=english; else \
	  name=$$(sed -n 's/^## language //p' src/prefs/catalogs/$$g.ct | iconv -f UTF-8 -t LATIN1); fi && \
	  mkdir -p "$(TRYM)/Help/$$name" && \
	  cp $(B)/guide/$$g.guide "$(TRYM)/Help/$$name/BackToSay.guide" || exit 1; \
	done
	@echo "On MorphOS: CD to the drawer try-mos, then Execute RunTryMOS"
try-mos-results:
	@test -f $(TRYM)/results-mos.txt || { echo "no $(TRYM)/results-mos.txt: run RunTryMOS on MorphOS first" >&2; exit 1; }
	cat $(TRYM)/results-mos.txt
	diff -u <(grep -vE '$(OURS)' tests/compat/expected/narrator-37.7.txt) <(tr -d '\r' < $(TRYM)/answers-mos.txt | grep -vE '^#|$(OURS)')
	diff -u <(grep -vE '$(TRN_OURS)' tests/compat/expected/translator-37.1.txt) <(tr -d '\r' < $(TRYM)/translator-mos.txt | grep -vE '^#|$(TRN_OURS)')
	! grep '^bug' $(TRYM)/translator-mos.txt
	diff -u tests/compat/expected/native-os4.txt <(tr -d '\r' < $(TRYM)/native-mos.txt)
	@echo "try-mos-results: on MorphOS the 68k programs get the answers of AmigaOS 3; native Say and SPEAK: as expected"

# Our narrator.device on an Amiga with AHI, in build/try: its timing, the speed
# of its voices and the original Say, if SAY in local.mk names the drawer that
# has its Utilities and Libs, with an Amiga path.
TRY := $(B)/try
try: need-68k $(MODULES) $(O)/narrator_timing $(B)/os3/O2-soft/ttsbench $(B)/$(DATA_BE)/.ready $(B)/os3/BackToSay $(PREFS_CATALOGS)
	rm -rf $(TRY)/Libs $(TRY)/LibsFPU
	mkdir -p $(TRY)/Devs $(TRY)/Data/BackToSay/espeak-ng-data $(TRY)/Libs $(TRY)/LibsFPU
	cp $(B)/os3/narrator.device $(TRY)/Devs/
	cp $(B)/os3/translator.library $(TRY)/Libs/
	cp $(B)/os3/translator.library $(TRY)/LibsFPU/
	cp $(B)/os3/Say $(TRY)/
	cp $(B)/os3/O2-soft/backtosay.library $(TRY)/Libs/
	cp $(B)/os3/O2-fpu/backtosay.library $(TRY)/LibsFPU/
	cp -r $(BE)/espeak-ng-data/lang $(BE)/espeak-ng-data/voices $(PHON:%=$(BE)/espeak-ng-data/%) $(LANGS:%=$(BE)/espeak-ng-data/%_dict) $(TRY)/Data/BackToSay/espeak-ng-data/
	cp -r $(BE)/Languages $(TRY)/Data/BackToSay/
	cp $(O)/narrator_timing $(TRY)/
	cp $(B)/os3/O2-soft/ttsbench $(TRY)/ttsbench-O2-soft
	cp $(B)/os3/O2-fpu/ttsbench $(TRY)/ttsbench-O2-fpu
	cp tests/texts/en-medium.txt $(TRY)/
	sed 's|@SAY@|$(SAY)|g; s|@LIBS@|Libs|g; s|@BUILD@|O2-soft|g' tools/try/RunTry.in > $(TRY)/RunTry
	sed 's|@SAY@|$(SAY)|g; s|@LIBS@|LibsFPU|g; s|@BUILD@|O2-fpu|g' tools/try/RunTry.in > $(TRY)/RunTryFPU
	@# the preferences, for their Output (NAR-090), with their catalogs
	cp $(B)/os3/BackToSay $(TRY)/
	cp $(GUI_IMAGES) $(TRY)/Data/BackToSay/
	for ct in $(PREFS_LANGUAGES); do \
	  name=$$(sed -n 's/^## language //p' src/prefs/catalogs/$$ct.ct | iconv -f UTF-8 -t LATIN1) && \
	  mkdir -p "$(TRY)/Catalogs/$$name" && \
	  cp $(B)/prefs/Catalogs/$$ct/BackToSay.catalog "$(TRY)/Catalogs/$$name/" || exit 1; \
	done
	sed 's|@LIBS@|Libs|g; s|@BUILD@|O2-soft|g; s|@FPU@||g' tools/try/RunPaula.in > $(TRY)/RunPaula
	sed 's|@LIBS@|LibsFPU|g; s|@BUILD@|O2-fpu|g; s|@FPU@|FPU|g' tools/try/RunPaula.in > $(TRY)/RunPaulaFPU
	sed 's|@LIBS@|Libs|g; s|@BUILD@|O2-soft|g; s|@FPU@||g' tools/try/UpdateInstalled.in > $(TRY)/UpdateInstalled
	sed 's|@LIBS@|LibsFPU|g; s|@BUILD@|O2-fpu|g; s|@FPU@|FPU|g' tools/try/UpdateInstalled.in > $(TRY)/UpdateInstalledFPU
	cp tools/try/RestoreInstalled $(TRY)/
	sed 's|@LIBS@|Libs|g' tools/try/PrefsPaula.in > $(TRY)/PrefsPaula
	! grep -n '@[A-Z]*@' $(TRY)/RunTry $(TRY)/RunTryFPU $(TRY)/RunPaula $(TRY)/RunPaulaFPU $(TRY)/PrefsPaula $(TRY)/UpdateInstalled $(TRY)/UpdateInstalledFPU
	@echo "On the Amiga: CD to $(TRY), then Execute RunTry (or RunTryFPU); audio.device: RunPaula (or RunPaulaFPU)"

# The questions about time need a real Amiga, or Amiberry: a drawer with the
# program and a script. TIMING, in local.mk, lists VERSION=FILE as the Amiga
# sees it; the originals stay where they are.
timing: need-68k $(O)/narrator_timing
	@test -n '$(TIMING)' || { echo "set TIMING in local.mk: VERSION=FILE of the original narrators, with Amiga paths" >&2; exit 1; }
	mkdir -p $(B)/timing
	cp $(O)/narrator_timing $(B)/timing/
	{ echo 'FailAt 21'; $(foreach t,$(TIMING),$(call timing_lines,$(firstword $(subst =, ,$t)),$(lastword $(subst =, ,$t)));) echo 'Echo "Finished. The results are in this drawer."'; } > $(B)/timing/RunTiming
	@echo "On the Amiga: CD to $(B)/timing, then Execute RunTiming"
timing_lines = echo 'Echo "narrator $1: it speaks for about two minutes"'; echo 'Avail >NIL: FLUSH'; echo 'narrator_timing >timing-$1.txt $2 $1'; echo 'Type timing-$1.txt'

# --------------------------------------------------------------- bench ----
# Real measurements need an Amiga: this only fills the drawer to run there.
# Times measured in vamos, or in Amiberry with cpu_speed=max, describe the PC.
KIT := $(B)/bench
$(B)/os3/cpuspeed: tools/bench/cpuspeed.c Makefile | $(B)/os3/O2-soft/ttsbench
	$(Q)$(M68K_CC) $(CPU_soft) -noixemul -O2 -Wall -Wextra -s -o $@ $< $(call libs,O2-soft)
bench: need-68k $(B)/os3/cpuspeed $(VARIANTS:%=$(B)/os3/%/ttsbench) $(B)/$(DATA_BE)/.ready
	mkdir -p $(KIT)/texts $(KIT)/espeak-ng-data
	$(foreach v,$(VARIANTS),cp $(B)/os3/$v/ttsbench $(KIT)/ttsbench-$v;)
	cp -r $(BE)/espeak-ng-data/lang $(BE)/espeak-ng-data/voices $(KIT)/espeak-ng-data/
	cp $(PHON:%=$(BE)/espeak-ng-data/%) $(LANGS:%=$(BE)/espeak-ng-data/%_dict) $(KIT)/espeak-ng-data/
	cp $(TEXTS:%=tests/texts/%.txt) $(KIT)/texts/
	cp $(B)/os3/cpuspeed tools/bench/RunBench tools/bench/RunBenchFPU $(KIT)/
	@du -sh $(KIT); echo "On the Amiga: CD to this drawer, then Execute RunBench (or RunBenchFPU)"
# The same drawer for the X5000: native ttsbench and its script, made from
# RunBenchFPU (tools/bench/ppcscript.sh), so that the results line up.
bench-os4: bench need-os4 $(B)/os4/ttsbench tools/bench/ppcscript.sh
	cp $(B)/os4/ttsbench $(KIT)/ttsbench-os4
	sh tools/bench/ppcscript.sh tools/bench/RunBenchFPU > $(KIT)/RunBenchOS4
	@du -sh $(KIT); echo "On the X5000: CD to this drawer, then Execute RunBenchOS4"
# And for MorphOS (the Mac mini), from the same script.
bench-mos: bench need-mos $(B)/mos/ttsbench tools/bench/ppcscript.sh
	cp $(B)/mos/ttsbench $(KIT)/ttsbench-mos
	sh tools/bench/ppcscript.sh tools/bench/RunBenchFPU mos MorphOS > $(KIT)/RunBenchMOS
	@du -sh $(KIT); echo "On MorphOS: CD to this drawer, then Execute RunBenchMOS"

# ---------------------------------------------------------------- dist ----
# The archive. Only from a tree with nothing left to commit, except logs/;
# DIRTY=1 builds it anyway, as a trial. The name has the build number
# (BackToSay_45.1-build57.lha), but RELEASE=1 gives that of a public release,
# BackToSay_45.1.lha, from which Easy2Install reads the version
# (docs/plan.md, Distribution), and its readme for Aminet next to it.
# dist-src: the sources of the same commit with espeak-ng (GPL), apart.
VERSION := $(shell sed -n 's/^\#define BTS_VERSION \([0-9]*\)$$/\1/p' src/version.h).$(shell sed -n 's/^\#define BTS_REVISION \([0-9]*\)$$/\1/p' src/version.h)
# The pictures of the About window, next to the voice data: the logo of
# the author, and the AISS icons (Martin Merz) and that of Ko-fi, as in VFM.
GUI_IMAGES := src/gui/images/VagaPPC.iff src/gui/images/mail.png src/gui/images/kofi.png src/gui/images/emoticon_boing.png
DIST := $(B)/dist
# The manual, from Markdown (.claude/rules/help.md): one per language of
# docs/guide, in the drawer of HELP: named as its catalog drawer.
GUIDE_LANGUAGES := $(basename $(notdir $(wildcard docs/guide/*.md)))
GUIDE_VERSION = $(VERSION) ($(shell date +%d.%m.%Y))
# the Amiga set of a guide: that of its catalog (codeset 5 Polish, 10 Greek)
guide_set = $(if $(filter 5,$(call ct_codeset,$1)),iso-8859-2,$(if $(filter 10,$(call ct_codeset,$1)),iso-8859-7,latin-1))
ct_codeset = $(if $(wildcard src/prefs/catalogs/$1.ct),$(shell sed -n 's/^\#\# codeset //p' src/prefs/catalogs/$1.ct))
$(B)/guide/%.guide: docs/guide/%.md tools/guide/md2guide.py
	@mkdir -p $(@D)
	$(Q)python3 tools/guide/md2guide.py $< $@ "$(GUIDE_VERSION)" "$(call guide_set,$*)"
guides: $(GUIDE_LANGUAGES:%=$(B)/guide/%.guide)
# The preferences file with the default values, for the installer: written
# on Linux by the code the library reads it with.
DEFAULT_PREFS_SRC := tools/install/default_prefs.c src/core/prefs.c src/core/effect_names.c src/core/languages.c src/core/narrator_params.c
$(B)/host/default_prefs: $(DEFAULT_PREFS_SRC) $(wildcard src/core/*.h)
	@mkdir -p $(@D)
	$(Q)$(CC) -std=c99 -Wall -Wextra -Werror -o $@ $(DEFAULT_PREFS_SRC) -lm
dist: need-68k need-os4 need-mos $(MODULES) $(OS4MODULES) mos $(B)/os3/BTSCheck $(B)/$(DATA_BE)/.ready $(B)/host/default_prefs guides
	@test -n '$(DIRTY)' || test -z "$$(git status --porcelain | grep -v '^?? logs/$$')" || { echo "dist: commit first (or DIRTY=1 for a trial)" >&2; exit 1; }
	@command -v lha >/dev/null || { echo "dist: lha not found" >&2; exit 1; }
	$(eval BUILDNUM := $(shell git rev-list --count HEAD))
	$(eval NAME := $(VERSION)$(if $(RELEASE),,-build$(BUILDNUM)))
	@test -z '$(RELEASE)' || test -z '$(DIRTY)' || { echo "dist: RELEASE=1 only from a clean tree" >&2; exit 1; }
	rm -rf $(DIST) && mkdir -p $(DIST)/BackToSay/Files/Devs $(DIST)/BackToSay/Files/Libs/BackToSay/espeak-ng-data $(DIST)/BackToSay/Files/LibsFPU $(DIST)/BackToSay/Files/Utilities $(DIST)/BackToSay/Files/C
	cp $(B)/os3/narrator.device $(DIST)/BackToSay/Files/Devs/
	cp $(B)/os3/translator.library $(B)/os3/O2-soft/backtosay.library $(DIST)/BackToSay/Files/Libs/
	cp $(B)/os3/O2-fpu/backtosay.library $(DIST)/BackToSay/Files/LibsFPU/
	cp -r $(BE)/espeak-ng-data/lang $(BE)/espeak-ng-data/voices $(PHON:%=$(BE)/espeak-ng-data/%) $(LANGS:%=$(BE)/espeak-ng-data/%_dict) $(DIST)/BackToSay/Files/Libs/BackToSay/espeak-ng-data/
	cp -r $(BE)/Languages $(DIST)/BackToSay/Files/Libs/BackToSay/
	cp $(GUI_IMAGES) $(DIST)/BackToSay/Files/Libs/BackToSay/ # the logo and the icons of the About
	cp $(B)/os3/Say $(DIST)/BackToSay/Files/Utilities/
	mkdir -p $(DIST)/BackToSay/Files/L $(DIST)/BackToSay/Files/DOSDrivers
	cp $(B)/os3/speak-handler $(DIST)/BackToSay/Files/L/
	cp tools/install/SPEAK $(DIST)/BackToSay/Files/DOSDrivers/
	mkdir -p $(DIST)/BackToSay/Files/Prefs
	cp $(B)/os3/BackToSay $(DIST)/BackToSay/Files/Prefs/
	mkdir -p $(DIST)/BackToSay/Files/Env
	$(B)/host/default_prefs > $(DIST)/BackToSay/Files/Env/BackToSay.prefs
	@# each catalog in the drawer of the name locale.library looks for, the
	@# "## language" of its .ct, in Latin-1 as on the Amiga (français)
	for ct in $(PREFS_LANGUAGES); do \
	  name=$$(sed -n 's/^## language //p' src/prefs/catalogs/$$ct.ct | iconv -f UTF-8 -t LATIN1) && \
	  mkdir -p "$(DIST)/BackToSay/Files/Catalogs/$$name" && \
	  cp $(B)/prefs/Catalogs/$$ct/BackToSay.catalog "$(DIST)/BackToSay/Files/Catalogs/$$name/" || exit 1; \
	done
	@# the manuals: english as it is, the others in the drawer of their
	@# catalog (italiano)
	for g in $(GUIDE_LANGUAGES); do \
	  if [ $$g = english ]; then name=english; else \
	  name=$$(sed -n 's/^## language //p' src/prefs/catalogs/$$g.ct | iconv -f UTF-8 -t LATIN1); fi && \
	  mkdir -p "$(DIST)/BackToSay/Files/Help/$$name" && \
	  cp $(B)/guide/$$g.guide "$(DIST)/BackToSay/Files/Help/$$name/BackToSay.guide" || exit 1; \
	done
	mkdir -p $(DIST)/BackToSay/Developer/include/devices
	cp include/devices/narrator_bts.h $(DIST)/BackToSay/Developer/include/devices/
	cp $(B)/os3/BTSCheck $(DIST)/BackToSay/Files/C/
	@# AmigaOS 4: the native files, which the installer takes in place of
	@# those above; the voice data, catalogs and manuals are the same.
	@# clib4.library for the preferences, with its licences (BSD: they go
	@# with the binary).
	mkdir -p $(DIST)/BackToSay/Files/OS4/Devs $(DIST)/BackToSay/Files/OS4/Libs $(DIST)/BackToSay/Files/OS4/Utilities $(DIST)/BackToSay/Files/OS4/L $(DIST)/BackToSay/Files/OS4/Prefs $(DIST)/BackToSay/Licenses/clib4
	cp $(B)/os4/narrator.device $(DIST)/BackToSay/Files/OS4/Devs/
	cp $(B)/os4/translator.library $(B)/os4/backtosay.library $(OS4_SDK)/clib4/clib4.library $(DIST)/BackToSay/Files/OS4/Libs/
	cp $(B)/os4/Say $(DIST)/BackToSay/Files/OS4/Utilities/
	cp $(B)/os4/speak-handler $(DIST)/BackToSay/Files/OS4/L/
	cp $(B)/os4/BackToSay $(DIST)/BackToSay/Files/OS4/Prefs/
	cp $(OS4_SDK)/clib4/LICENSE $(OS4_SDK)/clib4/LICENSE-GPL $(OS4_SDK)/clib4/LICENSE-OPENLIBM $(DIST)/BackToSay/Licenses/clib4/
	@# MorphOS: the native files in Files/MOS, as those of AmigaOS 4.
	@# Stripped, keeping __abox__ and __start, without which MorphOS does
	@# not start them as native (.claude/rules/mos.md); then the check of
	@# make mos again, on the stripped files.
	mkdir -p $(DIST)/BackToSay/Files/MOS/Devs $(DIST)/BackToSay/Files/MOS/Libs $(DIST)/BackToSay/Files/MOS/Utilities $(DIST)/BackToSay/Files/MOS/L $(DIST)/BackToSay/Files/MOS/Prefs
	cp $(B)/mos/narrator.device $(DIST)/BackToSay/Files/MOS/Devs/
	cp $(B)/mos/translator.library $(B)/mos/backtosay.library $(DIST)/BackToSay/Files/MOS/Libs/
	cp $(B)/mos/Say $(DIST)/BackToSay/Files/MOS/Utilities/
	cp $(B)/mos/speak-handler $(DIST)/BackToSay/Files/MOS/L/
	cp $(B)/mos/BackToSay $(DIST)/BackToSay/Files/MOS/Prefs/
	for f in Devs/narrator.device Libs/translator.library Libs/backtosay.library Utilities/Say L/speak-handler Prefs/BackToSay; do \
	  $(MOS_TC)/bin/ppc-morphos-strip --strip-unneeded -K __abox__ -K __start $(DIST)/BackToSay/Files/MOS/$$f && \
	  $(MOS_TC)/bin/ppc-morphos-readelf -s $(DIST)/BackToSay/Files/MOS/$$f | grep -cE ' OBJECT +GLOBAL +DEFAULT +ABS __abox__$$' >/dev/null && \
	  $(MOS_TC)/bin/ppc-morphos-readelf -s $(DIST)/BackToSay/Files/MOS/$$f | grep -cE ' FUNC +GLOBAL +DEFAULT +[0-9]+ __start$$' >/dev/null || \
	  { echo "dist: $$f lost __abox__ or __start" >&2; exit 1; }; done
	cp COPYING $(DIST)/BackToSay/
	sed 's|@VERSION@|$(VERSION)|g' tools/install/Install-BackToSay > $(DIST)/BackToSay/Install-BackToSay
	sed 's|@VERSION@|$(VERSION) build $(BUILDNUM)|g' tools/install/ReadMe.txt > $(DIST)/BackToSay/ReadMe.txt
	sed 's|@VERSION@|$(VERSION)|g' tools/install/Aminet.readme > $(DIST)/BackToSay_$(NAME).readme
	python3 tools/install/make_icons.py $(DIST)
	! grep -rn '@[A-Z]*@' $(DIST)/BackToSay/Install-BackToSay $(DIST)/BackToSay/ReadMe.txt $(DIST)/BackToSay_$(NAME).readme
	@# Aminet: lines of at most 78 columns, Short of at most 40
	@! awk 'length > 78' $(DIST)/BackToSay_$(NAME).readme | grep . || { echo "dist: readme line over 78" >&2; exit 1; }
	@sed -n 's/^Short: *//p' $(DIST)/BackToSay_$(NAME).readme | awk 'length > 40 { exit 1 }' || { echo "dist: Short over 40" >&2; exit 1; }
	cd $(DIST) && lha aq BackToSay_$(NAME).lha BackToSay.info BackToSay
	@ls -l $(DIST)/*.lha | awk '{print $$5, $$NF}'
dist-src:
	@test -n '$(DIRTY)' || test -z "$$(git status --porcelain | grep -v '^?? logs/$$')" || { echo "dist-src: commit first (or DIRTY=1 for a trial)" >&2; exit 1; }
	$(eval NAME := $(VERSION)-build$(shell git rev-list --count HEAD))
	mkdir -p $(DIST)
	git archive --format=tar --prefix=BackToSay-$(NAME)/ HEAD > $(DIST)/src.tar
	git -C third_party/espeak-ng archive --format=tar --prefix=BackToSay-$(NAME)/third_party/espeak-ng/ HEAD > $(DIST)/espeak.tar
	tar --concatenate -f $(DIST)/src.tar $(DIST)/espeak.tar && xz -9 -c $(DIST)/src.tar > $(DIST)/BackToSay_$(NAME)-src.tar.xz && rm $(DIST)/src.tar $(DIST)/espeak.tar
	@ls -l $(DIST)/*-src.tar.xz | awk '{print $$5, $$NF}'

clean:
	rm -rf $(B)
