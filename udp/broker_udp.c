// Definiciones de system calls
#define SYS_write 1
#define SYS_socket 41
#define SYS_bind 49
#define SYS_sendto 44
#define SYS_recvfrom 45
#define SYS_exit 60

// Constantes de red
#define AF_INET 2
#define SOCK_DGRAM 2
#define INADDR_ANY 0

// Constantes del programa
#define MAX_DATAGRAM 2048
#define DEFAULT_PORT 9000
#define MAX_TOPICS 64
#define MAX_TOPIC_LEN 64
#define MAX_SUBSCRIBERS_PER_TOPIC 256

// Estructuras básicas
typedef unsigned int uint32_t;
typedef unsigned short uint16_t;
typedef unsigned long size_t;
typedef int socklen_t;
typedef int ssize_t;

struct sockaddr_in {
    uint16_t sin_family;
    uint16_t sin_port;
    uint32_t sin_addr;
    char sin_zero[8];
};

// Estructura para suscriptores
typedef struct {
    struct sockaddr_in addr;
    int in_use;
} Subscriber;

// Arrays globales para gestión de temas y suscriptores
static char topics[MAX_TOPICS][MAX_TOPIC_LEN];
static int topic_count = 0;
static Subscriber subscribers[MAX_TOPICS][MAX_SUBSCRIBERS_PER_TOPIC];
static int subscriber_counts[MAX_TOPICS];
static int sockfd;

// Función para hacer system calls
static long syscall(long number, long arg1, long arg2, long arg3, long arg4, long arg5, long arg6) {
    long ret;
    __asm__ volatile (
        "movq %1, %%rax\n\t"
        "movq %2, %%rdi\n\t"
        "movq %3, %%rsi\n\t"
        "movq %4, %%rdx\n\t"
        "movq %5, %%r10\n\t"
        "movq %6, %%r8\n\t"
        "movq %7, %%r9\n\t"
        "syscall\n\t"
        "movq %%rax, %0"
        : "=m" (ret)
        : "m" (number), "m" (arg1), "m" (arg2), "m" (arg3), "m" (arg4), "m" (arg5), "m" (arg6)
        : "rax", "rdi", "rsi", "rdx", "r10", "r8", "r9", "rcx", "r11", "memory"
    );
    return ret;
}

// Implementaciones básicas
static void my_exit(int status) {
    syscall(SYS_exit, status, 0, 0, 0, 0, 0);
}

static ssize_t my_write(int fd, const void *buf, size_t count) {
    return syscall(SYS_write, fd, (long)buf, count, 0, 0, 0);
}

static int my_socket(int domain, int type, int protocol) {
    return syscall(SYS_socket, domain, type, protocol, 0, 0, 0);
}

static int my_bind(int sockfd, const struct sockaddr_in *addr, socklen_t addrlen) {
    return syscall(SYS_bind, sockfd, (long)addr, addrlen, 0, 0, 0);
}

static ssize_t my_sendto(int sockfd, const void *buf, size_t len, int flags,
                        const struct sockaddr_in *dest_addr, socklen_t addrlen) {
    return syscall(SYS_sendto, sockfd, (long)buf, len, flags, (long)dest_addr, addrlen);
}

static ssize_t my_recvfrom(int sockfd, void *buf, size_t len, int flags,
                          struct sockaddr_in *src_addr, socklen_t *addrlen) {
    return syscall(SYS_recvfrom, sockfd, (long)buf, len, flags, (long)src_addr, (long)addrlen);
}

// Implementación básica de strlen
static int my_strlen(const char *s) {
    int len = 0;
    while (s[len]) len++;
    return len;
}

// Implementación básica de strncmp
static int my_strncmp(const char *s1, const char *s2, int n) {
    for (int i = 0; i < n; i++) {
        if (s1[i] != s2[i]) {
            return s1[i] - s2[i];
        }
        if (s1[i] == 0) break;
    }
    return 0;
}

// Implementación básica de strcmp
static int my_strcmp(const char *s1, const char *s2) {
    while (*s1 && *s2 && *s1 == *s2) {
        s1++;
        s2++;
    }
    return *s1 - *s2;
}

// Implementación básica de strchr
static char* my_strchr(const char *s, int c) {
    while (*s) {
        if (*s == c) return (char*)s;
        s++;
    }
    return (*s == c) ? (char*)s : 0;
}

// Implementación básica de memcpy
static void* my_memcpy(void *dest, const void *src, int n) {
    char *d = (char*)dest;
    const char *s = (const char*)src;
    for (int i = 0; i < n; i++) {
        d[i] = s[i];
    }
    return dest;
}

// Implementación básica de memset
static void* my_memset(void *s, int c, int n) {
    char *p = (char*)s;
    for (int i = 0; i < n; i++) {
        p[i] = c;
    }
    return s;
}

// Implementación básica de htons
static uint16_t my_htons(uint16_t hostshort) {
    return ((hostshort & 0xFF) << 8) | ((hostshort >> 8) & 0xFF);
}

// Implementación básica de htonl
static uint32_t my_htonl(uint32_t hostlong) {
    return ((hostlong & 0xFF) << 24) | 
           (((hostlong >> 8) & 0xFF) << 16) |
           (((hostlong >> 16) & 0xFF) << 8) |
           ((hostlong >> 24) & 0xFF);
}

