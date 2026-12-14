# SPDX-License-Identifier: CC0-1.0
#
# SPDX-FileContributor: Antonio Niño Díaz, 2023-2026

export BLOCKSDS			?= /opt/blocksds/core
export BLOCKSDSEXT		?= /opt/blocksds/external

export WONDERFUL_TOOLCHAIN	?= /opt/wonderful
ARM_NONE_EABI_PATH	?= $(WONDERFUL_TOOLCHAIN)/toolchain/gcc-arm-none-eabi/bin/

# User config
# ===========

NAME		:= ngo

GAME_TITLE	:= NEEDY STREAMER OVERLOAD
GAME_SUBTITLE	:= Nintendo DS port
GAME_AUTHOR	:= WSS playground / unofficial port
GAME_ICON	:= icon.gif

# A compile_commands.json file is created if this is set to 1
COMPDB		:= 0

# DLDI and internal SD slot of DSi
# --------------------------------

# Root folder of the SD image
SDROOT		:= sdroot
# Name of the generated image it "DSi-1.sd" for no$gba in DSi mode
SDIMAGE		:= image.bin

# Source code paths
# -----------------

SOURCEDIRS	:= source
INCLUDEDIRS	:=
GFXDIRS		:=
BINDIRS		:=
AUDIODIRS	:=   # os efeitos: nitrofs/sfx.dat (tools/mksfx_adpcm.py), nao o soundbank
# List of folders to combine into the root of NitroFS:
NITROFSDIR	:= nitrofs

# Defines passed to all files
# ---------------------------

DEFINES		:= -DSAMPLE_DEFINE -DSAMPLE_DEFINE_WITH_VALUE=123

# Libraries
# ---------

# Remember to use an ARM7 core with dswifi if you use it on the ARM9
#ARM7ELF		:= $(BLOCKSDS)/sys/arm7/main_core/arm7_dswifi_maxmod.elf
ARM7ELF		:= $(BLOCKSDS)/sys/arm7/main_core/arm7_maxmod.elf

LIBS		:= -lmm9 -lnds9
LIBDIRS		:= $(BLOCKSDS)/libs/maxmod \
		   $(BLOCKSDS)/libs/libnds

# Build artifacts
# ---------------

BUILDDIR	:= build/$(NAME)
ELF		:= build/$(NAME).elf
DUMP		:= build/$(NAME).dump
MAP		:= build/$(NAME).map
ROM		:= $(NAME).nds

# If NITROFSDIR is set, the soundbank created by mmutil will be saved to NitroFS
SOUNDBANKINFODIR	:= $(BUILDDIR)/maxmod
ifeq ($(strip $(NITROFSDIR)),)
    SOUNDBANKDIR	:= $(BUILDDIR)/maxmod
else
    SOUNDBANKDIR	:= $(NITROFSDIR)
endif

# Tools
# -----

PREFIX		:= $(ARM_NONE_EABI_PATH)arm-none-eabi-
CC		:= $(PREFIX)gcc
CXX		:= $(PREFIX)g++
LD		:= $(PREFIX)gcc
OBJDUMP		:= $(PREFIX)objdump
MKDIR		:= mkdir
RM		:= rm -rf

# Verbose flag
# ------------

ifeq ($(VERBOSE),1)
V		:=
else
V		:= @
endif

# Source files
# ------------

ifneq ($(BINDIRS),)
    SOURCES_BIN	:= $(shell find -L $(BINDIRS) -name "*.bin")
    INCLUDEDIRS	+= $(addprefix $(BUILDDIR)/,$(BINDIRS))
endif
ifneq ($(GFXDIRS),)
    SOURCES_PNG	:= $(shell find -L $(GFXDIRS) -name "*.png")
    INCLUDEDIRS	+= $(addprefix $(BUILDDIR)/,$(GFXDIRS))
