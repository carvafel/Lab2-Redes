CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c11

BIN_DIR = bin

TARGETS = \
	$(BIN_DIR)/broker_udp \
	$(BIN_DIR)/publisher_udp \
	$(BIN_DIR)/subscriber_udp

.PHONY: all clean run_broker run_pub1 run_pub2 run_sub1 run_sub2 help

all: $(BIN_DIR) $(TARGETS)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(BIN_DIR)/broker_udp: broker_udp.c
	$(CC) $(CFLAGS) -o $@ $<

$(BIN_DIR)/publisher_udp: publisher_udp.c
	$(CC) $(CFLAGS) -o $@ $<

$(BIN_DIR)/subscriber_udp: subscriber_udp.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -rf $(BIN_DIR)

# Comandos de ayuda para ejecutar los programas
help:
	@echo "=== Comandos disponibles ==="
	@echo "make          - Compila todos los programas"
	@echo "make clean    - Elimina los ejecutables"
	@echo ""
	@echo "=== Ejemplo de uso ==="
	@echo "Terminal 1: ./bin/broker_udp 9000"
	@echo "Terminal 2: ./bin/subscriber_udp 127.0.0.1 9000 futbol"
	@echo "Terminal 3: ./bin/publisher_udp 127.0.0.1 9000 futbol --count 10"
	@echo ""
	@echo "=== Atajos rápidos ==="
	@echo "make run_broker  - Ejecuta el broker en puerto 9000"
	@echo "make run_sub1    - Ejecuta suscriptor 1 (tema: futbol)"
	@echo "make run_sub2    - Ejecuta suscriptor 2 (tema: basquet)"
	@echo "make run_pub1    - Ejecuta publicador 1 (tema: futbol, 10 msgs)"
	@echo "make run_pub2    - Ejecuta publicador 2 (tema: basquet, 10 msgs)"

# Atajos para ejecutar programas (abrir en terminales separadas)
run_broker: $(BIN_DIR)/broker_udp
	./$(BIN_DIR)/broker_udp 9000

run_sub1: $(BIN_DIR)/subscriber_udp
	./$(BIN_DIR)/subscriber_udp 127.0.0.1 9000 futbol

run_sub2: $(BIN_DIR)/subscriber_udp
	./$(BIN_DIR)/subscriber_udp 127.0.0.1 9000 basquet

run_pub1: $(BIN_DIR)/publisher_udp
	./$(BIN_DIR)/publisher_udp 127.0.0.1 9000 futbol --count 10 --prefix "Gol"

run_pub2: $(BIN_DIR)/publisher_udp
	./$(BIN_DIR)/publisher_udp 127.0.0.1 9000 basquet --count 10 --prefix "Canasta"