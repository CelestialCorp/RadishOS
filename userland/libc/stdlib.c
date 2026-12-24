#include "radish.h"

void exit(int status)
{
    (void)radish_process_exit((long)status);
    for (;;) {
        __asm__ volatile("hlt");
    }
}

void abort(void)
{
    (void)radish_log(RADISH_LOG_ERROR, "abort()", 7);
    exit(127);
}

int atoi(const char *text)
{
    return (int)strtol(text, 0, 10);
}

long strtol(const char *text, char **end, int base)
{
    if (text == 0) {
        if (end != 0) *end = 0;
        return 0;
    }
    while (*text == ' ' || *text == '\t' || *text == '\n' || *text == '\r')
        ++text;
    int sign = 1;
    if (*text == '+' || *text == '-') {
        if (*text == '-') sign = -1;
        ++text;
    }
    if ((base == 0 || base == 16) && text[0] == '0' &&
        (text[1] == 'x' || text[1] == 'X')) {
        base = 16;
        text += 2;
    } else if (base == 0) {
        base = 10;
    }
    if (base < 2 || base > 36) {
        if (end != 0) *end = (char *)(uintptr_t)text;
        return 0;
    }
    long value = 0;
    const char *digits = "0123456789abcdefghijklmnopqrstuvwxyz";
    for (;; ++text) {
        char lower = *text;
        if (lower >= 'A' && lower <= 'Z') lower = (char)(lower - 'A' + 'a');
        const char *position = lower != '\0' ? strchr(digits, lower) : 0;
        if (position == 0) break;
        int digit = (int)(position - digits);
        if (digit >= base) break;
        value = value * base + digit;
    }
    if (end != 0) *end = (char *)(uintptr_t)text;
    return sign * value;
}

/* Minimal first-fit allocator over a static arena. Growth via
 * radish_mem_map is intentionally not needed for M5 workloads;
 * exhaustion returns null (fail-closed). */
#define ARENA_SIZE (32u * 1024u)

typedef struct free_block {
    size_t size; /* payload bytes */
    struct free_block *next;
} free_block_t;

#define BLOCK_HEADER_SIZE sizeof(size_t)
#define ALIGN_UP(value, alignment) \
    (((value) + ((alignment) - 1u)) & ~((size_t)((alignment) - 1u)))

static unsigned char arena[ARENA_SIZE] __attribute__((aligned(16)));
static free_block_t *free_list;
static bool arena_ready;

static void arena_init(void)
{
    if (arena_ready) return;
    free_block_t *block = (free_block_t *)(void *)arena;
    block->size = ARENA_SIZE - BLOCK_HEADER_SIZE;
    block->next = 0;
    free_list = block;
    arena_ready = true;
}

void *malloc(size_t size)
{
    if (size == 0) return 0;
    arena_init();
    size = ALIGN_UP(size, 16u);
    if (size < sizeof(free_block_t)) size = sizeof(free_block_t);
    free_block_t **link = &free_list;
    for (free_block_t *block = free_list; block != 0; block = block->next) {
        if (block->size < size) {
            link = &block->next;
            continue;
        }
        if (block->size >= size + sizeof(free_block_t) + 16u) {
            /* Split: keep the tail as a new free block. */
            free_block_t *tail =
                (free_block_t *)((unsigned char *)block + BLOCK_HEADER_SIZE + size);
            tail->size = block->size - size - BLOCK_HEADER_SIZE;
            tail->next = block->next;
            block->size = size;
            *link = tail;
        } else {
            *link = block->next;
        }
        block->next = 0;
        return (unsigned char *)block + BLOCK_HEADER_SIZE;
    }
    return 0;
}

void free(void *pointer)
{
    if (pointer == 0) return;
    unsigned char *raw = (unsigned char *)pointer - BLOCK_HEADER_SIZE;
    if (raw < arena || raw >= arena + ARENA_SIZE) return;
    free_block_t *block = (free_block_t *)(void *)raw;
    /* Insert sorted by address and coalesce neighbours. */
    free_block_t **link = &free_list;
    while (*link != 0 && *link < block) link = &(*link)->next;
    block->next = *link;
    *link = block;
    if (block->next != 0 &&
        (unsigned char *)block->next == (unsigned char *)block + BLOCK_HEADER_SIZE + block->size) {
        block->size += BLOCK_HEADER_SIZE + block->next->size;
        block->next = block->next->next;
    }
    if (block->next != 0 &&
        (unsigned char *)block == (unsigned char *)block->next + BLOCK_HEADER_SIZE + block->next->size) {
        block->next->size += BLOCK_HEADER_SIZE + block->size;
        *link = block->next;
    }
}

void *calloc(size_t count, size_t size)
{
    if (count == 0 || size == 0 || count > SIZE_MAX / size) return 0;
    size_t total = count * size;
    void *memory = malloc(total);
    if (memory == 0) return 0;
    return memset(memory, 0, total);
}
