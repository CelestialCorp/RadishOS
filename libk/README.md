# libk — libreria interna del kernel

Libreria freestanding, senza dipendenze dalla libc dell'host.

## API M1

- `string.h`: `kstrcmp`, `kstrlen`.
- `memory.h`: `kmemcpy`, `kmemset`, `kmemcmp`.
- `assert.h`: `KASSERT` e percorso di fallimento verso kernel panic.

Le funzioni usano il prefisso `k` per evitare di esportare accidentalmente
simboli che collidono con la libc o con builtins del compilatore. Test host
dedicati verranno collegati al target test quando la suite host M1 sarà
integrata; il kernel compila queste unità con `-ffreestanding -fno-builtin`.
