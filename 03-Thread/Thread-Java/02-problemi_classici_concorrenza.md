# 04 - Problemi Classici della Programmazione Concorrente

## 🎯 Obiettivi del Modulo

Al termine di questo modulo comprenderai:
- I problemi fondamentali della programmazione concorrente
- Come riconoscere e prevenire race conditions
- Strategie per evitare deadlock e livelock  
- Gestione di starvation e priority inversion
- Tecniche di debugging per problemi di concorrenza

---

## ⚠️ Panoramica dei Problemi Classici

La programmazione concorrente introduce una serie di problemi che non esistono nell'elaborazione sequenziale. Questi problemi sono **classici** perché:

1. **Universali**: Si manifestano in tutti i linguaggi e sistemi
2. **Ricorrenti**: Appariscono spesso anche in codice ben progettato  
3. **Sottili**: Difficili da rilevare e riprodurre
4. **Critici**: Possono causare malfunzionamenti gravi

---

## 🏃‍♂️ Race Conditions

### 📖 Definizione

Una **Race Condition** si verifica quando il risultato di un programma dipende dal timing relativo di eventi non controllabili (come lo scheduling dei thread).

```
Race Condition = Output dipende da ordine di esecuzione non deterministico
```

### 🧪 Esempio Classico: Contatore Condiviso

```python
import threading
import time

# Variabile globale condivisa
counter = 0

def increment():
    global counter
    for _ in range(100000):
        # PROBLEMA: Operazione non atomica!
        temp = counter    # 1. Leggi valore
        temp = temp + 1   # 2. Incrementa  
        counter = temp    # 3. Scrivi valore

# Due thread che incrementano simultaneamente
thread1 = threading.Thread(target=increment)
thread2 = threading.Thread(target=increment)

thread1.start()
thread2.start()

thread1.join()
thread2.join()

print(f"Risultato: {counter}")  
# Atteso: 200000, Reale: valore casuale < 200000
```

### 📊 Visualizzazione del Problema

```
Timeline Problematica:

Thread 1          Thread 2          Counter
--------          --------          -------
read(0)                               0
                  read(0)             0  
increment(1)                          0
                  increment(1)        0
write(1)                              1  ← Solo 1 incremento!
                  write(1)            1  ← Perso 1 incremento!
```

### 🔧 Soluzione: Sincronizzazione

```python
import threading

counter = 0
lock = threading.Lock()

def safe_increment():
    global counter
    for _ in range(100000):
        with lock:  # Sezione critica
            counter += 1  # Operazione atomica protetta

# Ora è thread-safe
thread1 = threading.Thread(target=safe_increment)
thread2 = threading.Thread(target=safe_increment)

thread1.start()
thread2.start()
thread1.join()
thread2.join()

print(f"Risultato sicuro: {counter}")  # Sempre 200000
```

### 🎯 Come Identificare Race Conditions

**Sintomi:**
- ✅ Risultati diversi tra esecuzioni
- ✅ Valori "impossibili" nelle variabili
- ✅ Problemi solo sotto carico
- ✅ Comportamento non deterministico

**Tool di Rilevazione:**
- **Thread Sanitizer** (TSan)
- **Helgrind** (Valgrind)
- **Intel Inspector**
- **Logging dettagliato** con timestamp

---

## 🔒 Deadlock

### 📖 Definizione

Un **Deadlock** si verifica quando due o più thread si bloccano indefinitamente, ognuno aspettando che l'altro rilasci una risorsa.

### 🧪 Esempio Classico: Problema dei Filosofi Pensatori

```python
import threading
import time

# Due risorse (forchette)
fork_a = threading.Lock()
fork_b = threading.Lock()

def philosopher_1():
    print("Filosofo 1: Prendo forchetta A")
    fork_a.acquire()
    
    time.sleep(1)  # Simula pensiero
    
    print("Filosofo 1: Provo a prendere forchetta B")
    fork_b.acquire()  # ← BLOCCO! Filosofo 2 ha già B
    
    # Mangia (mai raggiunto)
    print("Filosofo 1: Mangio")
    
    fork_b.release()
    fork_a.release()

def philosopher_2():
    print("Filosofo 2: Prendo forchetta B")
    fork_b.acquire()
    
    time.sleep(1)  # Simula pensiero
    
    print("Filosofo 2: Provo a prendere forchetta A")  
    fork_a.acquire()  # ← BLOCCO! Filosofo 1 ha già A
    
    # Mangia (mai raggiunto)
    print("Filosofo 2: Mangio")
    
    fork_a.release()
    fork_b.release()

# DEADLOCK GARANTITO!
thread1 = threading.Thread(target=philosopher_1)
thread2 = threading.Thread(target=philosopher_2)

thread1.start()
thread2.start()

# Il programma si bloccherà qui forever
thread1.join()
thread2.join()
```

