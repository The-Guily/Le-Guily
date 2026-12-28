# =============================================================================
#  Le-Guily - firmware (Zephyr RTOS)
#
#  Tout se passe dans un conteneur Docker : sur le PC, il faut seulement
#  Docker Desktop, make, git (et stlink pour flasher).
#
#  Première fois :   make init     (télécharge Zephyr et ses modules)
#  Ensuite      :    make build    /  make flash
# =============================================================================


# ---- Versions figées : toute l'équipe utilise exactement les mêmes ----------
# Version de Zephyr (commit ou tag, ex. v4.4.1)
ZEPHYR_REV = 698da682f7ec7482c32b1f92819d9d2d7b20f121
# Image Docker officielle Zephyr (contient le compilateur, SDK Zephyr 1.0.1)
IMAGE      = zephyrprojectrtos/zephyr-build:v0.29.2
# Modules Zephyr à télécharger ("make init MODULES=all" pour tous les prendre)
MODULES    = cmsis cmsis_6 hal_st hal_stm32 picolibc mbedtls tf-psa-crypto

# ---- Cartes ------------------------------------------------------------------
BOARD          = weact_stm32wb55_core
BUILD_DIR      = build
QEMU_BOARD     = qemu_cortex_m3
QEMU_BUILD_DIR = build_test_pid
PORT           = 8000

# ---- Chemins -----------------------------------------------------------------
# APP_DIR   : ce dossier (SW)
# WORKSPACE : le dossier qui CONTIENT le dépôt Le-Guily.
#             Zephyr et ses modules y sont téléchargés, à côté du dépôt.
# Le conteneur voit ces dossiers au MÊME chemin que le Mac : les chemins
# générés par la compilation sont donc valables aussi pour VS Code.
APP_DIR   := $(CURDIR)
WORKSPACE := $(abspath $(CURDIR)/../..)
CONTAINER  = le-guily-zephyr

TTY  = $(shell [ -t 0 ] && echo -it)
EXEC = docker exec $(TTY) -w "$(APP_DIR)" $(CONTAINER)

.PHONY: help init up down check build rebuild flash clean menuconfig \
        shell control_robot ram_report rom_report doc test_pid test_angle test_motor test_balance test_safety test_robot_mode test_datalog

help:
	@echo "Le-Guily - commandes disponibles"
	@echo ""
	@echo "  make init           1re fois : télécharge Zephyr + modules (~5-15 min)"
	@echo "  make build          Compiler pour la carte ($(BOARD))"
	@echo "  make rebuild        Tout recompiler depuis zéro"
	@echo "  make flash          Flasher le STM32 (ST-Link)"
	@echo "  make menuconfig     Configuration Zephyr"
	@echo "  make ram_report     Occupation de la RAM"
	@echo "  make rom_report     Occupation de la Flash"
	@echo "  make shell          Terminal dans le conteneur Zephyr"
	@echo "  make clean          Supprimer les dossiers de build"
	@echo "  make down           Arrêter et supprimer le conteneur"
	@echo "  make control_robot  Ouvrir le tableau de bord Bluetooth"
	@echo "  make doc            Générer la documentation Doxygen (SW/doc/html)"
	@echo ""
	@echo "Workspace Zephyr : $(WORKSPACE)"

# Démarre le conteneur s'il ne tourne pas déjà (il reste allumé ensuite,
# les commandes suivantes sont donc instantanées).
up:
	@docker info >/dev/null 2>&1 || { echo "❌ Docker Desktop n'est pas lancé."; exit 1; }
	@if [ -z "$$(docker ps -q -f name=^$(CONTAINER)$$)" ]; then \
    docker rm -f $(CONTAINER) >/dev/null 2>&1 || true; \
    echo "==> Démarrage du conteneur $(CONTAINER) ($(IMAGE))"; \
    docker run -d -t --name $(CONTAINER) --user root \
      -v "$(WORKSPACE)":"$(WORKSPACE)" \
      -e ZEPHYR_BASE="$(WORKSPACE)/zephyr" \
      $(IMAGE) /bin/bash >/dev/null && \
    docker exec $(CONTAINER) git config --global --add safe.directory '*'; \
  fi