endif
ifneq ($(AUDIODIRS),)
    SOURCES_AUDIO	:= $(shell find -L $(AUDIODIRS) -regex '.*\.\(it\|mod\|s3m\|wav\|xm\)')
    ifneq ($(SOURCES_AUDIO),)
        INCLUDEDIRS	+= $(SOUNDBANKINFODIR)
    endif
endif

SOURCES_S	+= $(shell find -L $(SOURCEDIRS) -name "*.s")
SOURCES_C	+= $(shell find -L $(SOURCEDIRS) -name "*.c")
SOURCES_CPP	+= $(shell find -L $(SOURCEDIRS) -name "*.cpp")

# Compiler and linker flags
# -------------------------

DEFINES		+= -D__NDS__ -D__BLOCKSDS__ -DARM9

ARCH		:= -mthumb -mcpu=arm946e-s+nofp

SPECS		:= specs/ds_arm9_fixed.specs

WARNFLAGS	:= -Wall

ifeq ($(SOURCES_CPP),)
	LIBS	+= -lc
else
	LIBS	+= -lstdc++ -lc
endif

INCLUDEFLAGS	:= $(foreach path,$(INCLUDEDIRS),-I$(path)) \
		   $(foreach path,$(LIBDIRS),-I$(path)/include)

LIBDIRSFLAGS	:= $(foreach path,$(LIBDIRS),-L$(path)/lib)

ASFLAGS		+= -x assembler-with-cpp $(INCLUDEFLAGS) $(DEFINES) \
		   $(ARCH) -ffunction-sections -fdata-sections \
		   -specs=$(SPECS)

CFLAGS		+= $(WARNFLAGS) $(INCLUDEFLAGS) $(DEFINES) \
		   $(ARCH) -O2 -ffunction-sections -fdata-sections \
		   -specs=$(SPECS)

CXXFLAGS	+= $(WARNFLAGS) $(INCLUDEFLAGS) $(DEFINES) \
		   $(ARCH) -O2 -ffunction-sections -fdata-sections \
		   -fno-exceptions -fno-rtti \
		   -specs=$(SPECS)

WL_TSCRIPTS	:= -Wl,-T,specs/ds_arm9_combined.ld
LDFLAGS		+= $(WL_TSCRIPTS) $(ARCH) $(LIBDIRSFLAGS) -Wl,-Map,$(MAP) $(DEFINES) \
		   -Wl,--start-group $(LIBS) -Wl,--end-group -specs=$(SPECS)

ifeq ($(SDDSI),1)   # TESTE: modo DSi lendo a ROM do sd:/ngo.nds (source/fs.c)
CFLAGS		+= -DNITRO_SD_DSI
endif
ifdef CONF   # TESTE: CONF=1 estraga leituras e confere; CONF=2 so estraga (source/fs.c)
CFLAGS		+= -DCONFERE_TESTE=$(CONF)
endif
ifeq ($(LENTA),1)   # TESTE: leitura do cartao lenta como no flashcart (source/lenta.c)
CFLAGS		+= -DLEITURA_LENTA
ifdef LAT
CFLAGS		+= -DLENTA_LAT=$(LAT)
endif
ifdef KBS
CFLAGS		+= -DLENTA_KBS=$(KBS)
endif
LDFLAGS		+= -Wl,--wrap=fread -Wl,--wrap=fseek
endif

ifdef CLK   # TESTE: CLK=1 mede e liga; CLK=2 mede e volta a 67 MHz - os 133 MHz do DSi (source/main.c CLK_TESTE)
CFLAGS		+= -DCLK_TESTE=$(CLK)
endif

ifeq ($(PAR),1)   # TESTE: a transformacao le o proximo quadro em paralelo (source/bank.c)
CFLAGS		+= -DBANK_PAR
endif

ifeq ($(FALHA),1)   # TESTE: leituras do cartao que falham de vez em quando (source/lenta.c)
CFLAGS		+= -DFALHA_LEITURA
LDFLAGS		+= -Wl,--wrap=fread -Wl,--wrap=malloc -Wl,--wrap=free -Wl,--wrap=fopen -Wl,--wrap=fclose
endif