### 🛡️ Condizioni per il Deadlock (Coffman Conditions)

Un deadlock si verifica quando **tutte e quattro** queste condizioni sono presenti:

1. **Mutua Esclusione**: Risorse non condivisibili
2. **Hold and Wait**: Thread tengono risorse mentre aspettano altre
3. **No Preemption**: Risorse non possono essere forzatamente rilasciate
4. **Circular Wait**: Catena circolare di attese

### 🔧 Strategie di Prevenzione

#### 1. **Ordinamento delle Risorse**
```python
import threading

fork_a = threading.Lock()
fork_b = threading.Lock()

def safe_philosopher(name, first_fork, second_fork):
    print(f"{name}: Prendo prima forchetta")
    first_fork.acquire()
    
    print(f"{name}: Prendo seconda forchetta")
    second_fork.acquire()
    
    print(f"{name}: Mangio!")
    time.sleep(1)
    
    second_fork.release()
    first_fork.release()
    print(f"{name}: Finito")

# Ordinamento consistente: sempre A prima di B
thread1 = threading.Thread(target=safe_philosopher, 
                          args=("Filosofo 1", fork_a, fork_b))
thread2 = threading.Thread(target=safe_philosopher,
                          args=("Filosofo 2", fork_a, fork_b))

# Nessun deadlock possibile!
```

#### 2. **Timeout con Context Manager**
```python
import threading
from contextlib import contextmanager

@contextmanager
def acquire_locks_with_timeout(locks, timeout=5):
    acquired = []
    try:
        for lock in locks:
            if lock.acquire(timeout=timeout):
                acquired.append(lock)
            else:
                raise TimeoutError("Impossibile acquisire tutti i lock")
        yield
    finally:
        # Rilascia in ordine inverso
        for lock in reversed(acquired):
            lock.release()

def safe_philosopher_timeout(name):
    try:
        with acquire_locks_with_timeout([fork_a, fork_b]):
            print(f"{name}: Mangio!")
            time.sleep(1)
    except TimeoutError:
        print(f"{name}: Timeout! Riprovo...")
```

#### 3. **Banker's Algorithm (Deadlock Avoidance)**
```python
class BankersAlgorithm:
    def __init__(self, processes, resources):
        self.processes = processes
        self.resources = resources
        self.allocation = [[0]*resources for _ in range(processes)]
        self.max_need = [[0]*resources for _ in range(processes)]
        self.available = [0]*resources
    
    def is_safe_state(self):
        # Simula allocazione per verificare stato sicuro
        work = self.available[:]
        finish = [False] * self.processes
        
        while True:
            found = False
            for i in range(self.processes):
                if not finish[i]:
                    need = [self.max_need[i][j] - self.allocation[i][j] 
                           for j in range(self.resources)]
                    
                    if all(need[j] <= work[j] for j in range(self.resources)):
                        # Processo può completare
                        for j in range(self.resources):
                            work[j] += self.allocation[i][j]
                        finish[i] = True
                        found = True
            
            if not found:
                break
        
        return all(finish)
    
    def request_resources(self, process, request):
        # Verifica se richiesta porta a stato sicuro
        if self.is_safe_state():
            # Alloca risorse
            for i in range(self.resources):
                self.allocation[process][i] += request[i]
                self.available[i] -= request[i]
            return True
        return False
```

---

## 🔄 Livelock

### 📖 Definizione

Un **Livelock** si verifica quando thread cambiano continuamente stato in risposta ad altri thread, ma nessuno fa progresso effettivo.

### 🧪 Esempio: Due Persone Cortesi

