# Filesystem design — VFS e tmpfs (M6)

## Scopo

Questo documento descrive il VFS (Virtual Filesystem) e il filesystem
tmpfs implementati in M6. Il VFS fornisce un namespace unificato e
capability-based per l'accesso a file e directory. Tmpfs è un filesystem
in memoria montabile attraverso il VFS.

## Architettura

### VFS (Virtual Filesystem)

Il VFS è un server user-space che gestisce il namespace del sistema.
Esegue in Ring 3 come processo isolato e comunica con i client tramite
IPC.

#### Componenti

- **Nodo (vfs_node_t):** rappresenta un file o directory nel namespace.
  Contiene nome, tipo, dimensioni, dati (per i file tmpfs), puntatori
  al genitore e ai figli, e un puntatore a dati specifici del filesystem.
- **File descriptor (vfs_fd_t):** riferimento capability-like a un nodo
  aperto, con offset di lettura/scrittura e flag di apertura.
- **Mount table (vfs_mount_t):** associa un mount point (percorso) a un
  filesystem radice, con tipo e flag di sola lettura.

#### Operazioni

| Operazione | Descrizione |
|------------|-------------|
| mount | Associare un filesystem a un mount point |
| unmount | Rimuovere un mount point |
| lookup | Risolvere un percorso verso un nodo |
| open | Aprire un nodo e allocare un file descriptor |
| read | Leggere dati da un fd |
| write | Scrivere dati su un fd |
| close | Chiudere un file descriptor |
| create | Creare un nuovo nodo (file o directory) |

#### Path resolution

I percorsi vengono risolti partendo dal mount point più specifico che
contiene il percorso. I componenti `.` e `..` sono gestiti. I percorsi
devono iniziare con `/`.

#### Capability e permessi

L'accesso iniziale al namespace è autorizzato tramite capability directory.
Il root capability viene concesso dal kernel all'avvio. Un processo non
può aprire arbitrariamente ogni percorso soltanto perché conosce il nome
del file: deve possedere la capability appropriata per attraversare le
directory.

## Tmpfs

Tmpfs è un filesystem in memoria montabile attraverso il VFS. Supporta
creazione, lettura, scrittura, directory, lookup e mount.

### Gestione delle risorse

- I dati dei file sono allocati da un pool statico (1 MiB massimo per M6).
- Le allocazioni sono tracciate con `g_tmpfs_used_bytes`.
- I blocchi non vengono liberati singolarmente; l'intero tmpfs viene
  resettato solo allo smontaggio (accettabile per M6 senza hotplug).

### Limiti

- Dimensione massima totale: 1 MiB (M6)
- Nessun supporto per link simbolici o hard link
- Nessun supporto per extended attributes

## Integrazione con initrd

L'initrd (uSTAR, read-only) rimane distinto dal VFS. Viene montato come
root filesystem di sola lettura all'avvio. Il VFS può montare tmpfs su
punti di mount separati (es. `/tmp`).

L'initrd non viene trasformato implicitamente in un filesystem scrivibile.

## Stati e cleanup

I nodi VFS vengono rilasciati ricorsivamente (directory rilasciano prima
i figli). I file descriptor vengono invalidati alla close. In caso di
crash del client VFS, i file descriptor associati diventano invalidi.

## Limitazioni

- Nessun supporto per permessi POSIX completi (modo read-only/write-only
  semplificato)
- Nessun supporto per link simbolici
- Nessun supporto per extended attributes o ACL
- Tmpfs limitato a 1 MiB (M6)
- Nessun unmount frequente supportato (blocchi tmpfs non riutilizzabili)
