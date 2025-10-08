#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define MAX_DATAGRAM 2048

static volatile sig_atomic_t keep_running = 1;

static void handle_sigint(int sig) {
	(void)sig;
	keep_running = 0;
}

int main(int argc, char **argv) {
	if (argc < 4) {
		fprintf(stderr, "Uso: %s <ip_broker> <puerto_broker> <tema> [--count N] [--interval-ms M]\n", argv[0]);
		return EXIT_FAILURE;
	}

	const char *broker_ip = argv[1];
	int broker_port = atoi(argv[2]);
	const char *topic = argv[3];

	// Parámetros opcionales
	int count = 0; // 0 = modo stdin
	unsigned interval_ms = 500;

	for (int i = 4; i < argc; ++i) {
		if (strcmp(argv[i], "--count") == 0 && i + 1 < argc) {
			count = atoi(argv[++i]);
		} else if (strcmp(argv[i], "--interval-ms") == 0 && i + 1 < argc) {
			interval_ms = atoi(argv[++i]);
		}
	}

	// Configurar manejo de señales
	signal(SIGINT, handle_sigint);

	// Crear socket UDP
	int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
	if (sockfd < 0) {
		perror("socket");
		return EXIT_FAILURE;
	}

	// Configurar dirección del broker
	struct sockaddr_in broker;
	memset(&broker, 0, sizeof(broker));
	broker.sin_family = AF_INET;
	broker.sin_port = htons(broker_port);
	inet_pton(AF_INET, broker_ip, &broker.sin_addr);

	printf("[PUBLISHER] Conectado a broker %s:%d, tema '%s'\n", broker_ip, broker_port, topic);

	char buf[MAX_DATAGRAM];
	
	if (count > 0) {
		// Modo automático: enviar N mensajes
		for (int i = 1; i <= count && keep_running; ++i) {
			snprintf(buf, sizeof(buf), "PUB %s|Mensaje %d", topic, i);
			sendto(sockfd, buf, strlen(buf), 0, (struct sockaddr *)&broker, sizeof(broker));
			printf("[PUBLISH] Mensaje %d enviado\n", i);
			usleep(interval_ms * 1000);
		}
		printf("[PUBLISHER] Completado.\n");
	} else {
		// Modo interactivo: leer desde stdin
		printf("Ingrese mensajes (Ctrl+D para terminar):\n");
		char line[1500];
		while (keep_running && fgets(line, sizeof(line), stdin)) {
			// Eliminar salto de línea
			line[strcspn(line, "\n")] = 0;
			if (strlen(line) == 0) continue;
			
			snprintf(buf, sizeof(buf), "PUB %s|%s", topic, line);
			sendto(sockfd, buf, strlen(buf), 0, (struct sockaddr *)&broker, sizeof(broker));
			printf("[PUBLISH] %s\n", line);
		}
	}

	close(sockfd);
	return EXIT_SUCCESS;
}