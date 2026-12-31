ZEPHYR_REV = 698da682f7ec7482c32b1f92819d9d2d7b20f121
IMAGE      = zephyrprojectrtos/zephyr-build:v0.29.2
MODULES    = cmsis cmsis_6 hal_st hal_stm32 picolibc mbedtls tf-psa-crypto

BOARD      = weact_stm32wb55_core
QEMU_BOARD = qemu_cortex_m3

BUILD_ROOT = build
BUILD_DIR  = $(BUILD_ROOT)/firmware

TESTS        = pid angle motor balance safety robot_mode datalog wheels
TEST_TARGETS = $(addprefix test_,$(TESTS))

VENV     = dashboard/.venv

APP_DIR   := $(CURDIR)
WORKSPACE := $(abspath $(CURDIR)/../..)
CONTAINER  = le-guily-zephyr

TTY  = $(shell [ -t 0 ] && echo -it)
EXEC = docker exec $(TTY) -w "$(APP_DIR)" $(CONTAINER)

.PHONY: help init up down shell check \
        build rebuild clean menuconfig ram_report rom_report \
        flash flash_usb \
        test $(TEST_TARGETS) test_ci test_dashboard \
        dashboard doc test_frame check_layers

help:
	@echo "Le-Guily - commandes disponibles"
	@echo ""
	@echo "Firmware"
	@echo "  make build            Compiler pour la carte ($(BOARD))"
	@echo "  make rebuild          Tout recompiler depuis zéro"
	@echo "  make flash            Flasher le STM32 avec le ST-Link"
	@echo "  make flash_usb        Flasher le STM32 par l'USB (mode bootloader)"
	@echo "  make menuconfig       Configuration Zephyr"
	@echo "  make ram_report       Occupation de la RAM"
	@echo "  make rom_report       Occupation de la Flash"
	@echo ""
	@echo "Tests (simulés, sans la carte)"
	@echo "  make test             Tous les tests du firmware"
	@for t in $(TESTS); do echo "  make test_$$t"; done
	@echo "  make test_dashboard   Tests du tableau de bord"
	@echo ""
	@echo "Tableau de bord et documentation"
	@echo "  make dashboard        Contrôler le robot (appli Python) : direct, essais, comparaison, logs"
	@echo "  make doc              Générer la documentation Doxygen (SW/doc/html)"
	@echo ""
	@echo "Installation et ménage"
	@echo "  make init             1re fois : télécharge Zephyr + modules (~5-15 min)"
	@echo "  make shell            Terminal dans le conteneur Zephyr"
	@echo "  make clean            Supprimer le dossier build (carte et tests)"
	@echo "  make down             Arrêter et supprimer le conteneur"
	@echo ""
	@echo "Workspace Zephyr : $(WORKSPACE)"

init: up
	docker exec $(TTY) -w "$(WORKSPACE)" $(CONTAINER) \
		bash "$(APP_DIR)/scripts/zephyr_init.sh" "$(ZEPHYR_REV)" "$(MODULES)"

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

shell: up
	docker exec -it -w "$(APP_DIR)" $(CONTAINER) bash

check:
	@[ -d "$(WORKSPACE)/zephyr" ] || { echo "❌ Zephyr n'est pas installé : lancez d'abord 'make init'."; exit 1; }

build: check up
	$(EXEC) west build -b $(BOARD) -d $(BUILD_DIR) .

rebuild: check up
	rm -rf $(BUILD_DIR)
	$(EXEC) west build -b $(BOARD) -d $(BUILD_DIR) .

clean:
	rm -rf $(BUILD_ROOT) build_test_*

menuconfig: check up
	$(EXEC) west build -t menuconfig -d $(BUILD_DIR)

ram_report: check up
	$(EXEC) west build -d $(BUILD_DIR) -t ram_report

rom_report: check up
	$(EXEC) west build -d $(BUILD_DIR) -t rom_report

flash:
	@command -v st-flash >/dev/null || { echo "❌ st-flash manquant : brew install stlink"; exit 1; }
	st-flash --reset --format ihex write $(BUILD_DIR)/zephyr/zephyr.hex

flash_usb:
	@command -v dfu-util >/dev/null || { echo "❌ dfu-util manquant : brew install dfu-util"; exit 1; }
	@echo "Carte en bootloader ? (BOOT0 enfoncé -> NRST -> relâcher BOOT0)"
	-dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D $(BUILD_DIR)/zephyr/zephyr.bin

$(TEST_TARGETS): test_%: check up
	$(EXEC) bash -c "west build -p always -b $(QEMU_BOARD) -d $(BUILD_ROOT)/test_$* tests/$* && west build -d $(BUILD_ROOT)/test_$* -t run"

test_frame:
	@mkdir -p $(BUILD_ROOT)
	cc -Wall -Wextra -ILeGuilyModule/src LeGuilyModule/test/test_frame.c LeGuilyModule/src/leguily_frame.c -o $(BUILD_ROOT)/test_frame
	$(BUILD_ROOT)/test_frame

check_layers:
	python3 scripts/check_layers.py

test: check_layers test_frame $(TEST_TARGETS)

test_ci: check up
	$(EXEC) west twister -T tests -p $(QEMU_BOARD) -O $(BUILD_ROOT)/twister --clobber-output --inline-logs

test_dashboard: $(VENV)/.installe
	cd dashboard && .venv/bin/python -m unittest discover tests

dashboard: $(VENV)/.installe
	@$(VENV)/bin/python dashboard/main.py

$(VENV)/.installe: dashboard/requirements.txt
	python3 -m venv $(VENV)
	$(VENV)/bin/pip install -r dashboard/requirements.txt
	@touch $@

doc:
	@command -v doxygen >/dev/null || { echo "❌ doxygen manquant : brew install doxygen"; exit 1; }
	@rm -rf doc
	@doxygen Doxyfile
	@echo "Documentation : SW/doc/html/index.html"
	@open doc/html/index.html 2>/dev/null || xdg-open doc/html/index.html 2>/dev/null || true
