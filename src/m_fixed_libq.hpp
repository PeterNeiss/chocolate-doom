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

    // Its raw is the count of 1/65536 that a fixed_t holds.
    using number = q::id<"[-32768..32768) 1/65536 wrap|round_floor">;

    constexpr number read (std::int32_t raw) { return number::from_raw (raw, q::unsafe); }
    constexpr std::int32_t write (number x) { return x.raw (); }
}

#endif
