// --- Definiciones de pines ---
const int BOTON_A = 2;      // Pin del botón A
const int BOTON_B = 3;      // Pin del botón B  
const int BOTON_C = 4;      // Pin del botón C
const int LED_VERDE = 7;    // Pin del LED verde
const int LED_AMARILLO = 6; // Pin del LED amarillo
const int LED_ROJO = 5;     // Pin del LED rojo

// --- Constantes del sistema ---
const int TAMANO_BUFFER = 16;           // Tamaño máximo del buffer (16 espacios)
const int UMBRAL_ADVERTENCIA = 8;       // Cuando hay 8 teclas, se enciende amarillo
const int UMBRAL_CRITICO = 12;          // Cuando hay 12 teclas, se enciende rojo
const unsigned long RETENCION_PRIORIDAD = 3000UL; // Tiempo para cambiar prioridad (3 segundos)
const unsigned long INTERVALO_CONSUMIDOR = 12000UL; // Cada 12 segundos se consume una tecla

// --- Buffer circular y variables asociadas ---
// Estructura para guardar cada tecla en el buffer
struct EntradaBuffer {
  char tecla;                // Letra de la tecla (A, B o C)
  int prioridad;             // Nivel de importancia (1, 2 o 3)
  int numeroSecuencia;       // Número que identifica cada tecla (A1, A2, A3, etc.)
  unsigned long tiempoIngreso; // Momento en que se presionó la tecla
};

EntradaBuffer bufferCircular[TAMANO_BUFFER]; // Array que funciona como buffer circular
int cabeza = 0;    // Posición donde se agregan nuevas teclas
int cola = 0;      // Posición de donde se sacan las teclas para consumir
int contador = 0;  // Cuántas teclas hay actualmente en el buffer

// --- Prioridad dinámica y contadores ---
int prioridadActual[3] = {1, 1, 1};          // Prioridad actual de cada botón (A,B,C)
int contadorSecuencia[3] = {0, 0, 0};        // Cuenta cuántas veces se ha presionado cada tecla

unsigned long presionInicio[3] = {0, 0, 0};  // Cuándo empezó a presionarse cada botón
bool botonPrevio[3] = {true, true, true};    // Estado anterior de cada botón
bool subidaPrioridad[3] = {false, false, false}; // Si se está cambiando la prioridad

const char teclas[] = {'A', 'B', 'C'};       // Letras de los botones

// --- Consumidor ---
unsigned long ultimoConsumo = 0;  // Cuándo fue la última vez que se consumió una tecla

void setup() {
  // Configurar pines de entrada para botones (con resistencia pull-up)
  pinMode(BOTON_A, INPUT_PULLUP);
  pinMode(BOTON_B, INPUT_PULLUP);
  pinMode(BOTON_C, INPUT_PULLUP);
  
  // Configurar pines de salida para LEDs
  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_AMARILLO, OUTPUT);
  pinMode(LED_ROJO, OUTPUT);
  
  Serial.begin(9600);
  Serial.println("Sistema Inicializado. Usa los botones para simular teclas/prioridades.");
  
  actualizarLEDs();        // Encender el LED correspondiente al estado inicial
  ultimoConsumo = millis(); // Iniciar el contador del consumidor
}

