#include "math.h"
#include <math.h>

double glue_math_sqrt(double value)
{
    return sqrt(value);
}

double glue_math_power(double base, double exponent)
{
    return pow(base, exponent);
}

double glue_math_abs(double value)
{
    return fabs(value);
}

double glue_math_round(double value)
{
    return round(value);
}

double glue_math_floor(double value)
{
    return floor(value);
}

double glue_math_ceil(double value)
{
    return ceil(value);
}
