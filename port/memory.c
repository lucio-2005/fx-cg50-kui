/* Memory from the Python heap.

   Python frees any memory that it can't find. It looks in its own objects, but
   not in a way that a module can rely on in its C variables. So all blocks are
   in a list, which starts in a block that belongs to an object in the module's
   globals. They're linked by their start, as Python ignores pointers to the
   inside of a block. */
#include "py/dynruntime.h"
#include <string.h>
#include "port/port.h"
#include "port/memory.h"

typedef struct block {
    struct block *next, *prev;
} block_t;

typedef struct {
    block_t *first;
    int count;
} list_t;

static list_t *list;
static int failed;

void memory_init(void)
{
    list = m_malloc(sizeof *list);
    if(!list)
        mp_raise_msg((mp_obj_type_t *)mp_load_global(MP_QSTR_MemoryError), NULL);
    list->first = NULL;
    list->count = 0;
    mp_store_global(MP_QSTR__memory,
        mp_obj_new_bytearray_by_ref(sizeof *list, list));
}

int memory_blocks(void)
{
    return list->count;
}

int memory_failed(void)
{
    int value = failed;
    failed = 0;
    return value;
}

void *port_calloc(size_t count, size_t size)
{
    if(size && count > (0x7fffffff - sizeof(block_t)) / size)
        return NULL;
    /* This returns NULL if there's no memory, it doesn't raise MemoryError */
    block_t *b = m_malloc(sizeof *b + count * size);
    if(!b) {
        failed = 1;
        return NULL;
    }
    memset(b, 0, sizeof *b + count * size);

    b->next = list->first;
    if(b->next)
        b->next->prev = b;
    list->first = b;
    list->count++;
    return b + 1;
}

void *port_realloc(void *ptr, size_t size)
{
    if(!ptr)
        return port_calloc(1, size);
    if(size > 0x7fffffff - sizeof(block_t))
        return NULL;
    block_t *b = m_realloc((block_t *)ptr - 1, sizeof *b + size);
    if(!b) {
        failed = 1;
        return NULL;
    }

    if(b->next)
        b->next->prev = b;
    if(b->prev)
        b->prev->next = b;
    else
        list->first = b;
    return b + 1;
}

void port_free(void *ptr)
{
    if(!ptr)
        return;
    block_t *b = (block_t *)ptr - 1;
    if(b->next)
        b->next->prev = b->prev;
    if(b->prev)
        b->prev->next = b->next;
    else
        list->first = b->next;
    list->count--;
    m_free(b);
}
