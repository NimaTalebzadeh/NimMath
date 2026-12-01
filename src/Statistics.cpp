#include "NimMathInternal.h"

#include <unordered_map>

namespace nim
{

namespace
{

void requireNonEmpty(std::span<const double> values)
{
    Require(!values.empty(), NIM_ERR_EMPTY_INPUT);
    for (double v : values)
    {
        Require(!std::isnan(v), NIM_ERR_INVALID_ARGUMENT);
    }
}

/* Welford: single pass, numerically stable for large means. */
template <class Accumulator>
void welford(std::span<const double> values, Accumulator&& feed)
{
    double mean = 0.0;
    double m2 = 0.0;
    std::size_t n = 0;
    for (double v : values)
    {
        ++n;
        const double delta = v - mean;
        mean += delta / static_cast<double>(n);
        m2 += delta * (v - mean);
    }
    feed(mean, m2, n);
}

} // namespace

double Sum(std::span<const double> values)
{
    requireNonEmpty(values);
    double total = 0.0;
    for (double v : values)
    {
        total += v;
    }
    return total;
}

double Product(std::span<const double> values)
{
    requireNonEmpty(values);
    double total = 1.0;
    for (double v : values)
    {
        total *= v;
    }
    return total;
}

double Mean(std::span<const double> values)
{
    requireNonEmpty(values);

    double result = 0.0;
    welford(values, [&](double mean, double, std::size_t) { result = mean; });
    return result;
}

double Median(std::span<const double> values)
{
    requireNonEmpty(values);

    std::vector<double> sorted(values.begin(), values.end());
    std::sort(sorted.begin(), sorted.end());

    const std::size_t n = sorted.size();
    if (n % 2 == 1)
    {
        return sorted[n / 2];
    }
    return (sorted[n / 2 - 1] + sorted[n / 2]) / 2.0;
}

/* The most frequent value. Ties resolve to the smallest value, so the result
 * is deterministic. Exact equality is used; continuous data rarely repeats. */
double Mode(std::span<const double> values)
{
    requireNonEmpty(values);

    std::unordered_map<double, std::size_t> counts;
    std::size_t best = 0;
    double bestValue = values.front();

    for (double v : values)
    {
        const std::size_t count = ++counts[v];
        if (count > best || (count == best && v < bestValue))
        {
            best = count;
            bestValue = v;
        }
    }
    return bestValue;
}

double PopulationVariance(std::span<const double> values)
{
    requireNonEmpty(values);

    double result = 0.0;
    welford(values, [&](double, double m2, std::size_t n) {
        result = m2 / static_cast<double>(n);
    });
    return result;
}

double SampleVariance(std::span<const double> values)
{
    requireNonEmpty(values);
    Require(values.size() >= 2, NIM_ERR_EMPTY_INPUT);

    double result = 0.0;
    welford(values, [&](double, double m2, std::size_t n) {
        result = m2 / static_cast<double>(n - 1);
    });
    return result;
}

/* The default "variance" is the sample variance, matching calculator usage. */
double Variance(std::span<const double> values)
{
    return SampleVariance(values);
}

double StdDev(std::span<const double> values)
{
    return std::sqrt(SampleVariance(values));
}

double ArrayMin(std::span<const double> values)
{
    requireNonEmpty(values);
    return *std::min_element(values.begin(), values.end());
}

double ArrayMax(std::span<const double> values)
{
    requireNonEmpty(values);
    return *std::max_element(values.begin(), values.end());
}

} // namespace nim