```python
import threading
import time
import random

class PolitePhilosopher:
    def __init__(self, name, left_fork, right_fork):
        self.name = name
        self.left_fork = left_fork
        self.right_fork = right_fork
        self.eating = False
    
    def dine(self):
        for attempt in range(10):
            print(f"{self.name}: Tentativo {attempt+1}")
            
            # Prova a prendere forchetta sinistra
            if self.left_fork.acquire(timeout=1):
                print(f"{self.name}: Ho la forchetta sinistra")
                
                # Prova a prendere forchetta destra
                if self.right_fork.acquire(timeout=1):
                    print(f"{self.name}: Mangio!")
                    self.eating = True
                    time.sleep(2)
                    self.eating = False
                    
                    self.right_fork.release()
                    self.left_fork.release()
                    return  # Successo!
                else:
                    # Cortesia: rilascio la sinistra
                    print(f"{self.name}: Non riesco a prendere la destra, rilascio tutto")
                    self.left_fork.release()
                    time.sleep(random.uniform(0.1, 0.5))  # Pausa casuale
            else:
                print(f"{self.name}: Non riesco a prendere la sinistra")
                time.sleep(random.uniform(0.1, 0.5))
        
        print(f"{self.name}: Rinuncio!")

# LIVELOCK: Entrambi continuano a cedere all'altro!
fork1 = threading.Lock()
fork2 = threading.Lock()

phil1 = PolitePhilosopher("Alice", fork1, fork2)
phil2 = PolitePhilosopher("Bob", fork2, fork1)

thread1 = threading.Thread(target=phil1.dine)
thread2 = threading.Thread(target=phil2.dine)

thread1.start()
thread2.start()

thread1.join()
thread2.join()
```

### 🔧 Soluzioni al Livelock

1. **Backoff Esponenziale**
```python
def exponential_backoff_dine(self):
    backoff = 0.1
    for attempt in range(10):
        if self.try_to_eat():
            return
        
        time.sleep(backoff)
        backoff *= 2  # Aumenta pausa esponenzialmente
```

2. **Jitter Casuale**
```python
def random_jitter_dine(self):
    for attempt in range(10):
        if self.try_to_eat():
            return
        
        # Pausa casuale per rompere sincronizzazione
        time.sleep(random.uniform(0.1, 1.0))
```

3. **Priorità Asimmetrica**
```python
def priority_dine(self):
    # Filosofo con ID più alto ha priorità
    if self.id > other_philosopher.id:
        priority_pause = 0.1
    else:
        priority_pause = 0.5
    
    time.sleep(priority_pause)
    # Poi prova acquisizione...
```

---

## 😵 Starvation

### 📖 Definizione

**Starvation** si verifica quando un thread non riesce mai ad accedere a risorse condivise perché altri thread le monopolizzano continuamente.

### 🧪 Esempio: Reader-Writer con Starvation

```python
import threading
import time

class UnfairReaderWriter:
    def __init__(self):
        self.read_count = 0
        self.read_lock = threading.Lock()
        self.write_lock = threading.Lock()
    
    def read(self, reader_id):
        # Reader acquisisce lock
        with self.read_lock:
            self.read_count += 1
            if self.read_count == 1:
                self.write_lock.acquire()  # Primo reader blocca writer
        
        # Lettura (sezione critica)
        print(f"Reader {reader_id}: leggendo...")
        time.sleep(1)
        
        # Reader rilascia
        with self.read_lock:
            self.read_count -= 1
            if self.read_count == 0:
                self.write_lock.release()  # Ultimo reader sblocca writer
    
    def write(self, writer_id):
        # Writer deve aspettare che non ci siano reader
        with self.write_lock:
            print(f"Writer {writer_id}: scrivendo...")
            time.sleep(2)

# PROBLEMA: Se arrivano continuamente reader, 
# il writer non scriverà mai!
rw = UnfairReaderWriter()

# Molti reader
for i in range(10):
    threading.Thread(target=rw.read, args=(i,)).start()
    time.sleep(0.1)  # Reader arrivano continuamente

# Writer starved!
threading.Thread(target=rw.write, args=(1,)).start()
```

### 🔧 Soluzione: Fair Reader-Writer

