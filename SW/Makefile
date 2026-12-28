# =============================================================================
#  Le-Guily - firmware (Zephyr RTOS) et tableau de bord
#
#  Le firmware se compile dans un conteneur Docker : sur l'ordinateur, il faut
#  seulement Docker Desktop, make, git (et stlink pour flasher).
#
#  Première fois :   make init      (télécharge Zephyr et ses modules)
#  Ensuite       :   make build     puis   make flash
#  Toutes les commandes :   make help
# =============================================================================


# ---- Versions figées : toute l'équipe utilise exactement les mêmes -----------
# Version de Zephyr (commit ou tag, ex. v4.4.1)
ZEPHYR_REV = 698da682f7ec7482c32b1f92819d9d2d7b20f121
# Image Docker officielle Zephyr (contient le compilateur, SDK Zephyr 1.0.1)
IMAGE      = zephyrprojectrtos/zephyr-build:v0.29.2
# Modules Zephyr à télécharger ("make init MODULES=all" pour tous les prendre)
MODULES    = cmsis cmsis_6 hal_st hal_stm32 picolibc mbedtls tf-psa-crypto

# ---- Cartes ------------------------------------------------------------------
BOARD      = weact_stm32wb55_core
QEMU_BOARD = qemu_cortex_m3

# ---- Dossiers de compilation -------------------------------------------------
# Tout est dans build/ : build/firmware pour la carte, build/test_<nom> par test.
BUILD_ROOT = build
BUILD_DIR  = $(BUILD_ROOT)/firmware

# ---- Tests Ztest -------------------------------------------------------------
# Un nom = un dossier de tests/. Pour en ajouter un : créer tests/<nom>, puis
# écrire <nom> ici. La commande "make test_<nom>" existe alors toute seule.
TESTS        = pid angle motor balance safety robot_mode datalog
TEST_TARGETS = $(addprefix test_,$(TESTS))

# ---- Tableau de bord ---------------------------------------------------------
VENV     = dashboard/.venv
OLD_PORT = 8000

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

# Ces noms sont des commandes, pas des fichiers à fabriquer. Indispensable pour
# "dashboard", qui est aussi le nom d'un dossier.
.PHONY: help init up down shell check \
        build rebuild clean menuconfig ram_report rom_report \
        flash flash_usb \
        test $(TEST_TARGETS) test_dashboard \
        dashboard control_robot doc


# =============================================================================
#  Aide
# =============================================================================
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
	@echo "  make dashboard        Ouvrir l'appli : direct, essais, comparaison, logs"
	@echo "  make control_robot    Ouvrir l'ancien tableau de bord (Chrome ou Edge)"
	@echo "  make doc              Générer la documentation Doxygen (SW/doc/html)"
	@echo ""
	@echo "Installation et ménage"
	@echo "  make init             1re fois : télécharge Zephyr + modules (~5-15 min)"
	@echo "  make shell            Terminal dans le conteneur Zephyr"
	@echo "  make clean            Supprimer le dossier build (carte et tests)"
	@echo "  make down             Arrêter et supprimer le conteneur"
	@echo ""
	@echo "Workspace Zephyr : $(WORKSPACE)"


# =============================================================================
#  Installation et conteneur
# =============================================================================
init: up
	docker exec $(TTY) -w "$(WORKSPACE)" $(CONTAINER) \
		bash "$(APP_DIR)/scripts/zephyr_init.sh" "$(ZEPHYR_REV)" "$(MODULES)"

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

shell: up
	docker exec -it -w "$(APP_DIR)" $(CONTAINER) bash

check:
	@[ -d "$(WORKSPACE)/zephyr" ] || { echo "❌ Zephyr n'est pas installé : lancez d'abord 'make init'."; exit 1; }


# =============================================================================
#  Firmware
# =============================================================================
build: check up
	$(EXEC) west build -b $(BOARD) -d $(BUILD_DIR) .

# Ne supprime que la compilation de la carte, pas celles des tests
rebuild: check up
	rm -rf $(BUILD_DIR)
	$(EXEC) west build -b $(BOARD) -d $(BUILD_DIR) .

# build_test_* : anciens dossiers, d'avant le regroupement dans build/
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


# =============================================================================
#  Tests
# =============================================================================
# Une seule règle pour tous : dans "make test_pid", $* vaut "pid".
$(TEST_TARGETS): test_%: check up
	$(EXEC) bash -c "west build -p always -b $(QEMU_BOARD) -d $(BUILD_ROOT)/test_$* tests/$* && west build -d $(BUILD_ROOT)/test_$* -t run"

# Les lance l'un après l'autre
test: $(TEST_TARGETS)

test_dashboard: $(VENV)/.installe
	cd dashboard && .venv/bin/python -m unittest discover tests


# =============================================================================
#  Tableau de bord et documentation
# =============================================================================
dashboard: $(VENV)/.installe
	@$(VENV)/bin/python dashboard/main.py

# Installe les bibliothèques la première fois, et si requirements.txt change
$(VENV)/.installe: dashboard/requirements.txt
	python3 -m venv $(VENV)
	$(VENV)/bin/pip install -r dashboard/requirements.txt
	@touch $@

control_robot:
	@echo "Ancien tableau de bord : http://localhost:$(OLD_PORT)/le_guily.html (Ctrl+C pour arrêter)"
	@(sleep 1; open http://localhost:$(OLD_PORT)/le_guily.html 2>/dev/null || xdg-open http://localhost:$(OLD_PORT)/le_guily.html) &
	@python3 -m http.server $(OLD_PORT) --bind 127.0.0.1

doc:
	@command -v doxygen >/dev/null || { echo "❌ doxygen manquant : brew install doxygen"; exit 1; }
	@rm -rf doc
	@doxygen Doxyfile
	@echo "Documentation : SW/doc/html/index.html"
	@open doc/html/index.html 2>/dev/null || xdg-open doc/html/index.html 2>/dev/null || true