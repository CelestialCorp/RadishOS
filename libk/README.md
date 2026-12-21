# libk — libreria interna del kernel

Libreria freestanding, senza dipendenze dalla libc dell'host.

## API M1

- `string.h`: `kstrcmp`, `kstrlen`.
- `memory.h`: `kmemcpy`, `kmemset`, `kmemcmp`.
- `format.h`: `ku64_to_string` per valori unsigned in base 10 o 16.
- `assert.h`: `KASSERT` e percorso di fallimento verso kernel panic.

Le funzioni usano il prefisso `k` per evitare di esportare accidentalmente
simboli che collidono con la libc o con builtins del compilatore. Le unità
sono compilate nel kernel con `-ffreestanding -fno-builtin`; i test host
isolano le primitive stringa, memoria e formattazione in eseguibili separati.

Le API non definiscono semantiche per puntatori nulli non validi o regioni
non accessibili: il chiamante deve fornire intervalli validi. `kmemcpy`
richiede intervalli non sovrapposti; usare una futura API memmove quando
sarà introdotta, senza presumere che memcpy gestisca la sovrapposizione.
