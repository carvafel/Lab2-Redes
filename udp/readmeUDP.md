# Sistema Pub-Sub UDP - Laboratorio de Redes

## Arquitectura del Sistema

### Componentes Principales

1. **Broker UDP** (`broker_udp.c`)
   - Nodo central que gestiona la distribución de mensajes
   - Maneja suscripciones de clientes a temas específicos
   - Reenvía mensajes de publicadores a suscriptores suscritos
   - Soporte para múltiples temas simultáneos (hasta 64)
   - Soporte para múltiples suscriptores por tema (hasta 256)

2. **Publisher UDP** (`publisher_udp.c`)
   - Genera mensajes asociados al històrico 5 - 0 Colombia Argentina y de un encuentro entre Lakers y Gators
   - Envía mensajes al broker en formato "PUB tema|mensaje"
   - **Dos tipos de publishers**:
     - Publisher1 (Fútbol): Puerto 36760, Topic "futbol"
     - Publisher2 (Básquet): Puerto 53552, Topic "basquet"
   - Envío automático de exactamente 10 mensajes por publisher

3. **Subscriber UDP** (`subscriber_udp.c`)
   - Se suscribe a temas específicos
   - Recibe mensajes reenviados por el broker
   - Filtra mensajes por tema y origen (solo broker)
   - **Dos tipos de subscribers**:
     - Subscriber1 (Fútbol): Puerto 36869, Suscrito a "futbol"
     - Subscriber2 (Básquet): Puerto 48782, Suscrito a "basquet"

## Protocolo de Comunicación

### Comandos del Protocolo

- **SUB tema**: Suscripción a un tema específico
- **PUB tema|mensaje**: Publicación de un mensaje en un tema
- **MSG tema|mensaje**: Mensaje reenviado por el broker a suscriptores

### Formato de Mensajes

```
SUB futbol                    # Suscripción al tema "futbol"
PUB futbol|Gol de Equipo A al minuto 15   # Publicación en tema "futbol"
MSG futbol|Gol de Equipo A al minuto 15   # Reenvío del broker
```

## Estructura de Datos

### Broker UDP

```c
typedef struct {
    struct sockaddr_in addr;    // Dirección del suscriptor
    int in_use;                // Estado del slot
} Subscriber;

// Arrays globales
static char topics[MAX_TOPICS][MAX_TOPIC_LEN];
static Subscriber subscribers[MAX_TOPICS][MAX_SUBSCRIBERS_PER_TOPIC];
static int subscriber_counts[MAX_TOPICS];
```

### Constantes de Configuración

```c
#define DEFAULT_PORT 9000                    // Puerto del broker
#define MAX_TOPICS 64                        // Máximo temas simultáneos
#define MAX_TOPIC_LEN 64                     // Longitud máxima de tema
#define MAX_SUBSCRIBERS_PER_TOPIC 256        // Máximo suscriptores por tema
#define MAX_DATAGRAM 2048                    // Tamaño máximo de datagrama
```

## Implementación Técnica

### System Calls Implementadas

El sistema implementa sus propias funciones de system calls sin usar librerías externas:

```c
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
```

### Funciones Principales

#### Broker UDP
- `find_topic_index()`: Busca índice de un tema existente
- `create_topic()`: Crea un nuevo tema
- `add_subscriber()`: Agrega suscriptor evitando duplicados
- `forward_message()`: Reenvía mensaje a todos los suscriptores del tema

#### Publisher UDP
- **Publisher1**: Envía 10 mensajes de fútbol predefinidos
- **Publisher2**: Envía 10 mensajes de básquet predefinidos
- Configuración automática de puerto según tipo
- Vinculación automática a puerto específico

#### Subscriber UDP
- **Subscriber1**: Se suscribe a "futbol", puerto 36869
- **Subscriber2**: Se suscribe a "basquet", puerto 48782
- Filtrado estricto de mensajes por tema
- Recepción de hasta 25 mensajes (10 de fútbol + 10 de básquet + extras)

## Compilación y Ejecución

### Compilación

```bash
# Compilar broker
gcc -nostdlib -static -o bin/broker_udp broker_udp.c

# Compilar publisher de fútbol
gcc -nostdlib -static -o bin/publisher_futbol_udp publisher_udp.c

# Compilar publisher de básquet
gcc -nostdlib -static -DPUBLISHER2=1 -o bin/publisher_basquet_udp publisher_udp.c

# Compilar subscriber de fútbol
gcc -nostdlib -static -o bin/subscriber_futbol_udp subscriber_udp.c

# Compilar subscriber de básquet
gcc -nostdlib -static -DSUBSCRIBER2=1 -o bin/subscriber_basquet_udp subscriber_udp.c
```

### Ejecución Simultánea para Demostrar Características UDP

```bash
./bin/broker_udp &
./bin/subscriber_futbol_udp & ./bin/subscriber_basquet_udp & ./bin/publisher_futbol_udp & ./bin/publisher_basquet_udp &
sleep 15
pkill -f "broker_udp|subscriber.*udp"
```

**Nota**: Esta ejecución simultánea es ideal para demostrar:
- **Pérdida de paquetes**: Algunos mensajes pueden no llegar
- **Desorden**: Los mensajes pueden llegar fuera de secuencia
- **Falta de confiabilidad**: No hay confirmación de entrega
- **Competencia de red**: Congestión afecta la entrega