ifneq ($(AVISO),)   # TESTE: a tela do aviso de dados que nao abrem (2 = a do TWiLight)
CFLAGS		+= -DAVISO_TESTE=$(AVISO)
endif
ifeq ($(DIAGSD),1)   # TESTE: diag_sd.c no inicio do main (onde a leitura do SD falha)
CFLAGS		+= -DSD_DIAG
endif
ifeq ($(SD7),1)   # TESTE: SD=1 com o DLDI rodando no ARM7
CFLAGS		+= -DNITRO_PELO_SD -DDLDI_NO_ARM7
endif
ifeq ($(IOC),1)   # TESTE: conversas curtas do INTERNET OVERDOSE (main.c, IO_CURTO)
    CFLAGS += -DIO_CURTO=1
endif
ifeq ($(BSP),1)   # TESTE: o A nao pula a transformacao do INTERNET OVERDOSE (main.c)
    CFLAGS += -DBANK_SEMPULO=1
endif
ifneq ($(OTT),)   # TESTE: OT_TESTE pela linha do make (11 Dark Angel, 12 live comum)
CFLAGS		+= -DOT_TESTE=$(OTT)
endif
ifeq ($(QTD),1)   # TESTE: o quarto que muda desligado (quarto.c, QT_DESLIGA)
CFLAGS		+= -DQT_DESLIGA=1
endif
ifneq ($(STT),)   # TESTE: a sonda da tela de cima (main.c, SONDA_CIMA) - ROM ngo_sonda.nds
CFLAGS		+= -DSONDA_CIMA=1
endif
ifneq ($(QTT),)   # TESTE: o quarto que muda forcado (main.c, QT_TESTE)
CFLAGS		+= -DQT_TESTE=$(QTT)
endif
ifeq ($(BENCH),2)   # TESTE: o teste da letra (main.c, bl_roda): sai como ngo_letra.nds
CFLAGS		+= -DBENCH=2
endif
ifeq ($(BENCH),1)   # TESTE: a ROM de benchmark (main.c, BENCH): sai como ngo_bench.nds
CFLAGS		+= -DBENCH=1
endif
ifneq ($(OTL),)   # TESTE: a live do OT_TESTE 12
CFLAGS		+= -DOT_LIVE=$(OTL)
endif
ifneq ($(CHT),)   # TESTE: grava/le o chip num ponto do boot e para (fs.c, CHIP_TESTE)
CFLAGS		+= -DCHIP_TESTE=$(CHT)
endif
ifeq ($(VIDF),1)   # TESTE: os textos do GAME OVER para o video de divulgacao (main.c, FIM_VIDEO)
CFLAGS		+= -DFIM_VIDEO=1
endif
ifeq ($(TWEETS),1)   # TESTE: todos os posts do jogo no Tweeter (main.c, TWEETS_TODOS)
CFLAGS		+= -DTWEETS_TODOS=1
endif
ifeq ($(NVL),1)   # TESTE: L/R trocam o nivel da live no Data8 de teste (main.c, NIVEL_DATA8)
CFLAGS		+= -DNIVEL_DATA8=1
endif
ifeq ($(TODAS),1)   # TESTE: o Free play com todas as lives liberadas (main.c, LIVES_TODAS)
CFLAGS		+= -DLIVES_TODAS=1
endif
ifeq ($(GOT),1)   # TESTE: o GAME OVER logo na tela de saves (main.c, GO_TESTE)
CFLAGS		+= -DGO_TESTE=1
endif
ifeq ($(BTR),1)   # TESTE: as etapas do boot escritas na tela de baixo (main.c bt)
CFLAGS		+= -DBOOT_TRACE=1
endif
ifeq ($(D9),1)   # (sem efeito: o DLDI agora e sempre no ARM9, main.c)
CFLAGS		+= -DDLDI_FORCA_ARM9=1
endif
ifeq ($(FSD),1)   # TESTE: tela de erro se o NitroFS nao montar (source/fs.c)
CFLAGS		+= -DFS_DIAG=1
endif
ifeq ($(SD),1)   # TESTE: dados pelo cartao SD (fat:/ngo.nds), como no flashcart (source/fs.c)
CFLAGS		+= -DNITRO_PELO_SD
endif