```python
import threading

class FairReaderWriter:
    def __init__(self):
        self.read_count = 0
        self.read_lock = threading.Lock()
        self.write_lock = threading.Lock()
        self.service_lock = threading.Lock()  # Fairness queue
    
    def read(self, reader_id):
        # Tutti passano da service_lock per fairness
        with self.service_lock:
            with self.read_lock:
                self.read_count += 1
                if self.read_count == 1:
                    self.write_lock.acquire()
        
        print(f"Reader {reader_id}: leggendo...")
        time.sleep(1)
        
        with self.read_lock:
            self.read_count -= 1
            if self.read_count == 0:
                self.write_lock.release()
    
    def write(self, writer_id):
        # Writer usa anche service_lock
        with self.service_lock:
            with self.write_lock:
                print(f"Writer {writer_id}: scrivendo...")
                time.sleep(2)
```

---

## ⏫ Priority Inversion

### 📖 Definizione

**Priority Inversion** si verifica quando un task a alta priorità è bloccato da uno a bassa priorità, mentre un task a priorità media impedisce al task a bassa priorità di completare.

### 🧪 Esempio Classico: Mars Pathfinder

```python
import threading
import time
from queue import PriorityQueue

class TaskScheduler:
    def __init__(self):
        self.shared_resource = threading.Lock()
        self.task_queue = PriorityQueue()
    
    def low_priority_task(self):
        print("Task LOW: Acquisisco risorsa condivisa")
        with self.shared_resource:
            print("Task LOW: Ho la risorsa, lavoro lento...")
            
            # Simula lavoro lungo
            for i in range(10):
                time.sleep(0.5)
                print(f"Task LOW: Step {i}/10")
                
                # Task MEDIUM può interrompere qui!
                # Ma LOW tiene ancora il lock...
    
    def medium_priority_task(self):
        print("Task MEDIUM: Inizio lavoro (senza risorsa condivisa)")
        
        # Lavoro che non richiede risorsa condivisa
        # ma monopolizza CPU
        for i in range(20):
            time.sleep(0.1)
            print(f"Task MEDIUM: Computing {i}/20")
    
    def high_priority_task(self):
        time.sleep(1)  # Arriva dopo che LOW ha già la risorsa
        
        print("Task HIGH: URGENTE! Serve risorsa condivisa!")
        
        # HIGH non può procedere perché LOW ha il lock
        # Ma LOW non può finire perché MEDIUM monopolizza CPU
        with self.shared_resource:
            print("Task HIGH: Finalmente ho la risorsa!")
            time.sleep(0.1)

# Simulazione Priority Inversion
scheduler = TaskScheduler()

# LOW inizia e prende risorsa
low_thread = threading.Thread(target=scheduler.low_priority_task)
low_thread.start()

# MEDIUM inizia e monopolizza CPU  
time.sleep(0.5)
medium_thread = threading.Thread(target=scheduler.medium_priority_task)
medium_thread.start()

# HIGH arriva ma è bloccato
time.sleep(1)
high_thread = threading.Thread(target=scheduler.high_priority_task)
high_thread.start()

# Risultato: HIGH aspetta che MEDIUM finisca!
```

### 🔧 Soluzioni Priority Inversion

#### 1. **Priority Inheritance**
```python
class PriorityInheritanceLock:
    def __init__(self):
        self.lock = threading.Lock()
        self.owner = None
        self.original_priority = None
    
    def acquire(self, requester_priority):
        if self.owner and requester_priority > self.owner.priority:
            # Eredita priorità più alta
            self.owner.inherited_priority = requester_priority
            print(f"Priority inheritance: {self.owner.name} eredita priorità {requester_priority}")
        
        self.lock.acquire()
        self.owner = threading.current_thread()
    
    def release(self):
        if self.owner:
            # Ripristina priorità originale
            self.owner.priority = self.original_priority
        self.owner = None
        self.lock.release()
```

#### 2. **Priority Ceiling**
```python
class PriorityCeilingLock:
    def __init__(self, ceiling_priority):
        self.lock = threading.Lock()
        self.ceiling = ceiling_priority
        self.original_priority = None
    
    def acquire(self):
        current_thread = threading.current_thread()
        
        # Eleva immediatamente alla priorità ceiling
        self.original_priority = current_thread.priority
        current_thread.priority = self.ceiling
        
        self.lock.acquire()
    
    def release(self):
        current_thread = threading.current_thread()
        
        # Ripristina priorità originale
        current_thread.priority = self.original_priority
        
        self.lock.release()
```

