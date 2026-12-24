//
// FixedMul and FixedDiv of m_fixed.c with libq, for USE_LIBQ.
//
#include "m_fixed_libq.hpp"

extern "C"
{
#include "m_fixed.h"
}

#include <limits>

#include <q/math.hpp>

using namespace fixed;
using limits = std::numeric_limits<number>;

// The product, rounded down.
fixed_t FixedMul (fixed_t a, fixed_t b)
{
    return write (mul<number>(read (a), read (b)));
}

// The quotient, rounded toward zero. One past 2^14 is the largest number of its
// sign, and so is a division by zero.
fixed_t FixedDiv (fixed_t a, fixed_t b)
{
    const number x = read (a), y = read (b);

    // The C code takes abs(INT_MIN), which stays negative: such a divisor always
    // gives the largest number, and such a dividend never does. Demos rely on it.
    const bool most = y == limits::min ()
		    || (x == limits::min () ? y == 0
					    : q::math::abs (x) >= q::math::abs (y) * 16384_q);

    if (most)
	return write ((x < 0) != (y < 0) ? limits::min () : limits::max ());
    return write (*div<number>(x, y, q::round_toward_zero));
}
