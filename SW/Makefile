IMAGE          = le-guily-build
BOARD          = weact_stm32wb55_core
BUILD_DIR      = build
QEMU_BOARD     = qemu_cortex_m3
QEMU_BUILD_DIR = build_qemu
PORT           = 8000

# Lance une commande dans le conteneur, avec le projet monté dedans
TTY    = $(shell [ -t 0 ] && echo -it)
DOCKER = docker run --rm $(TTY) \
         -u $(shell id -u):$(shell id -g) -e HOME=/tmp \
         -v "$(CURDIR)":/workdir/le_guily $(IMAGE)

.PHONY: help setup image build rebuild flash clean menuconfig run_test shell control_robot

help:
	@echo "Le-Guily - commandes disponibles"
	@echo ""
	@echo "  make setup          (Re)construire l'image Docker"
	@echo "  make build          Compiler Le-Guily (dans Docker)"
	@echo "  make rebuild        Recompiler complètement"
	@echo "  make flash          Flasher le STM32 (ST-Link)"
	@echo "  make clean          Supprimer les dossiers de build"
	@echo "  make menuconfig     Configuration Zephyr"
	@echo "  make run_test       Compiler et lancer dans QEMU"
	@echo "  make shell          Ouvrir un terminal dans le conteneur"
	@echo "  make control_robot  Ouvrir le tableau de bord Bluetooth"
	@echo ""

setup:
	docker build -t $(IMAGE) docker

# construit l'image seulement si elle n'existe pas encore
image:
	@docker image inspect $(IMAGE) >/dev/null 2>&1 || $(MAKE) setup

build: image
	$(DOCKER) west build -b $(BOARD) -d $(BUILD_DIR) .

rebuild: clean build

flash:
	st-flash --reset --format ihex write $(BUILD_DIR)/zephyr/zephyr.hex

clean:
	rm -rf $(BUILD_DIR) $(QEMU_BUILD_DIR)

menuconfig: image
	$(DOCKER) west build -t menuconfig -d $(BUILD_DIR)

run_test: image
	rm -rf $(QEMU_BUILD_DIR)
	$(DOCKER) sh -c "west build -b $(QEMU_BOARD) -d $(QEMU_BUILD_DIR) . && west build -d $(QEMU_BUILD_DIR) -t run"

shell: image
	$(DOCKER) bash

control_robot:
	@echo "Tableau de bord : http://localhost:$(PORT)/le_guily.html (Ctrl+C pour arrêter)"
	@(sleep 1; open http://localhost:$(PORT)/le_guily.html 2>/dev/null || xdg-open http://localhost:$(PORT)/le_guily.html) &
	@python3 -m http.server $(PORT) --bind 127.0.0.1