void loop() {
  // Revisar constantemente los tres botones
  for (int i = 0; i < 3; i++) {
    int pin = BOTON_A + i;  // Calcula el pin (2, 3 o 4)
    bool presionado = digitalRead(pin) == LOW; // TRUE si el botón está presionado

    // Si acabo de presionar el botón
    if (presionado && botonPrevio[i]) {
      presionInicio[i] = millis();     // Guardo el momento en que empecé a presionar
      botonPrevio[i] = false;          // Marco que ya no es una pulsación nueva
      subidaPrioridad[i] = false;      // Reseteo el flag de cambio de prioridad
    }

    // Si mantengo presionado el botón por más de 3 segundos
    if (presionado && !botonPrevio[i] && !subidaPrioridad[i]) {
      if ((millis() - presionInicio[i] > RETENCION_PRIORIDAD)) {
        // Cambio la prioridad: 1→2→3→1 (ciclo)
        prioridadActual[i] = (prioridadActual[i] % 3) + 1;
        
        Serial.print("Botón "); Serial.print(teclas[i]);
        Serial.print(" prioridad ahora es: "); Serial.println(prioridadActual[i]);
        
        // Actualizo TODAS las teclas de este tipo en el buffer y reordeno
        actualizarYReorganizarBuffer(teclas[i], prioridadActual[i]);
        subidaPrioridad[i] = true; // Marco que ya cambié la prioridad
      }
    }

    // Si acabo de soltar el botón
    if (!presionado && !botonPrevio[i]) {
      // Si no fue un cambio de prioridad, agrego una tecla normal
      if (!subidaPrioridad[i]) {
        contadorSecuencia[i]++; // Aumento el contador para esta tecla
        simularTecla(teclas[i], prioridadActual[i], contadorSecuencia[i]);
      }
      botonPrevio[i] = true; // Marco que el botón está listo para otra pulsación
    }
  }

  // Consumidor automático: cada 12 segundos saca una tecla del buffer
  if (millis() - ultimoConsumo > INTERVALO_CONSUMIDOR) {
    consumirBuffer();
    ultimoConsumo = millis();
  }

  actualizarLEDs(); // Actualizo los LEDs según cuántas teclas hay
  
  // Cada 6 segundos muestro en pantalla cómo está el buffer
  static unsigned long ultimaImpression = 0;
  if (millis() - ultimaImpression > 6000) {
    imprimirBuffer();
    ultimaImpression = millis();
  }
  
  delay(50); // Pequeña pausa para no saturar el procesador
}

// Función para agregar una tecla al buffer
void simularTecla(char tecla, int prioridad, int secuencia) {
  // Solo agrego si hay espacio en el buffer
  if (contador < TAMANO_BUFFER) {
    // Guardo la tecla en la posición de la cabeza
    bufferCircular[cabeza].tecla = tecla;
    bufferCircular[cabeza].prioridad = prioridad;
    bufferCircular[cabeza].numeroSecuencia = secuencia;
    bufferCircular[cabeza].tiempoIngreso = millis();
    
    // Muevo la cabeza a la siguiente posición (y vuelvo al inicio si llego al final)
    cabeza = (cabeza + 1) % TAMANO_BUFFER;
    contador++; // Aumento el contador de teclas
    
    Serial.print("Tecla: "); Serial.print(tecla); Serial.print(secuencia);
    Serial.print(" | Prioridad: "); Serial.print(prioridad);
    Serial.print(" | Buffer: "); Serial.print(contador); Serial.print("/"); Serial.println(TAMANO_BUFFER);
    
    // Reordeno el buffer para que las teclas con mayor prioridad estén primero
    reorganizarBufferCompleto();
  } else {
    Serial.println("BUFFER LLENO! No se puede agregar más teclas.");
  }
}

// Función para cambiar la prioridad de TODAS las teclas de un tipo y reordenar
void actualizarYReorganizarBuffer(char tecla, int nuevaPrioridad) {
  // 1. Busco todas las teclas de este tipo en el buffer y les cambio la prioridad
  int idx = cola;
  for (int i = 0; i < contador; i++) {
    if (bufferCircular[idx].tecla == tecla) {
      bufferCircular[idx].prioridad = nuevaPrioridad;
    }
    idx = (idx + 1) % TAMANO_BUFFER;
  }
  
  // 2. Vuelvo a ordenar todo el buffer
  reorganizarBufferCompleto();
}

// Función para ordenar el buffer por prioridad y tiempo
void reorganizarBufferCompleto() {
  if (contador <= 1) return; // Si hay 0 o 1 tecla, no necesito ordenar
  
  // Creo un array temporal para trabajar más fácil
  EntradaBuffer temp[TAMANO_BUFFER];
  int tempCount = 0;
  
  // Copio todas las teclas del buffer circular al array temporal
  int idx = cola;
  for (int i = 0; i < contador; i++) {
    temp[tempCount++] = bufferCircular[idx];
    idx = (idx + 1) % TAMANO_BUFFER;
  }
  
  // Ordeno las teclas: primero por prioridad (más alta primero) y luego por tiempo (más antigua primero)
  for (int i = 0; i < tempCount - 1; i++) {
    for (int j = i + 1; j < tempCount; j++) {
      // Si j tiene mayor prioridad que i, O si tienen misma prioridad pero j es más vieja
      if (temp[j].prioridad > temp[i].prioridad || 
          (temp[j].prioridad == temp[i].prioridad && 
           temp[j].tiempoIngreso < temp[i].tiempoIngreso)) {
        // Intercambio las posiciones
        EntradaBuffer swap = temp[i];
        temp[i] = temp[j];
        temp[j] = swap;
      }
    }
  }
  
  // Copio el array ordenado de vuelta al buffer circular
  cabeza = cola; // Empiezo desde la cola
  for (int i = 0; i < tempCount; i++) {
    bufferCircular[cabeza] = temp[i];
    cabeza = (cabeza + 1) % TAMANO_BUFFER;
  }
  
  Serial.println("Buffer reorganizado por prioridades");
}

