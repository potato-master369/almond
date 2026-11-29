// toolchain.c
// --------------------------------
// Test of build toolchain

// Check widths
_Static_assert(sizeof(int) == 4, "int width");
_Static_assert(sizeof(unsigned int) == 4, "uint width");
_Static_assert(sizeof(long) == 4, "long width");
_Static_assert(sizeof(unsigned long) == 4, "ulong width");
_Static_assert(sizeof(long long) == 8, "long long width");
_Static_assert(sizeof(unsigned long long) == 8, "unsigned long long width");
_Static_assert(sizeof(short) == 2, "short width");
_Static_assert(sizeof(unsigned short) == 2, "ushort width");
_Static_assert(sizeof(char) == 1, "short width");
_Static_assert(sizeof(unsigned char) == 1, "ushort width");
_Static_assert(sizeof(void *) == 4, "pointer width");
_Static_assert(sizeof(float) == 4, "float width");
_Static_assert(sizeof(double) == 8, "double width");

// Check char signedness
_Static_assert((char)-1 < 0, "char must be signed");

#if !((defined(__i386__) || defined(_M_IX86)) && (__STDC_HOSTED__ == 0))
#error "environment must be IA32 freestanding"
#endif

#if defined(_MSC_VER)
  #if defined(_M_IX86_FP) && (defined(__STDCALL__) || defined(__FASTCALL__))
    #error "I want __cdecl"
  #endif
#endif

#if defined(__GNUC__) || defined(__clang__)
  #if defined(__regparm__) || defined(__stdcall__)
    #error "I want __cdecl"
  #endif
#endif


#if !defined(__BYTE_ORDER__) || \
    __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "I want little endian"
#endif

#ifndef __STDC_VERSION__
#error "C standard version unavailable"
#endif

#if __STDC_VERSION__ < 199901L
#error "C99 or newer required"
#endif

#ifndef __SIZEOF_POINTER__
#error "Compiler does not expose pointer size"
#endif

#if __SIZEOF_POINTER__ != 4
#error "Expected 32-bit pointers"
#endif
