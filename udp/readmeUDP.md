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
   - Genera mensajes asociados a temas específicos
   - Envía mensajes al broker en formato "PUB tema|mensaje"
   - Modo interactivo: lectura desde stdin
   - Modo automático: envío de N mensajes con intervalo configurable

3. **Subscriber UDP** (`subscriber_udp.c`)
   - Se suscribe a temas específicos
   - Recibe mensajes reenviados por el broker
   - Filtra mensajes por tema y origen (solo broker)
   - Muestra mensajes en formato "[tema] contenido"

## Protocolo de Comunicación

### Comandos del Protocolo

- **SUB tema**: Suscripción a un tema específico
- **PUB tema|mensaje**: Publicación de un mensaje en un tema
- **MSG tema|mensaje**: Mensaje reenviado por el broker a suscriptores

### Formato de Mensajes

```
SUB futbol                    # Suscripción al tema "futbol"
PUB futbol|Mensaje 1   # Publicación en tema "futbol"
MSG futbol|Mensaje 1   # Reenvío del broker
```

## Estructura de Datos

### Broker UDP

```c
typedef struct {
    struct sockaddr_in addr;    // Dirección del suscriptor
    bool in_use;               // Estado del slot
} Subscriber;

// Arrays globales
static char topics[MAX_TOPICS][MAX_TOPIC_LEN];
static Subscriber subscribers[MAX_TOPICS][MAX_SUBSCRIBERS_PER_TOPIC];
```

### Constantes de Configuración

```c
#define DEFAULT_PORT 9000                    // Puerto por defecto
#define MAX_TOPICS 64                        // Máximo temas simultáneos
#define MAX_TOPIC_LEN 64                     // Longitud máxima de tema
#define MAX_SUBSCRIBERS_PER_TOPIC 256        // Máximo suscriptores por tema
#define MAX_DATAGRAM 2048                     // Tamaño máximo de datagrama
```

## Funciones Principales

### Broker UDP

- `find_topic_index()`: Busca índice de un tema existente
- `ensure_topic_index()`: Crea tema si no existe
- `add_subscriber()`: Agrega suscriptor evitando duplicados
- `forward_message()`: Reenvía mensaje a todos los suscriptores del tema

### Publisher UDP

- Modo automático: envío de N mensajes con intervalo
- Modo interactivo: lectura continua desde stdin
- Manejo de parámetros: `--count N`, `--interval-ms M`

### Subscriber UDP

- Suscripción automática al iniciar
- Filtrado estricto de mensajes por tema y origen
- Manejo de señales para terminación limpia

## Compilación y Ejecución

### Compilación

```bash
make                    # Compila todos los programas
make clean             # Limpia archivos compilados
```

### Ejecución

```bash
# Terminal 1: Broker
./bin/broker_udp 9000

# Terminal 2: Subscriber
./bin/subscriber_udp 127.0.0.1 9000 futbol

# Terminal 3: Publisher
./bin/publisher_udp 127.0.0.1 9000 futbol --count 10
```

