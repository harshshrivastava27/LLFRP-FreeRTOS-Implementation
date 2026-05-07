/*
 * llfrp_utils.c  –  GCD / LCM / ceil_div
 */

#include "llfrp_utils.h"

long long llfrp_gcd( long long a, long long b )
{
    if( a < 0 ) a = -a;
    if( b < 0 ) b = -b;
    while( b ) { long long t = a % b; a = b; b = t; }
    return a;
}

long long llfrp_lcm( long long a, long long b )
{
    if( a == 0 || b == 0 ) return 0;
    return ( a / llfrp_gcd( a, b ) ) * b;
}

long long llfrp_ceil_div( long long a, long long b )
{
    if( b <= 0 || a <= 0 ) return 0;
    return ( a + b - 1 ) / b;
}