# Intermediate build files
# ------------------------

OBJS_ASSETS	:= $(addsuffix .o,$(addprefix $(BUILDDIR)/,$(SOURCES_BIN))) \
		   $(addsuffix .o,$(addprefix $(BUILDDIR)/,$(SOURCES_PNG)))

HEADERS_ASSETS	:= $(patsubst %.bin,%_bin.h,$(addprefix $(BUILDDIR)/,$(SOURCES_BIN))) \
		   $(patsubst %.png,%.h,$(addprefix $(BUILDDIR)/,$(SOURCES_PNG)))

ifneq ($(SOURCES_AUDIO),)
    ifeq ($(strip $(NITROFSDIR)),)
        OBJS_ASSETS		+= $(SOUNDBANKDIR)/soundbank.c.o
    endif
    HEADERS_ASSETS	+= $(SOUNDBANKINFODIR)/soundbank.h
endif

OBJS_SOURCES	:= $(addsuffix .o,$(addprefix $(BUILDDIR)/,$(SOURCES_S))) \
		   $(addsuffix .o,$(addprefix $(BUILDDIR)/,$(SOURCES_C))) \
		   $(addsuffix .o,$(addprefix $(BUILDDIR)/,$(SOURCES_CPP)))

OBJS		:= $(OBJS_ASSETS) $(OBJS_SOURCES)

DEPS		:= $(OBJS:.o=.d)

# Targets
# -------

.PHONY: all clean dump dldipatch sdimage

all: $(ROM)

ifneq ($(strip $(NITROFSDIR)),)
# Additional arguments for ndstool
NDSTOOL_ARGS	:= -d $(NITROFSDIR)

ifneq ($(SOURCES_AUDIO),)
    # nao adicionar um segundo -d: o soundbank ja vive dentro do NITROFSDIR
endif

# Make the NDS ROM depend on the filesystem only if it is needed
$(ROM): $(NITROFSDIR)
endif

# Combine the title strings
ifeq ($(strip $(GAME_SUBTITLE)),)
    GAME_FULL_TITLE := $(GAME_TITLE);$(GAME_AUTHOR)
else
    GAME_FULL_TITLE := $(GAME_TITLE);$(GAME_SUBTITLE);$(GAME_AUTHOR)
endif

# Sem -g: o gamecode tem que continuar sendo o "####" padrao. Com um
# codigo de jogo comercial o melonDS troca para a emulacao de cartucho
# retail, as leituras de cartao do ARM9 devolvem zeros e o nitroFSInit()
# falha com ENODEV - a ROM perde bank.dat, live.dat, as BGM e o soundbank.
$(ROM): $(ELF)
	@echo "  NDSTOOL $@"
	# o banner (icone, titulos e o icone animado do DSi) vem pronto do tools/setup/mkbanner.py:
	# o -ba do ndstool 1.22.3 caia as vezes lendo o GIF animado (segmentation fault)
	$(V)python ../tools/setup/mkbanner.py --titulo "$(GAME_FULL_TITLE)" --icone $(GAME_ICON) \
		--anim icon_anim.gif --saida $(BUILDDIR)/banner.bin
	$(V)$(BLOCKSDS)/tools/ndstool/ndstool -c $@ \
		-7 $(ARM7ELF) -9 $(ELF) \
		-t $(BUILDDIR)/banner.bin \
		$(NDSTOOL_ARGS)
	@echo "  APARA   $@"
	# corta a ROM no fim dos dados (header 0x80, em blocos de 512): o enchimento ate a
	# potencia de dois eram ~56 MB de zeros, e o melonDS copia a ROM inteira para o
	# cartao SD simulado (512 MB) - duas ROMs de 256 MB lotavam o cartao
	# (2026-12-09) o fim e o maior entre o 0x80 e o 0x210: a parte do DSi (ARM9i/ARM7i) vem
	# DEPOIS dos dados; cortada, o modo DSi dava tela branca
	$(V)u=$$(od -An -tu4 -j 128 -N 4 $@ | tr -d ' '); t=$$(od -An -tu4 -j 528 -N 4 $@ | tr -d ' '); \
	  if [ $$t -gt $$u ]; then u=$$t; fi; truncate -s $$(( ( u + 511 ) / 512 * 512 )) $@

