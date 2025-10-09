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

// Variable para determinar qué subscriber ejecutar
// Se puede cambiar durante la compilación con -DSUBSCRIBER2=1
#ifndef SUBSCRIBER2
#define SUBSCRIBER2 0
#endif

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

// Implementación básica de inet_pton para IPv4
static int my_inet_pton(int af, const char *src, void *dst) {
    if (af != AF_INET) return -1;
    
    uint32_t addr = 0;
    int octet = 0;
    int dots = 0;
    
    while (*src) {
        if (*src >= '0' && *src <= '9') {
            octet = octet * 10 + (*src - '0');
            if (octet > 255) return 0;
        } else if (*src == '.') {
            if (dots >= 3) return 0;
            addr = (addr << 8) | octet;
            octet = 0;
            dots++;
        } else {
            return 0;
        }
        src++;
    }
    
    if (dots != 3) return 0;
    addr = (addr << 8) | octet;
    *(uint32_t*)dst = my_htonl(addr);
    return 1;
}

// Función para eliminar espacios en blanco del final
static void rstrip(char *s) {
    int n = my_strlen(s);
    while (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r')) {
        s[--n] = 0;
    }
}

// Función principal simplificada
void _start() {
    const char *broker_ip = "127.0.0.1";
    int broker_port = 9000;
    
    // Configurar topic y puerto según el tipo de subscriber
    const char *topic;
    int subscriber_port;
    
    if (SUBSCRIBER2) {
        topic = "basquet";
        subscriber_port = 48782;
    } else {
        topic = "futbol";
        subscriber_port = 36869;
    }
    
    // Determinar nombre del subscriber
    const char *subscriber_name = SUBSCRIBER2 ? "Subscriber2" : "Subscriber1";

    int sockfd = my_socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        my_exit(1);
    }

    // Vincular a puerto específico del subscriber
    struct sockaddr_in local;
    my_memset(&local, 0, sizeof(local));
    local.sin_family = AF_INET;
    local.sin_addr = my_htonl(INADDR_ANY);
    local.sin_port = my_htons(subscriber_port);
    if (my_bind(sockfd, &local, sizeof(local)) < 0) {
        my_exit(1);
    }

    struct sockaddr_in broker;
    my_memset(&broker, 0, sizeof(broker));
    broker.sin_family = AF_INET;
    broker.sin_port = my_htons(broker_port);
    if (my_inet_pton(AF_INET, broker_ip, &broker.sin_addr) != 1) {
        my_exit(1);
    }

    // Enviar mensaje de suscripción
    char submsg[256];
    int pos = 0;
    
    // "SUB "
    submsg[pos++] = 'S';
    submsg[pos++] = 'U';
    submsg[pos++] = 'B';
    submsg[pos++] = ' ';
    
    // topic
    const char *t = topic;
    while (*t) {
        submsg[pos++] = *t++;
    }
    
    submsg[pos] = 0;

    if (my_sendto(sockfd, submsg, pos, 0, &broker, sizeof(broker)) < 0) {
        my_exit(1);
    }

    my_write(1, subscriber_name, my_strlen(subscriber_name));
    my_write(1, " - Subscribed to topic: ", 25);
    my_write(1, topic, my_strlen(topic));
    my_write(1, "\n", 1);

    // Esperar múltiples mensajes
    char buf[MAX_DATAGRAM];
    struct sockaddr_in src;
    socklen_t srclen = sizeof(src);
    int message_count = 0;
    
    while (message_count < 15) { // Esperar hasta 15 mensajes
        ssize_t r = my_recvfrom(sockfd, buf, sizeof(buf) - 1, 0, &src, &srclen);
        if (r > 0) {
            buf[r] = 0;
            rstrip(buf);
            
            if (my_strncmp(buf, "MSG ", 4) == 0) {
                message_count++;
                my_write(1, subscriber_name, my_strlen(subscriber_name));
                my_write(1, " - Message ", 12);
                // Convertir número a string simple
                char num_str[10];
                int temp = message_count;
                int digits = 0;
                if (temp == 0) {
                    num_str[0] = '0';
                    digits = 1;
                } else {
                    while (temp > 0) {
                        num_str[digits++] = '0' + (temp % 10);
                        temp /= 10;
                    }
                    // Invertir
                    for (int i = 0; i < digits/2; i++) {
                        char tmp = num_str[i];
                        num_str[i] = num_str[digits-1-i];
                        num_str[digits-1-i] = tmp;
                    }
                }
                num_str[digits] = 0;
                my_write(1, num_str, digits);
                my_write(1, ": ", 2);
                my_write(1, buf, my_strlen(buf));
                my_write(1, "\n", 1);
            }
        }
    }

    my_write(1, subscriber_name, my_strlen(subscriber_name));
    my_write(1, " - Finished receiving messages\n", 33);
    my_exit(0);
}