//
// Doom's fixed point on libq (https://github.com/PeterNeiss/libq): the 16.16
// numbers of m_fixed.h as a grid of 1/65536 that wraps, as the C code relies on.
//
#ifndef __M_FIXED_LIBQ__
#define __M_FIXED_LIBQ__

#include <cstdint>

#include <q/id.hpp>

namespace fixed
{
    using namespace q::literals;

    using number = q::id<"[-32768..32768) 1/65536 wrap|round_floor">;

    // A fixed_t holds the count of 1/65536.
    constexpr number read (std::int32_t raw)
    {
	return number{q::id<"[-2147483648..2147483647]">{raw} / 65536_q};
    }
    constexpr std::int32_t write (number x)
    {
	return (x * 65536_q).to<std::int32_t>();
    }
}

#endif
