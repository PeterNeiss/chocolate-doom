//
// The geometry of p_maputl.c with libq, for USE_LIBQ: distances, the side of a
// line that a point is on, and where two lines cross.
//
#include <cstdint>

#include <q/id.hpp>
#include <q/math.hpp>
#include <q/units.hpp>
#include <q/units/math.hpp>

namespace q::units
{
    // The map's unit of length: a door is 72 of them high.
    inline constexpr auto map_unit = base_unit<"mu", "map_length">;
}

namespace
{
    using namespace q::literals;
    using q::id;
    using q::mul;
    using q::units::map_unit;

    // A coordinate, or a distance: a fixed_t, which wraps.
    using length = id<"[-32768..32768) 1/65536 [mu] wrap|round_floor">;
    // The same in coarser steps, for products that fit 32 bits.
    using whole = id<"[-32768..32768) [mu] clamp|round_floor">;
    using coarse = id<"[-32768..32768) 1/256 [mu] clamp|round_floor">;
    // Areas in whole square units, and in 1/256.
    using area = id<"[-2147483648..2147483647] [mu^2] wrap|round_floor">;
    using fine_area = id<"[-8388608..8388608) 1/256 [mu^2] wrap|round_floor">;

    constexpr length read (std::int32_t raw)
    {
	return length{id<"[-2147483648..2147483647]">{raw} / 65536_q * map_unit};
    }
    constexpr std::int32_t write (length x)
    {
	return (x.numerical_value_in (map_unit) * 65536_q).to<std::int32_t>();
    }

    struct point
    {
	length x, y;
    };
    // A line through a point, in a direction.
    struct line
    {
	point start;
	length dx, dy;
    };

    // The side of a vertical or horizontal line, or -1 for any other.
    int side_of_straight (const point& p, const line& l)
    {
	if (l.dx == 0_q * map_unit)
	    return p.x <= l.start.x ? l.dy > 0_q * map_unit : l.dy < 0_q * map_unit;
	if (l.dy == 0_q * map_unit)
	    return p.y <= l.start.y ? l.dx < 0_q * map_unit : l.dx > 0_q * map_unit;
	return -1;
    }
}

extern "C"
{
#include "doomdef.h"
#include "doomstat.h"
#include "p_local.h"
#include "r_state.h"

fixed_t P_AproxDistance (fixed_t dx, fixed_t dy)
{
    const length x{q::math::abs (read (dx))}, y{q::math::abs (read (dy))};
    const length half{min (x, y) / 2_q};

    return write (length{x + y - half});
}

int P_PointOnLineSide (fixed_t x, fixed_t y, line_t* l)
{
    const point p{read (x), read (y)};
    const line on{{read (l->v1->x), read (l->v1->y)}, read (l->dx), read (l->dy)};

    if (const int side = side_of_straight (p, on); side >= 0)
	return side;

    const length dx{p.x - on.start.x}, dy{p.y - on.start.y};
    const area left = mul<area>(whole{on.dy}, dx);
    const area right = mul<area>(dy, whole{on.dx});

    return right < left ? 0 : 1;	// front or back side
}

int P_PointOnDivlineSide (fixed_t x, fixed_t y, divline_t* l)
{
    const point p{read (x), read (y)};
    const line on{{read (l->x), read (l->y)}, read (l->dx), read (l->dy)};

    if (const int side = side_of_straight (p, on); side >= 0)
	return side;

    const length dx{p.x - on.start.x}, dy{p.y - on.start.y};
    const auto negative = [](length v) { return v < 0_q * map_unit; };

    // Products of different signs need no multiplication.
    if ((negative (on.dy) != negative (dx)) != (negative (dy) != negative (on.dx)))
	return negative (on.dy) != negative (dx);

    const area left = mul<area>(coarse{on.dy}, coarse{dx});
    const area right = mul<area>(coarse{dy}, coarse{on.dx});

    return right < left ? 0 : 1;	// front or back side
}

// How far along v2 the line v1 crosses it, as a part of v2's length.
fixed_t P_InterceptVector (divline_t* v2, divline_t* v1)
{
    const length dx1 = read (v1->dx), dy1 = read (v1->dy);
    const length dx2 = read (v2->dx), dy2 = read (v2->dy);
    const fine_area den{mul<fine_area>(coarse{dy1}, dx2) - mul<fine_area>(coarse{dx1}, dy2)};

    if (den == 0_q * square (map_unit))
	return 0;			// parallel

    const length dx{read (v1->x) - read (v2->x)}, dy{read (v2->y) - read (v1->y)};
    const fine_area num{mul<fine_area>(coarse{dx}, dy1) + mul<fine_area>(coarse{dy}, dx1)};
    const auto raw = [](fine_area a) {
	return (a.numerical_value_in (square (map_unit)) * 256_q).to<std::int32_t>();
    };

    return FixedDiv (raw (num), raw (den));
}
}
