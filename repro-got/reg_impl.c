#include <stdint.h>

/* Provide the symbols repro.o references so we can do a real static link
   and watch how ld resolves the GOT-based relocations. */
uint32_t reg_read(uintptr_t a)            { return *(volatile uint32_t *)a; }
void     reg_write(uintptr_t a, uint32_t v) { *(volatile uint32_t *)a = v; }

uintptr_t __stack_chk_guard = 0xDEADBEEF;
void __stack_chk_fail(void) { for (;;) {} }

/* A trivial entry so the link has a root and ld keeps run_steps. */
void _start(void) { run_steps(1); for (;;) {} }

/* Minimal libc/runtime stubs so the isolated link resolves. */
void  free(void *p)             { (void)p; }
void *malloc(unsigned long n)   { (void)n; return 0; }
void  abort(void)               { for (;;) {} }

/* Cortex-M0+ has no native atomics; stub the libcalls the Swift refcount
   path emits, purely so this isolated demo links. */
unsigned __atomic_load_4(const volatile void *p, int m) { (void)m; return *(const volatile unsigned *)p; }
void __atomic_store_4(volatile void *p, unsigned v, int m) { (void)m; *(volatile unsigned *)p = v; }
unsigned __atomic_fetch_add_4(volatile void *p, unsigned v, int m) { (void)m; unsigned o=*(volatile unsigned*)p; *(volatile unsigned*)p=o+v; return o; }
unsigned __atomic_fetch_sub_4(volatile void *p, unsigned v, int m) { (void)m; unsigned o=*(volatile unsigned*)p; *(volatile unsigned*)p=o-v; return o; }
_Bool __atomic_compare_exchange_4(volatile void *p, void *e, unsigned d, _Bool w, int s, int f) {
    (void)w;(void)s;(void)f; unsigned *ep=e; if (*(volatile unsigned*)p==*ep){*(volatile unsigned*)p=d;return 1;} *ep=*(volatile unsigned*)p; return 0;
}

void *memset(void *d, int c, unsigned long n){unsigned char*p=d;while(n--)*p++=(unsigned char)c;return d;}
void *memcpy(void *d, const void *s, unsigned long n){unsigned char*a=d;const unsigned char*b=s;while(n--)*a++=*b++;return d;}
void __aeabi_memclr(void *d, unsigned long n){memset(d,0,n);}
void __aeabi_memclr4(void *d, unsigned long n){memset(d,0,n);}
void __aeabi_memcpy(void *d, const void *s, unsigned long n){memcpy(d,s,n);}
void __aeabi_memset(void *d, unsigned long n, int c){memset(d,c,n);}
int posix_memalign(void **m, unsigned long a, unsigned long n){(void)a;(void)n;*m=0;return 0;}
