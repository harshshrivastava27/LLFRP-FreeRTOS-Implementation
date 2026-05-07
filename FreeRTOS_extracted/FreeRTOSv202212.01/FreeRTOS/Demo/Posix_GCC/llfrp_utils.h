/*
 * llfrp_utils.h  –  GCD / LCM / ceil_div helpers
 * (named llfrp_utils to avoid shadowing any system utils.h)
 */

#ifndef LLFRP_UTILS_H
#define LLFRP_UTILS_H

long long llfrp_gcd( long long a, long long b );
long long llfrp_lcm( long long a, long long b );
long long llfrp_ceil_div( long long a, long long b );

#endif /* LLFRP_UTILS_H */
