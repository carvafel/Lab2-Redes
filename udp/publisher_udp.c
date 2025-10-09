// Definiciones de system calls
#define SYS_read 0
#define SYS_write 1
#define SYS_socket 41
#define SYS_bind 49
#define SYS_sendto 44
#define SYS_exit 60

// Constantes de red
#define AF_INET 2
#define SOCK_DGRAM 2
#define INADDR_ANY 0

// Constantes del programa
#define MAX_DATAGRAM 2048

// Variable para determinar qué publisher ejecutar
// Se puede cambiar durante la compilación con -DPUBLISHER2=1
#ifndef PUBLISHER2
#define PUBLISHER2 0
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

static ssize_t my_read(int fd, void *buf, size_t count) {
    return syscall(SYS_read, fd, (long)buf, count, 0, 0, 0);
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

// Implementación básica de strlen
static int my_strlen(const char *s) {
    int len = 0;
    while (s[len]) len++;
    return len;
}

// Implementación básica de strcmp
static int my_strcmp(const char *s1, const char *s2) {
    while (*s1 && *s2 && *s1 == *s2) {
        s1++;
        s2++;
    }
    return *s1 - *s2;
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

// Función principal simplificada
void _start() {
    const char *broker_ip = "127.0.0.1";
    int broker_port = 9000;
    
    // Configurar topic y puerto según el tipo de publisher
    const char *topic;
    int publisher_port;
    
    if (PUBLISHER2) {
        topic = "basquet";
        publisher_port = 53552;
    } else {
        topic = "futbol";
        publisher_port = 36760;
    }
    
    // Mensajes del Publisher 1
    const char *messages1[] = {
        "¡GOL! Colombia 1-0 Argentina minuto 41' - Freddy Rincón tras asistencia del 'Pibe' Valderrama",
        "Tarjeta amarilla a Diego Simeone por falta dura",
        "Cambio: Argentina - Maradona sale, Batistuta entra",
        "¡GOL! Colombia 2-0 Argentina minuto 49' - Faustino Asprilla con tijera eludiendo a Borelli",
        "Tarjeta roja a Borelli por falta sobre Asprilla",
        "¡GOL! Colombia 3-0 Argentina minuto 72' - Freddy Rincón de primera tras centro de Álvarez",
        "Primer tiempo terminado - Colombia domina 2-0",
        "Segundo tiempo iniciado - Argentina busca reacción desesperada",
        "¡GOL! Colombia 4-0 Argentina minuto 74' - Faustino Asprilla con globito bañando a Goycochea",
        "¡GOL! Colombia 5-0 Argentina minuto 84' - Adolfo Valencia tras pase de Asprilla"
    };
    
    // Mensajes del Publisher 2
    const char *messages2[] = {
        "¡TRIPLE! LeBron James - Lakers 3-0 Gators",
        "Falta personal a Anthony Davis",
        "Cambio: Russell Westbrook sale, Austin Reaves entra",
        "¡DUNK! Anthony Davis - Lakers 5-2 Gators",
        "Rebote defensivo de LeBron James",
        "Falta técnica a Bam Adebayo por protesta",
        "¡TRIPLE! Austin Reaves - Lakers 8-4 Gators",
        "Primer cuarto terminado - Lakers lideran 8-4",
        "Segundo cuarto iniciado - Gators buscan reacción",
        "¡TRIPLE! LeBron James - Lakers 11-6 Gators"
    };
    
    // Usar mensajes según el publisher
    const char **messages = PUBLISHER2 ? messages2 : messages1;
    const char *publisher_name = PUBLISHER2 ? "Publisher2" : "Publisher1";
    int num_messages = 10;

    // Crear socket UDP
    int sockfd = my_socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        my_exit(1);
    }

    // Vincular a puerto específico del publisher
    struct sockaddr_in local;
    my_memset(&local, 0, sizeof(local));
    local.sin_family = AF_INET;
    local.sin_addr = my_htonl(INADDR_ANY);
    local.sin_port = my_htons(publisher_port);
    if (my_bind(sockfd, &local, sizeof(local)) < 0) {
        my_exit(1);
    }

    // Configurar dirección del broker
    struct sockaddr_in broker;
    my_memset(&broker, 0, sizeof(broker));
    broker.sin_family = AF_INET;
    broker.sin_port = my_htons(broker_port);
    my_inet_pton(AF_INET, broker_ip, &broker.sin_addr);

    // Enviar múltiples mensajes
    for (int i = 0; i < num_messages; i++) {
        char buf[MAX_DATAGRAM];
        int pos = 0;
        
        // "PUB "
        buf[pos++] = 'P';
        buf[pos++] = 'U';
        buf[pos++] = 'B';
        buf[pos++] = ' ';
        
        // topic
        const char *t = topic;
        while (*t) {
            buf[pos++] = *t++;
        }
        
        // "|"
        buf[pos++] = '|';
        
        // message
        const char *m = messages[i];
        while (*m) {
            buf[pos++] = *m++;
        }
        
        buf[pos] = 0;

        // Enviar mensaje
        my_sendto(sockfd, buf, pos, 0, &broker, sizeof(broker));
        
        my_write(1, publisher_name, my_strlen(publisher_name));
        my_write(1, " - Message sent: ", 18);
        my_write(1, messages[i], my_strlen(messages[i]));
        my_write(1, "\n", 1);
        
        // Pequeña pausa entre mensajes
        for (volatile int j = 0; j < 1000000; j++);
    }
    
    my_write(1, publisher_name, my_strlen(publisher_name));
    my_write(1, " - All messages sent\n", 22);
    my_exit(0);
}