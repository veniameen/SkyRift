#pragma once

// Seconds from Q. The simulation owns Tear (1.23), Break (1.92) and victory (5.88).
namespace rift::presentation {
inline constexpr float HandShot=.34f, Contact=.49f, Energy=.50f, Wide=.62f;
inline constexpr float Court=1.69f, Orbit=1.95f;
static_assert(HandShot < Contact && Contact < Energy && Energy < Wide);
static_assert(1.60f < Court && Court < 1.92f && 1.92f < Orbit);
}
