#ifndef kilate_util_h
#define kilate_util_h

static void
sfree (void **ptr)
{
        if (!*ptr) return;
        free (*ptr);
        *ptr = NULL;
}

#endif