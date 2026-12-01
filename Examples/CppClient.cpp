/* Example: consuming NimMath from a normal C++20 application through the
 * header-only client (NimMath.hpp). No NimMath.lib, no implementation files;
 * the engine is located at runtime.
 *
 * Build (from a Developer Command Prompt):
 *   cl /std:c++20 /EHsc /MT /I..\include CppClient.cpp
 * Run with NimMath.dll beside the executable. */

#include "NimMath.hpp"

#include <cmath>
#include <iostream>
#include <vector>

int main()
{
    auto engine = nim::Engine::make();
    if (!engine)
    {
        std::cerr << "NimMath.dll not found next to this executable.\n";
        return 1;
    }

    std::cout << "NimMath C++ client example\n";

    /* Optional values: a result on success, empty on failure. */
    if (const auto root = engine->sqrt(2.0))
    {
        std::cout << "  sqrt(2)          = " << *root << "\n";
    }

    /* Angle mode is global and respected by trig in both directions. */
    engine->setAngleMode(NIM_ANGLE_DEGREES);
    std::cout << "  sin(30 deg)      = " << *engine->sin(30.0) << "\n";
    std::cout << "  asin(0.5) deg    = " << *engine->asin(0.5) << "\n";
    engine->setAngleMode(NIM_ANGLE_RADIANS);

    /* Overflow is a condition, not a failure: the value is still returned. */
    if (const auto big = engine->power(1e300, 2.0))
    {
        std::cout << "  power(1e300,2)   = " << *big
                  << " (overflow flagged: " << (engine->lastError() != NIM_OK) << ")\n";
    }

    /* A genuine domain error yields no value and a readable message. */
    if (!engine->sqrt(-1.0))
    {
        std::cout << "  sqrt(-1) failed: " << engine->lastErrorMessage() << "\n";
    }

    /* Statistics over a span of doubles. */
    const std::vector<double> samples{ 2.0, 4.0, 4.0, 4.0, 5.0, 5.0, 7.0, 9.0 };
    std::cout << "  mean             = " << *engine->mean(samples) << "\n";
    std::cout << "  std dev (sample) = " << *engine->stdDev(samples) << "\n";

    /* Integer-domain results come back as integers. */
    if (const auto c = engine->combinations(52u, 5u))
    {
        std::cout << "  C(52,5)          = " << *c << "\n";
    }

    return 0;
}