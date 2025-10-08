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

#define DEFAULT_PORT 9000
#define MAX_TOPICS 64
#define MAX_TOPIC_LEN 64
#define MAX_SUBSCRIBERS_PER_TOPIC 256
#define MAX_DATAGRAM 2048

typedef struct {
	struct sockaddr_in addr;
	bool in_use;
} Subscriber;

static char topics[MAX_TOPICS][MAX_TOPIC_LEN];
static int num_topics = 0;
static Subscriber subscribers[MAX_TOPICS][MAX_SUBSCRIBERS_PER_TOPIC];
static volatile sig_atomic_t keep_running = 1;

static void handle_sigint(int sig) {
	(void)sig;
	keep_running = 0;
}

static void rstrip(char *s) {
	int n = strlen(s);
	while (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r' || s[n-1] == ' ' || s[n-1] == '\t')) {
		s[--n] = '\0';
	}
}

static int find_topic_index(const char *topic) {
	for (int i = 0; i < num_topics; ++i) {
		if (strncmp(topics[i], topic, MAX_TOPIC_LEN) == 0) {
			return i;
		}
	}
	return -1;
}

static int ensure_topic_index(const char *topic) {
	int idx = find_topic_index(topic);
	if (idx >= 0) return idx;
	if (num_topics >= MAX_TOPICS) return -1;
	
	strncpy(topics[num_topics], topic, MAX_TOPIC_LEN - 1);
	topics[num_topics][MAX_TOPIC_LEN - 1] = '\0';
	
	// Inicializar slots de suscriptores
	for (int j = 0; j < MAX_SUBSCRIBERS_PER_TOPIC; ++j) {
		subscribers[num_topics][j].in_use = false;
	}
	return num_topics++;
}

static void add_subscriber(int topic_idx, const struct sockaddr_in *addr) {
	// Evitar duplicados
	for (int i = 0; i < MAX_SUBSCRIBERS_PER_TOPIC; ++i) {
		if (subscribers[topic_idx][i].in_use &&
		    subscribers[topic_idx][i].addr.sin_addr.s_addr == addr->sin_addr.s_addr &&
		    subscribers[topic_idx][i].addr.sin_port == addr->sin_port) {
			return;
		}
	}
	
	// Agregar nuevo suscriptor
	for (int i = 0; i < MAX_SUBSCRIBERS_PER_TOPIC; ++i) {
		if (!subscribers[topic_idx][i].in_use) {
			subscribers[topic_idx][i].addr = *addr;
			subscribers[topic_idx][i].in_use = true;
			return;
		}
	}
	fprintf(stderr, "[WARN] Lista de suscriptores llena para el tema '%s'\n", topics[topic_idx]);
}

static void forward_message(int sockfd, int topic_idx, const char *topic, const char *payload) {
	char outbuf[MAX_DATAGRAM];
	int n = snprintf(outbuf, sizeof(outbuf), "MSG %s|%s", topic, payload);
	if (n < 0) return;
	if (n >= (int)sizeof(outbuf)) {
		fprintf(stderr, "[WARN] Mensaje truncado para el tema '%s'\n", topic);
		n = (int)sizeof(outbuf) - 1;
	}
	
	for (int i = 0; i < MAX_SUBSCRIBERS_PER_TOPIC; ++i) {
		if (!subscribers[topic_idx][i].in_use) continue;
		const struct sockaddr_in *dst = &subscribers[topic_idx][i].addr;
		ssize_t sent = sendto(sockfd, outbuf, (size_t)n, 0, 
		                     (const struct sockaddr *)dst, sizeof(*dst));
		if (sent < 0) {
			perror("sendto");
		}
	}
}

static void usage(const char *prog) {
	fprintf(stderr, "Uso: %s <puerto>\n", prog);
	fprintf(stderr, "Si se omite <puerto>, se usa por defecto %d.\n", DEFAULT_PORT);
}

int main(int argc, char **argv) {
	int port = DEFAULT_PORT;
	if (argc >= 2) {
		port = atoi(argv[1]);
		if (port <= 0 || port > 65535) {
			usage(argv[0]);
			return EXIT_FAILURE;
		}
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

	struct sockaddr_in srv;
	memset(&srv, 0, sizeof(srv));
	srv.sin_family = AF_INET;
	srv.sin_addr.s_addr = htonl(INADDR_ANY);
	srv.sin_port = htons((uint16_t)port);

	if (bind(sockfd, (struct sockaddr *)&srv, sizeof(srv)) < 0) {
		perror("bind");
		close(sockfd);
		return EXIT_FAILURE;
	}

	printf("[BROKER] Broker UDP escuchando en 0.0.0.0:%d\n", port);
	printf("Protocolo: SUB <tema> | PUB <tema>|<mensaje>\n");

	char buf[MAX_DATAGRAM];
	while (keep_running) {
		struct sockaddr_in src;
		socklen_t srclen = sizeof(src);
		ssize_t n = recvfrom(sockfd, buf, sizeof(buf) - 1, 0, 
		                     (struct sockaddr *)&src, &srclen);
		if (n < 0) {
			if (errno == EINTR && !keep_running) break;
			perror("recvfrom");
			continue;
		}
		buf[n] = '\0';
		rstrip(buf);

		if (strncmp(buf, "SUB ", 4) == 0) {
			const char *topic = buf + 4;
			if (*topic == '\0') {
				fprintf(stderr, "[WARN] Tema vacío en SUB\n");
				continue;
			}
			int idx = ensure_topic_index(topic);
			if (idx < 0) {
				fprintf(stderr, "[ERROR] Tabla de temas llena, no se puede agregar '%s'\n", topic);
				continue;
			}
			add_subscriber(idx, &src);
			char ip[INET_ADDRSTRLEN];
			inet_ntop(AF_INET, &src.sin_addr, ip, sizeof(ip));
			printf("[SUB] %s:%u -> '%s'\n", ip, ntohs(src.sin_port), topics[idx]);
			continue;
		}

		if (strncmp(buf, "PUB ", 4) == 0) {
			const char *p = buf + 4;
			const char *bar = strchr(p, '|');
			if (!bar) {
				fprintf(stderr, "[WARN] PUB malformado (falta '|'): %s\n", buf);
				continue;
			}
			char topic[MAX_TOPIC_LEN];
			size_t tlen = (size_t)(bar - p);
			if (tlen == 0 || tlen >= sizeof(topic)) {
				fprintf(stderr, "[WARN] Longitud de tema inválida en PUB\n");
				continue;
			}
			memcpy(topic, p, tlen);
			topic[tlen] = '\0';
			const char *payload = bar + 1;
			int idx = find_topic_index(topic);
			if (idx < 0) {
				// Sin suscriptores aún; se acepta pero no hay nada que reenviar
				continue;
			}
			forward_message(sockfd, idx, topic, payload);
			continue;
		}

		fprintf(stderr, "[WARN] Comando desconocido: %s\n", buf);
	}

	printf("\n[BROKER] Cerrando servidor.\n");
	close(sockfd);
	return EXIT_SUCCESS;
}