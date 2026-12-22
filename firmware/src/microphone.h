#ifndef MICROPHONE_H
#define MICROPHONE_H

#include <stddef.h>

int init_mic(void);
int start_mic(void);
int read_mic(void **buffer, size_t *size);
void release_mic(void *buffer);
int stop_mic(void);

#endif