down:
	-docker rm -f $(CONTAINER)

init: up
	docker exec $(TTY) -w "$(WORKSPACE)" $(CONTAINER) \
    bash "$(APP_DIR)/scripts/zephyr_init.sh" "$(ZEPHYR_REV)" "$(MODULES)"

check:
	@[ -d "$(WORKSPACE)/zephyr" ] || { echo "❌ Zephyr n'est pas installé : lancez d'abord 'make init'."; exit 1; }

build: check up
	$(EXEC) west build -b $(BOARD) -d $(BUILD_DIR) .

rebuild: clean build

flash:
	@command -v st-flash >/dev/null || { echo "❌ st-flash manquant : brew install stlink"; exit 1; }
	st-flash --reset --format ihex write $(BUILD_DIR)/zephyr/zephyr.hex

clean:
	rm -rf $(BUILD_DIR) $(QEMU_BUILD_DIR)

doc:
	@command -v doxygen >/dev/null || { echo "❌ doxygen manquant : brew install doxygen"; exit 1; }
	@rm -rf doc
	@doxygen Doxyfile
	@echo "Documentation : SW/doc/html/index.html"
	@open doc/html/index.html 2>/dev/null || xdg-open doc/html/index.html 2>/dev/null || true

menuconfig: check up
	$(EXEC) west build -t menuconfig -d $(BUILD_DIR)

ram_report: check up
	$(EXEC) west build -d $(BUILD_DIR) -t ram_report

rom_report: check up
	$(EXEC) west build -d $(BUILD_DIR) -t rom_report

shell: up
	docker exec -it -w "$(APP_DIR)" $(CONTAINER) bash

control_robot:
	@echo "Tableau de bord : http://localhost:$(PORT)/le_guily.html (Ctrl+C pour arrêter)"
	@(sleep 1; open http://localhost:$(PORT)/le_guily.html 2>/dev/null || xdg-open http://localhost:$(PORT)/le_guily.html) &
	@python3 -m http.server $(PORT) --bind 127.0.0.1

flash_usb:
	@command -v dfu-util >/dev/null || { echo "❌ dfu-util manquant : brew install dfu-util"; exit 1; }
	@echo "Carte en bootloader ? (BOOT0 enfoncé -> NRST -> relâcher BOOT0)"
	-dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D $(BUILD_DIR)/zephyr/zephyr.bin

test_pid: check up
	$(EXEC) bash -c "west build -p always -b $(QEMU_BOARD) -d build_test_pid tests/pid && west build -d build_test_pid -t run"

test_angle: check up
	$(EXEC) bash -c "west build -p always -b $(QEMU_BOARD) -d build_test_angle tests/angle && west build -d build_test_angle -t run"

test_motor: check up
	$(EXEC) bash -c "west build -p always -b $(QEMU_BOARD) -d build_test_motor tests/motor && west build -d build_test_motor -t run"

test_balance: check up
	$(EXEC) bash -c "west build -p always -b $(QEMU_BOARD) -d build_test_balance tests/balance && west build -d build_test_balance -t run"

test_safety: check up
	$(EXEC) bash -c "west build -p always -b $(QEMU_BOARD) -d build_test_safety tests/safety && west build -d build_test_safety -t run"

test_robot_mode: check up
	$(EXEC) bash -c "west build -p always -b $(QEMU_BOARD) -d build_test_robot_mode tests/robot_mode && west build -d build_test_robot_mode -t run"

test_datalog: check up
	$(EXEC) bash -c "west build -p always -b $(QEMU_BOARD) -d build_test_datalog tests/datalog && west build -d build_test_datalog -t run"