$(ELF): $(OBJS)
	@echo "  LD      $@"
	$(V)$(LD) -o $@ $(OBJS) $(LDFLAGS)
	@echo "  ENCAIXA $@"
	$(V)python ../tools/setup/encaixa_en.py $@ ../fontes/texto_en.json || (rm -f $@ && false)  # o ingles do jogo (en_lugar.h)

$(DUMP): $(ELF)
	@echo "  OBJDUMP   $@"
	$(V)$(OBJDUMP) -h -C -S $< > $@

dump: $(DUMP)

clean:
	@echo "  CLEAN"
	$(V)$(RM) $(ROM) $(DUMP) build $(SDIMAGE) compile_commands.json

sdimage:
	@echo "  MKFATIMG $(SDIMAGE) $(SDROOT)"
	$(V)$(BLOCKSDS)/tools/mkfatimg/mkfatimg -t $(SDROOT) $(SDIMAGE)

dldipatch: $(ROM)
	@echo "  DLDIPATCH $(ROM)"
	$(V)$(BLOCKSDS)/tools/dldipatch/dldipatch patch \
		$(BLOCKSDS)/sys/dldi_r4/r4tf.dldi $(ROM)

ifeq ($(COMPDB),1)
# Add an additional dependency to the "all" rule
all: compile_commands.json

compile_commands.json: $(OBJS)
	@echo "  MERGE   compile_commands.json"
	$(V)$(WONDERFUL_TOOLCHAIN)/bin/wf-compile-commands-merge $@ $(patsubst %.o,%.cc.json,$^)
endif

# Rules
# -----

ifeq ($(COMPDB),1)

$(BUILDDIR)/%.s.o : %.s
	@echo "  AS      $<"
	@$(MKDIR) -p $(@D)
	$(V)$(CC) $(ASFLAGS) -MMD -MP -c -MJ $(patsubst %.o,%.cc.json,$@) -o $@ $<

$(BUILDDIR)/%.c.o : %.c
	@echo "  CC      $<"
	@$(MKDIR) -p $(@D)
	$(V)$(CC) $(CFLAGS) -MMD -MP -c -MJ $(patsubst %.o,%.cc.json,$@) -o $@ $<

$(BUILDDIR)/%.arm.c.o : %.arm.c
	@echo "  CC      $<"
	@$(MKDIR) -p $(@D)
	$(V)$(CC) $(CFLAGS) -MMD -MP -marm -mlong-calls -c -MJ $(patsubst %.o,%.cc.json,$@) -o $@ $<

$(BUILDDIR)/%.cpp.o : %.cpp
	@echo "  CXX     $<"
	@$(MKDIR) -p $(@D)
	$(V)$(CXX) $(CXXFLAGS) -MMD -MP -c -MJ $(patsubst %.o,%.cc.json,$@) -o $@ $<

$(BUILDDIR)/%.arm.cpp.o : %.arm.cpp
	@echo "  CXX     $<"
	@$(MKDIR) -p $(@D)
	$(V)$(CXX) $(CXXFLAGS) -MMD -MP -marm -mlong-calls -c -MJ $(patsubst %.o,%.cc.json,$@) -o $@ $<

