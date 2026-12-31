/* The handler that boost/throw_exception.hpp leaves to the program when exceptions are off, in a
 * file of its own. USA (GUPE8P, 0x801EC2B4) and the PS2 release (SLUS-21261, 0x2D8060) have it
 * behind the last template function of TextureUVAnimManagerTask, where the compilers put no
 * ordinary function of that file. What follows is FlyTypeExecuter here and AdjustLinerLocal there.
 * The file name is inferred from the function: it comes behind TextureUVAnimManagerTask in the
 * alphabetical order in which these files are linked. */
#include "boost/throw_exception.hpp"
#include <exception>

namespace boost {

/* The game ignores the error: callers go on after it returns (the bad_alloc of a shared pointer to
 * a CollisionResult at USA 0x801C7800). */
void throw_exception(std::exception const &) {}

} // namespace boost