---

## 🔍 Tecniche di Debugging

### 1. **Logging Dettagliato**
```python
import logging
import threading
import time

# Configurazione logging thread-safe
logging.basicConfig(
    level=logging.DEBUG,
    format='%(asctime)s [%(threadName)s] %(message)s',
    datefmt='%H:%M:%S.%f'
)

class DebugLock:
    def __init__(self, name):
        self.lock = threading.Lock()
        self.name = name
        self.owner = None
    
    def acquire(self):
        thread_name = threading.current_thread().name
        logging.debug(f"Tentativo acquisizione lock '{self.name}' da {thread_name}")
        
        start_time = time.time()
        self.lock.acquire()
        wait_time = time.time() - start_time
        
        self.owner = thread_name
        logging.debug(f"Lock '{self.name}' acquisito da {thread_name} (attesa: {wait_time:.3f}s)")
    
    def release(self):
        thread_name = threading.current_thread().name
        logging.debug(f"Rilascio lock '{self.name}' da {thread_name}")
        
        self.owner = None
        self.lock.release()
```

### 2. **Deadlock Detection**
```python
import threading
import time
from collections import defaultdict

class DeadlockDetector:
    def __init__(self):
        self.wait_for_graph = defaultdict(set)
        self.lock_owners = {}
        self.detection_lock = threading.Lock()
    
    def thread_waits_for_lock(self, thread_id, lock_id):
        with self.detection_lock:
            if lock_id in self.lock_owners:
                owner = self.lock_owners[lock_id]
                self.wait_for_graph[thread_id].add(owner)
                
                # Controllo cicli
                if self._has_cycle():
                    print(f"DEADLOCK RILEVATO! Grafo: {dict(self.wait_for_graph)}")
                    return True
            return False
    
    def thread_acquires_lock(self, thread_id, lock_id):
        with self.detection_lock:
            self.lock_owners[lock_id] = thread_id
            # Rimuovi dalle attese
            for waiter in self.wait_for_graph:
                self.wait_for_graph[waiter].discard(thread_id)
    
    def thread_releases_lock(self, thread_id, lock_id):
        with self.detection_lock:
            if lock_id in self.lock_owners:
                del self.lock_owners[lock_id]
    
    def _has_cycle(self):
        # DFS per rilevare cicli
        visited = set()
        rec_stack = set()
        
        def dfs(node):
            visited.add(node)
            rec_stack.add(node)
            
            for neighbor in self.wait_for_graph[node]:
                if neighbor not in visited:
                    if dfs(neighbor):
                        return True
                elif neighbor in rec_stack:
                    return True
            
            rec_stack.remove(node)
            return False
        
        for node in self.wait_for_graph:
            if node not in visited:
                if dfs(node):
                    return True
        return False
```

### 3. **Race Condition Detection**
```python
import threading
import time
import random

class RaceDetector:
    def __init__(self):
        self.accesses = []
        self.lock = threading.Lock()
    
    def record_access(self, variable_name, access_type, value=None):
        with self.lock:
            thread_id = threading.get_ident()
            timestamp = time.time()
            
            self.accesses.append({
                'thread': thread_id,
                'variable': variable_name,
                'type': access_type,  # 'read' or 'write'
                'value': value,
                'timestamp': timestamp
            })
    
    def analyze_races(self):
        # Raggruppa per variabile
        by_variable = defaultdict(list)
        for access in self.accesses:
            by_variable[access['variable']].append(access)
        
        races = []
        for var_name, accesses in by_variable.items():
            # Ordina per timestamp
            accesses.sort(key=lambda x: x['timestamp'])
            
            # Cerca pattern di race condition
            for i in range(len(accesses) - 1):
                current = accesses[i]
                next_access = accesses[i + 1]
                
                # Race se: thread diversi, almeno una write, timing ravvicinato
                if (current['thread'] != next_access['thread'] and
                    (current['type'] == 'write' or next_access['type'] == 'write') and
                    next_access['timestamp'] - current['timestamp'] < 0.001):
                    
                    races.append({
                        'variable': var_name,
                        'access1': current,
                        'access2': next_access
                    })
        
        return races

# Uso del detector
detector = RaceDetector()

def worker_function(worker_id):
    global shared_counter
    
    for i in range(1000):
        # Registra lettura
        detector.record_access('shared_counter', 'read', shared_counter)
        temp = shared_counter
        
        # Simula elaborazione
        time.sleep(random.uniform(0.0001, 0.001))
        
        # Registra scrittura
        detector.record_access('shared_counter', 'write', temp + 1)
        shared_counter = temp + 1

# Analisi post-esecuzione
shared_counter = 0
threads = []
for i in range(5):
    t = threading.Thread(target=worker_function, args=(i,))
    threads.append(t)
    t.start()

for t in threads:
    t.join()

# Controllo race conditions
races = detector.analyze_races()
if races:
    print(f"Rilevate {len(races)} possibili race conditions!")
    for race in races[:5]:  # Mostra prime 5
        print(f"Race su {race['variable']}: {race['access1']} -> {race['access2']}")
```

