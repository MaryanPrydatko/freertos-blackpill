// The C library's startup (__libc_init_array) calls _init() before the C++ constructors.
// On this bare-metal board there is nothing to do there, but the function must exist.
extern "C" void _init() {}
