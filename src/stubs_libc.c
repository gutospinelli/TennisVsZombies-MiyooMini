/* libc.so.6 dynamic stubs */
void exit(int status) {}
void *malloc(unsigned int size) { return (void*)0; }
void free(void *ptr) {}
void *memset(void *s, int c, unsigned int n) { return s; }
void *memcpy(void *dest, const void *src, unsigned int n) { return dest; }
void *memmove(void *dest, const void *src, unsigned int n) { return dest; }
unsigned int strlen(const char *s) { return 0; }
int usleep(unsigned int usec) { return 0; }
