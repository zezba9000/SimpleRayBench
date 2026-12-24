// Keep the same rounding as CoreCLR at every CS2X SIMD level.
#ifdef __clang__
#pragma clang fp contract(off)
#endif
