void* malloc(unsigned long); void* calloc(unsigned long, unsigned long); void free(void*); void* realloc(void*, unsigned long);
void* GetProcessHeap(void){return (void*)1;}
void* HeapAlloc(void* h, unsigned long f, unsigned long long n){ return calloc(1,n); }
int HeapFree(void* h, unsigned long f, void* p){ free(p); return 1; }
void* HeapReAlloc(void* h, unsigned long f, void* p, unsigned long long n){ return realloc(p,n); }
unsigned long long GetTickCount64(void){ return 1000000; }
