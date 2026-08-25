# Tennis Vs Zombies - PlayStation 1 Build System
CLANG ?= /opt/homebrew/opt/llvm/bin/clang
LD_LLD ?= /opt/homebrew/opt/lld/bin/ld.lld
PYTHON ?= python3

MIPS_CFLAGS = -target mipsel-none-elf -march=mips1 -mabi=32 -EL -O2 \
              -ffreestanding -fno-builtin -nostdlib -mno-check-zero-division -G0 \
              -Isrc/include -Isrc

SRC = \
	src/entry.s \
	src/libc_ps1.c \
	src/main.c \
	src/ps1_gpu.c \
	src/ps1_pad.c \
	src/ps1_spu.c \
	src/ps1_cd.c \
	src/entities/player.c \
	src/entities/zombie.c \
	src/entities/boss.c \
	src/entities/projectile.c \
	src/entities/pickup.c \
	src/components/skill.c \
	src/systems/particle_system.c \
	src/systems/spawn_manager.c \
	src/systems/score_manager.c \
	src/systems/lyrics_manager.c \
	src/ui/hud.c \
	src/ui/lyrics_node.c \
	src/scenes/scene_splash.c \
	src/scenes/scene_menu.c \
	src/scenes/scene_story.c \
	src/scenes/scene_game.c \
	src/scenes/scene_gameover.c \
	src/scenes/scene_bgm.c

all: font assets audio game iso chd img

font:
	$(PYTHON) tools/font_generator.py

assets:
	$(PYTHON) tools/convert_assets.py

audio:
	$(PYTHON) tools/convert_audio.py

game:
	@mkdir -p output
	$(CLANG) $(MIPS_CFLAGS) -c $(SRC)
	$(LD_LLD) -EL -T ps1.ld *.o -o output/game_ps1.elf
	$(PYTHON) tools/elf2psexe.py output/game_ps1.elf output/TVZ.EXE
	@rm -f *.o

iso:
	$(PYTHON) tools/make_iso.py

chd:
	$(PYTHON) tools/make_single_file.py

img:
	$(PYTHON) tools/make_preview_img.py

clean:
	rm -rf output assets/*.wav assets/*.vag assets/*.tim assets/temp_sfx_wav *.o

.PHONY: all font assets audio game iso chd img clean