// Función para eliminar espacios en blanco del final
static void rstrip(char *s) {
    int n = my_strlen(s);
    while (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r' || s[n-1] == ' ' || s[n-1] == '\t')) {
        s[--n] = 0;
    }
}

// Función para encontrar el índice de un tema
static int find_topic_index(const char *topic) {
    for (int i = 0; i < topic_count; i++) {
        if (my_strcmp(topics[i], topic) == 0) {
            return i;
        }
    }
    return -1;
}

// Función para crear un nuevo tema
static int create_topic(const char *topic) {
    if (topic_count >= MAX_TOPICS) {
        return -1;
    }
    int len = my_strlen(topic);
    if (len >= MAX_TOPIC_LEN) {
        return -1;
    }
    my_memcpy(topics[topic_count], topic, len);
    topics[topic_count][len] = 0;
    subscriber_counts[topic_count] = 0;
    return topic_count++;
}

// Función para agregar un suscriptor a un tema
static int add_subscriber(int topic_idx, const struct sockaddr_in *addr) {
    if (topic_idx < 0 || topic_idx >= topic_count) {
        return -1;
    }
    if (subscriber_counts[topic_idx] >= MAX_SUBSCRIBERS_PER_TOPIC) {
        return -1;
    }
    
    // Verificar si ya existe
    for (int i = 0; i < subscriber_counts[topic_idx]; i++) {
        if (subscribers[topic_idx][i].addr.sin_addr == addr->sin_addr &&
            subscribers[topic_idx][i].addr.sin_port == addr->sin_port) {
            return 0; // Ya existe
        }
    }
    
    // Agregar nuevo suscriptor
    int idx = subscriber_counts[topic_idx];
    subscribers[topic_idx][idx].addr = *addr;
    subscribers[topic_idx][idx].in_use = 1;
    subscriber_counts[topic_idx]++;
    return 1;
}

// Función para reenviar mensaje a todos los suscriptores de un tema
static void forward_message(int topic_idx, const char *message) {
    if (topic_idx < 0 || topic_idx >= topic_count) {
        return;
    }
    
    char msg_buf[MAX_DATAGRAM];
    int pos = 0;
    
    // "MSG "
    msg_buf[pos++] = 'M';
    msg_buf[pos++] = 'S';
    msg_buf[pos++] = 'G';
    msg_buf[pos++] = ' ';
    
    // topic
    const char *t = topics[topic_idx];
    while (*t) {
        msg_buf[pos++] = *t++;
    }
    
    // "|"
    msg_buf[pos++] = '|';
    
    // message
    const char *m = message;
    while (*m) {
        msg_buf[pos++] = *m++;
    }
    
    msg_buf[pos] = 0;
    
    // Enviar a todos los suscriptores
    for (int i = 0; i < subscriber_counts[topic_idx]; i++) {
        if (subscribers[topic_idx][i].in_use) {
            my_sendto(sockfd, msg_buf, pos, 0, &subscribers[topic_idx][i].addr, sizeof(struct sockaddr_in));
        }
    }
}

// Función principal simplificada
void _start() {
    int port = DEFAULT_PORT;
    
    sockfd = my_socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        my_exit(1);
    }

    struct sockaddr_in srv;
    my_memset(&srv, 0, sizeof(srv));
    srv.sin_family = AF_INET;
    srv.sin_addr = my_htonl(INADDR_ANY);
    srv.sin_port = my_htons(port);

    if (my_bind(sockfd, &srv, sizeof(srv)) < 0) {
        my_exit(1);
    }

    char buf[MAX_DATAGRAM];
    while (1) {
        struct sockaddr_in src;
        socklen_t srclen = sizeof(src);
        ssize_t n = my_recvfrom(sockfd, buf, sizeof(buf) - 1, 0, &src, &srclen);
        if (n < 0) {
            continue;
        }
        buf[n] = 0;
        rstrip(buf);

        // Procesar mensaje SUB
        if (my_strncmp(buf, "SUB ", 4) == 0) {
            const char *topic = buf + 4;
            if (*topic == 0) {
                continue;
            }
            
            int topic_idx = find_topic_index(topic);
            if (topic_idx == -1) {
                topic_idx = create_topic(topic);
            }
            
            if (topic_idx >= 0) {
                add_subscriber(topic_idx, &src);
                my_write(1, "SUB received for topic: ", 24);
                my_write(1, topic, my_strlen(topic));
                my_write(1, "\n", 1);
            }
            continue;
        }

        // Procesar mensaje PUB
        if (my_strncmp(buf, "PUB ", 4) == 0) {
            const char *p = buf + 4;
            const char *bar = my_strchr(p, '|');
            if (!bar) {
                continue;
            }
            char topic[64];
            int tlen = bar - p;
            if (tlen == 0 || tlen >= 64) {
                continue;
            }
            my_memcpy(topic, p, tlen);
            topic[tlen] = 0;
            const char *payload = bar + 1;
            
            int topic_idx = find_topic_index(topic);
            if (topic_idx >= 0) {
                forward_message(topic_idx, payload);
                my_write(1, "PUB received and forwarded: ", 28);
                my_write(1, topic, my_strlen(topic));
                my_write(1, " -> ", 4);
                my_write(1, payload, my_strlen(payload));
                my_write(1, "\n", 1);
            }
            continue;
        }
    }

    my_exit(0);
}