else

$(BUILDDIR)/%.s.o : %.s
	@echo "  AS      $<"
	@$(MKDIR) -p $(@D)
	$(V)$(CC) $(ASFLAGS) -MMD -MP -c -o $@ $<

$(BUILDDIR)/%.c.o : %.c
	@echo "  CC      $<"
	@$(MKDIR) -p $(@D)
	$(V)$(CC) $(CFLAGS) -MMD -MP -c -o $@ $<

$(BUILDDIR)/%.arm.c.o : %.arm.c
	@echo "  CC      $<"
	@$(MKDIR) -p $(@D)
	$(V)$(CC) $(CFLAGS) -MMD -MP -marm -mlong-calls -c -o $@ $<

$(BUILDDIR)/%.cpp.o : %.cpp
	@echo "  CXX     $<"
	@$(MKDIR) -p $(@D)
	$(V)$(CXX) $(CXXFLAGS) -MMD -MP -c -o $@ $<

$(BUILDDIR)/%.arm.cpp.o : %.arm.cpp
	@echo "  CXX     $<"
	@$(MKDIR) -p $(@D)
	$(V)$(CXX) $(CXXFLAGS) -MMD -MP -marm -mlong-calls -c -o $@ $<

endif

$(BUILDDIR)/%.bin.o $(BUILDDIR)/%_bin.h : %.bin
	@echo "  BIN2C   $<"
	@$(MKDIR) -p $(@D)
	$(V)$(BLOCKSDS)/tools/bin2c/bin2c $< $(@D)
	$(V)$(CC) $(CFLAGS) -MMD -MP -c -o $(BUILDDIR)/$*.bin.o $(BUILDDIR)/$*_bin.c

$(BUILDDIR)/%.png.o $(BUILDDIR)/%.h : %.png %.grit
	@echo "  GRIT    $<"
	@$(MKDIR) -p $(@D)
	$(V)$(BLOCKSDS)/tools/grit/grit $< -ftc -W1 -o$(BUILDDIR)/$*
	$(V)$(CC) $(CFLAGS) -MMD -MP -c -o $(BUILDDIR)/$*.png.o $(BUILDDIR)/$*.c
	$(V)touch $(BUILDDIR)/$*.png.o $(BUILDDIR)/$*.h

ifneq ($(SOURCES_AUDIO),)

$(SOUNDBANKINFODIR)/soundbank.h: $(SOURCES_AUDIO)
	@echo "  MMUTIL  $^"
	@$(MKDIR) -p $(SOUNDBANKDIR)
	@$(MKDIR) -p $(SOUNDBANKINFODIR)
	$(V)$(BLOCKSDS)/tools/mmutil/mmutil $^ -d \
		-o$(SOUNDBANKDIR)/soundbank.bin -h$(SOUNDBANKINFODIR)/soundbank.h

ifeq ($(strip $(NITROFSDIR)),)
$(SOUNDBANKDIR)/soundbank.c.o: $(SOUNDBANKINFODIR)/soundbank.h
	@echo "  BIN2C   soundbank.bin"
	$(V)$(BLOCKSDS)/tools/bin2c/bin2c $(SOUNDBANKDIR)/soundbank.bin \
		$(SOUNDBANKDIR)
	@echo "  CC.9    soundbank_bin.c"
	$(V)$(CC) $(CFLAGS) -MMD -MP -c -o $(SOUNDBANKDIR)/soundbank.c.o \
		$(SOUNDBANKDIR)/soundbank_bin.c
endif

endif

# All assets must be built before the source code
# -----------------------------------------------

$(SOURCES_S) $(SOURCES_C) $(SOURCES_CPP): $(HEADERS_ASSETS)

# Include dependency files if they exist
# --------------------------------------

-include $(DEPS)
