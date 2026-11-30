// JavaRandom against values printed by the JDK (java.util.Random, JDK 22) for the same seeds and calls.
#include "Test.h"
#include "sim/JavaRandom.h"

#include <climits>

namespace
{
struct Vector { long long seed; int v[11]; };
// nextInt(), nextInt(24), nextInt(4), nextInt(3), nextInt(-2,3), nextInt(-1,2), nextInt(1,23), nextInt(255),
// nextInt(100), nextInt(1000000007), nextInt(MIN_VALUE, MAX_VALUE)
const Vector kVectors[] = {
    {0LL, {-1155484576, 4, 0, 2, -2, 1, 14, 156, 19, 678332847, 1431162155}},
    {1LL, {-1155869325, 4, 1, 0, 2, 0, 7, 91, 78, 526301741, 26273138}},
    {42LL, {-1170105035, 3, 2, 2, -2, 0, 2, 233, 19, 196118093, -415012931}},
    {2021LL, {-1637574948, 10, 2, 2, 0, 1, 5, 81, 74, 161917085, 2041815496}},
    {-7LL, {1155869324, 9, 2, 0, 1, 1, 14, 186, 45, 425474944, 1976714354}},
    {123456789LL, {-1442945365, 0, 1, 1, -2, 0, 4, 232, 97, 925572887, 1543966882}},
};
}  // namespace

TEST(javarandom_matches_the_jdk)
{
    for (const Vector& v : kVectors)
    {
        JavaRandom r(v.seed);
        CHECK_EQ(r.NextInt(), v.v[0]);
        CHECK_EQ(r.NextInt(24), v.v[1]);
        CHECK_EQ(r.NextInt(4), v.v[2]);
        CHECK_EQ(r.NextInt(3), v.v[3]);
        CHECK_EQ(r.NextInt(-2, 3), v.v[4]);
        CHECK_EQ(r.NextInt(-1, 2), v.v[5]);
        CHECK_EQ(r.NextInt(1, 23), v.v[6]);
        CHECK_EQ(r.NextInt(255), v.v[7]);
        CHECK_EQ(r.NextInt(100), v.v[8]);
        CHECK_EQ(r.NextInt(1000000007), v.v[9]);
        CHECK_EQ(r.NextInt(INT_MIN, INT_MAX), v.v[10]);
    }
}