---

## 💡 Best Practices per Evitare Problemi

### ✅ Prevenzione Generale

1. **Minimizza Stato Condiviso**
   ```python
   # ❌ Stato globale condiviso
   global_counter = 0
   
   # ✅ Passa parametri, ritorna risultati
   def process_batch(data_batch):
       return sum(data_batch)
   ```

2. **Usa Strutture Dati Thread-Safe**
   ```python
   # ✅ Queue thread-safe
   import queue
   task_queue = queue.Queue()
   
   # ✅ Collections thread-safe
   from collections import deque
   thread_safe_deque = deque()
   ```

3. **Context Manager per Resource Management**
   ```python
   # ✅ Sempre usa with per lock
   with lock:
       # sezione critica
       shared_resource.modify()
   ```

4. **Timeout per Evitare Blocchi Infiniti**
   ```python
   if lock.acquire(timeout=5):
       try:
           # lavoro
           pass
       finally:
           lock.release()
   else:
       print("Timeout! Possibile deadlock")
   ```

5. **Immutabilità Quando Possibile**
   ```python
   # ✅ Oggetti immutabili sono thread-safe
   from collections import namedtuple
   
   Point = namedtuple('Point', ['x', 'y'])
   point = Point(10, 20)  # Thread-safe
   ```

---

## ❓ Domande di Verifica

### Domanda 1
Una race condition si verifica quando:

A) Un thread corre più veloce degli altri
B) Due thread accedono alla stessa variabile senza sincronizzazione
C) Il programma termina troppo presto
D) C'è un errore di sintassi nel codice

### Domanda 2
Per prevenire un deadlock, quale strategia è più efficace?

A) Usare più lock
B) Ordinamento consistente delle risorse
C) Thread a priorità più alta
D) Aumentare la velocità del processore

### Domanda 3
Lo starvation si verifica quando:

A) Un thread non ha abbastanza memoria
B) Un thread non riesce mai ad accedere a una risorsa
C) Il sistema operativo è sovraccarico
D) C'è un bug nel codice

### Domanda 4
La priority inversion è un problema che riguarda:

A) Solo sistemi real-time
B) Thread con priorità diverse che competono per risorse
C) Solo deadlock
D) Errori di programmazione

---

## ✅ Risposte

**Risposta 1: B** - Una race condition si verifica quando il risultato dipende dal timing non deterministico di accessi concorrenti a dati condivisi.

**Risposta 2: B** - L'ordinamento consistente delle risorse previene i cicli di attesa, eliminando la possibilità di deadlock.

**Risposta 3: B** - Lo starvation si verifica quando un thread non riesce mai ad ottenere l'accesso a risorse di cui ha bisogno, tipicamente perché altri thread le monopolizzano.

**Risposta 4: B** - La priority inversion è specifica di sistemi con scheduling a priorità, dove task ad alta priorità possono essere indirettamente bloccati da quelli a bassa priorità.

---

## Navigazione del Corso
- [📑 Indice](../README.md)
- [⬅️ 03 - Parallelismo vs Concorrenza](03-Parallelismo_vs_Concorrenza.md)
- [➡️ 05 - Architetture Multi-core](05-Architetture_Multicore.md)