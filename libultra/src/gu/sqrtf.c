/* SDK I callers need the out-of-line function. Enable the intrinsic only here. */
#if !defined(__sgi) || (defined(__mips) && __mips < 2)
#error sqrtf requires the IDO MIPS II intrinsic
#else
extern float sqrtf(float value);
#pragma intrinsic(sqrtf)

float sqrtf(float value) {
    return sqrtf(value);
}
#endif