// Función para sacar una tecla del buffer (consumirla)
void consumirBuffer() {
  if (contador > 0) {
    // Saco la tecla que está en la cola (que debería ser la de mayor prioridad)
    char teclaConsumida = bufferCircular[cola].tecla;
    int secuenciaConsumida = bufferCircular[cola].numeroSecuencia;
    int prioridadConsumida = bufferCircular[cola].prioridad;
    
    Serial.print("[CONSUMIDOR] Liberando: ");
    Serial.print(teclaConsumida); Serial.print(secuenciaConsumida);
    Serial.print(" Prioridad: "); Serial.print(prioridadConsumida);
    
    // Muevo la cola a la siguiente posición
    cola = (cola + 1) % TAMANO_BUFFER;
    contador--; // Disminuyo el contador de teclas
    
    Serial.print(" | Teclas restantes: "); Serial.println(contador);
    
    // Verifico si necesito reiniciar algunos contadores
    verificarYReiniciarContadores();
  } else {
    Serial.println("[CONSUMIDOR] Buffer vacío, nada que consumir");
  }
}

// Función para reiniciar contadores cuando ya no hay teclas de un tipo
void verificarYReiniciarContadores() {
  // Reviso cada tipo de tecla (A, B, C)
  for (int i = 0; i < 3; i++) {
    bool existe = false;
    // Busco en el buffer si hay alguna tecla de este tipo
    int idx = cola;
    for (int j = 0; j < contador; j++) {
      if (bufferCircular[idx].tecla == teclas[i]) {
        existe = true;
        break; // Encontré una, no necesito seguir buscando
      }
      idx = (idx + 1) % TAMANO_BUFFER;
    }
    // Si no hay teclas de este tipo en el buffer, reinicio sus contadores
    if (!existe) {
      contadorSecuencia[i] = 0;
      prioridadActual[i] = 1;
      Serial.print("Contador "); Serial.print(teclas[i]); Serial.println(" reiniciado a 0");
    }
  }
}

// Función para mostrar en pantalla el estado actual del buffer
void imprimirBuffer() {
  Serial.println("=== ESTADO DEL BUFFER ===");
  Serial.print("Elementos: "); Serial.println(contador);
  Serial.print("Prioridades - A:"); Serial.print(prioridadActual[0]);
  Serial.print(" B:"); Serial.print(prioridadActual[1]);
  Serial.print(" C:"); Serial.println(prioridadActual[2]);
  
  Serial.print("Contenido: ");
  if (contador == 0) {
    Serial.println("VACÍO");
  } else {
    // Muestro todas las teclas en el formato [A1:3] [B2:1] etc.
    int idx = cola;
    for (int i = 0; i < contador; i++) {
      Serial.print("["); 
      Serial.print(bufferCircular[idx].tecla);
      Serial.print(bufferCircular[idx].numeroSecuencia);
      Serial.print(":");
      Serial.print(bufferCircular[idx].prioridad);
      Serial.print("] ");
      idx = (idx + 1) % TAMANO_BUFFER;
    }
    Serial.println();
  }
  Serial.println("========================");
}

// Función para controlar los LEDs según cuántas teclas hay en el buffer
void actualizarLEDs() {
  // Apago todos los LEDs primero
  digitalWrite(LED_VERDE, LOW);
  digitalWrite(LED_AMARILLO, LOW);
  digitalWrite(LED_ROJO, LOW);
  
  // Enciendo el LED correspondiente:
  if (contador < UMBRAL_ADVERTENCIA) {
    digitalWrite(LED_VERDE, HIGH);    // Verde: menos de 8 teclas (normal)
  } else if (contador < UMBRAL_CRITICO) {
    digitalWrite(LED_AMARILLO, HIGH); // Amarillo: entre 8 y 11 teclas (advertencia)
  } else {
    digitalWrite(LED_ROJO, HIGH);     // Rojo: 12 o más teclas (crítico)
  }
}
