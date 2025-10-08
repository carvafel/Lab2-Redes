#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define MAX_DATAGRAM 2048

static volatile sig_atomic_t keep_running = 1;

static void handle_sigint(int sig) {
	(void)sig;
	keep_running = 0;
}

static void rstrip(char *s) {
	int n = strlen(s);
	while (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r')) {
		s[--n] = '\0';
	}
}

static void usage(const char *prog) {
	fprintf(stderr, "Uso: %s <ip_broker> <puerto_broker> <tema>\n", prog);
}

int main(int argc, char **argv) {
	if (argc != 4) {
		usage(argv[0]);
		return EXIT_FAILURE;
	}

	const char *broker_ip = argv[1];
	int broker_port = atoi(argv[2]);
	const char *topic = argv[3];

	if (broker_port <= 0 || broker_port > 65535) {
		usage(argv[0]);
		return EXIT_FAILURE;
	}

	struct sigaction sa;
	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = handle_sigint;
	sigaction(SIGINT, &sa, NULL);

	int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
	if (sockfd < 0) {
		perror("socket");
		return EXIT_FAILURE;
	}

	// Vincular a puerto local (opcional pero recomendado para recibir respuestas)
	struct sockaddr_in local;
	memset(&local, 0, sizeof(local));
	local.sin_family = AF_INET;
	local.sin_addr.s_addr = htonl(INADDR_ANY);
	local.sin_port = htons(0); // Puerto aleatorio
	if (bind(sockfd, (struct sockaddr *)&local, sizeof(local)) < 0) {
		perror("bind");
		close(sockfd);
		return EXIT_FAILURE;
	}

	struct sockaddr_in broker;
	memset(&broker, 0, sizeof(broker));
	broker.sin_family = AF_INET;
	broker.sin_port = htons((uint16_t)broker_port);
	if (inet_pton(AF_INET, broker_ip, &broker.sin_addr) != 1) {
		fprintf(stderr, "Dirección IP del broker inválida: %s\n", broker_ip);
		close(sockfd);
		return EXIT_FAILURE;
	}

	// Enviar mensaje de suscripción
	char submsg[256];
	int n = snprintf(submsg, sizeof(submsg), "SUB %s", topic);
	if (n < 0 || n >= (int)sizeof(submsg)) {
		fprintf(stderr, "Tema demasiado largo\n");
		close(sockfd);
		return EXIT_FAILURE;
	}
	if (sendto(sockfd, submsg, (size_t)n, 0, 
	          (struct sockaddr *)&broker, sizeof(broker)) < 0) {
		perror("sendto");
		close(sockfd);
		return EXIT_FAILURE;
	}

	printf("[SUBSCRIBER] Suscrito a '%s' en %s:%d\n", topic, broker_ip, broker_port);
	printf("Presione Ctrl+C para salir.\n");

	char buf[MAX_DATAGRAM];
	while (keep_running) {
		struct sockaddr_in src;
		socklen_t srclen = sizeof(src);
		ssize_t r = recvfrom(sockfd, buf, sizeof(buf) - 1, 0, 
		                     (struct sockaddr *)&src, &srclen);
		if (r < 0) {
			if (errno == EINTR && !keep_running) break;
			perror("recvfrom");
			continue;
		}
		buf[r] = '\0';
		rstrip(buf);

		// Solo aceptar mensajes del broker
		if (src.sin_addr.s_addr != broker.sin_addr.s_addr || 
		    src.sin_port != broker.sin_port) {
			continue;
		}

		if (strncmp(buf, "MSG ", 4) == 0) {
			const char *p = buf + 4;
			const char *bar = strchr(p, '|');
			if (!bar) continue;
			
			char topic_in[128];
			size_t tlen = (size_t)(bar - p);
			if (tlen == 0 || tlen >= sizeof(topic_in)) continue;
			memcpy(topic_in, p, tlen);
			topic_in[tlen] = '\0';
			const char *payload = bar + 1;
			
			// Verificar que el tema coincida
			if (strncmp(topic_in, topic, sizeof(topic_in)) != 0) continue;
			printf("[%s] %s\n", topic_in, payload);
		}
	}

	printf("\n[SUBSCRIBER] Desconectando.\n");
	close(sockfd);
	return EXIT_SUCCESS;
}