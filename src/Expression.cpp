#include "NimMathInternal.h"

#include <cctype>
#include <cstring>
#include <numbers>
#include <span>
#include <string>
#include <vector>

namespace nim
{

namespace
{

/* Recursive-descent evaluator for calculator expressions.
 *
 *   expr    := term (('+'|'-') term)*
 *   term    := power (('*'|'/'|'%') power)*
 *   power   := unary ('^' power)?            (right associative)
 *   unary   := ('-'|'+') unary | postfix
 *   postfix := primary ('!'|'%')*            ('%' postfix = percent / 100)
 *   primary := number | constant | ident '(' args ')' | '(' expr ')' | sqrt-symbol
 *
 * Nothing here is exported directly; Evaluate() is the single entry point and
 * throws nim::Exception on any syntax or domain error. */

class Parser
{
public:
    explicit Parser(const char* text) : s_(text ? text : "") {}

    double Parse()
    {
        const double value = ParseExpr();
        SkipSpace();
        if (pos_ != s_.size())
        {
            Throw(NIM_ERR_INVALID_ARGUMENT); /* trailing garbage */
        }
        return value;
    }

private:
    const std::string s_;
    std::size_t pos_ = 0;

    void SkipSpace() noexcept
    {
        while (pos_ < s_.size() && std::isspace(static_cast<unsigned char>(s_[pos_])))
        {
            ++pos_;
        }
    }

    bool Peek(char c) noexcept
    {
        SkipSpace();
        return pos_ < s_.size() && s_[pos_] == c;
    }

    bool Take(char c) noexcept
    {
        if (Peek(c))
        {
            ++pos_;
            return true;
        }
        return false;
    }

    double ParseExpr()
    {
        double value = ParseTerm();
        while (true)
        {
            if (Take('+')) value += ParseTerm();
            else if (Take('-')) value -= ParseTerm();
            else return value;
        }
    }

    double ParseTerm()
    {
        double value = ParseUnary();
        while (true)
        {
            if (Take('*')) value *= ParseUnary();
            else if (Take('/')) value = Divide(value, ParseUnary());
            else if (Take('%'))
            {
                /* '%' between operands is modulo; at end of an operand it was
                 * already consumed by ParsePostfix as percent. */
                value = Modulo(value, ParseUnary());
            }
            else return value;
        }
    }

    /* Unary minus binds looser than '^' so that -3^2 == -(3^2) == -9. */
    double ParseUnary()
    {
        if (Take('-')) return -ParseUnary();
        if (Take('+')) return ParseUnary();
        return ParsePower();
    }

    double ParsePower()
    {
        const double base = ParsePostfix();
        if (Take('^'))
        {
            return Power(base, ParseUnary()); /* right associative */
        }
        return base;
    }

    double ParsePostfix()
    {
        double value = ParsePrimary();
        while (true)
        {
            if (Take('!'))
            {
                Require(value >= 0.0 && value == std::floor(value) && value <= 170.0,
                        NIM_ERR_DOMAIN);
                value = Factorial(static_cast<unsigned int>(value));
            }
            else if (Peek('%') && IsPostfixPercent())
            {
                ++pos_;
                value *= 0.01;
            }
            else
            {
                return value;
            }
        }
    }

    /* A '%' is postfix percent when it is not followed by another operand
     * character; otherwise ParseTerm treats it as modulo. */
    bool IsPostfixPercent() noexcept
    {
        std::size_t i = pos_ + 1;
        while (i < s_.size() && std::isspace(static_cast<unsigned char>(s_[i])))
        {
            ++i;
        }
        return i >= s_.size() || s_[i] == ')' || s_[i] == '+' || s_[i] == '-' ||
               s_[i] == '*' || s_[i] == '/' || s_[i] == '^' || s_[i] == '!';
    }

    double ParsePrimary()
    {
        SkipSpace();
        Require(pos_ < s_.size(), NIM_ERR_INVALID_ARGUMENT);

        const char c = s_[pos_];

        if (c == '(')
        {
            ++pos_;
            const double value = ParseExpr();
            Require(Take(')'), NIM_ERR_INVALID_ARGUMENT);
            return value;
        }

        /* Unicode square-root symbol (U+221A, UTF-8 E2 88 9A). */
        if (static_cast<unsigned char>(c) == 0xE2 && pos_ + 2 < s_.size() &&
            static_cast<unsigned char>(s_[pos_ + 1]) == 0x88 &&
            static_cast<unsigned char>(s_[pos_ + 2]) == 0x9A)
        {
            pos_ += 3;
            return SquareRoot(ParseUnary());
        }

        if (std::isdigit(static_cast<unsigned char>(c)) || c == '.')
        {
            return ParseNumber();
        }

        if (std::isalpha(static_cast<unsigned char>(c)))
        {
            return ParseIdentifier();
        }

        Throw(NIM_ERR_INVALID_ARGUMENT);
    }

    double ParseNumber()
    {
        const std::size_t start = pos_;
        while (pos_ < s_.size() &&
               (std::isdigit(static_cast<unsigned char>(s_[pos_])) || s_[pos_] == '.'))
        {
            ++pos_;
        }
        /* Exponent part: 1e-9, 2.5E+3 */
        if (pos_ < s_.size() && (s_[pos_] == 'e' || s_[pos_] == 'E'))
        {
            const std::size_t save = pos_;
            ++pos_;
            if (pos_ < s_.size() && (s_[pos_] == '+' || s_[pos_] == '-'))
            {
                ++pos_;
            }
            if (pos_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[pos_])))
            {
                while (pos_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[pos_])))
                {
                    ++pos_;
                }
            }
            else
            {
                pos_ = save;
            }
        }

        try
        {
            return std::stod(s_.substr(start, pos_ - start));
        }
        catch (...)
        {
            Throw(NIM_ERR_INVALID_ARGUMENT);
        }
    }

    std::string ParseName()
    {
        const std::size_t start = pos_;
        /* Identifiers may contain digits after the first letter, so exp2 and
         * log1p parse as one name, not "exp" followed by a number. */
        while (pos_ < s_.size() &&
               (std::isalpha(static_cast<unsigned char>(s_[pos_])) ||
                std::isdigit(static_cast<unsigned char>(s_[pos_]))))
        {
            ++pos_;
        }
        std::string name = s_.substr(start, pos_ - start);
        for (char& ch : name)
        {
            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        }
        return name;
    }

    double ParseIdentifier()
    {
        const std::string name = ParseName();

        /* Constants without parentheses. These mirror the exported constants so
         * the evaluator and the constant API never disagree. */
        if (!Peek('('))
        {
            if (name == "pi")    return GetConstant(NIM_CONST_PI);
            if (name == "tau")   return GetConstant(NIM_CONST_TAU);
            if (name == "e")     return GetConstant(NIM_CONST_E);
            if (name == "sqrt2") return GetConstant(NIM_CONST_SQRT2);
            if (name == "sqrt3") return GetConstant(NIM_CONST_SQRT3);
            if (name == "ln2")   return GetConstant(NIM_CONST_LN2);
            if (name == "ln10")  return GetConstant(NIM_CONST_LN10);
            if (name == "log2e") return GetConstant(NIM_CONST_LOG2E);
            if (name == "log10e")return GetConstant(NIM_CONST_LOG10E);
            if (name == "phi")   return GetConstant(NIM_CONST_PHI);
            if (name == "gamma0" || name == "eulergamma")
                return GetConstant(NIM_CONST_EULER_MASCHERONI);
            if (name == "catalan") return GetConstant(NIM_CONST_CATALAN);
            if (name == "apery")   return GetConstant(NIM_CONST_APERY);
            if (name == "lnpi")    return GetConstant(NIM_CONST_LN_PI);
            if (name == "sqrthalf")return GetConstant(NIM_CONST_SQRT_HALF);
            Throw(NIM_ERR_INVALID_ARGUMENT);
        }

        Take('(');
        std::vector<double> args;
        if (!Peek(')'))
        {
            args.push_back(ParseExpr());
            while (Take(','))
            {
                args.push_back(ParseExpr());
            }
        }
        Require(Take(')'), NIM_ERR_INVALID_ARGUMENT);

        return CallFunction(name, args);
    }

    static double Arg(const std::vector<double>& a, std::size_t i)
    {
        Require(i < a.size(), NIM_ERR_INVALID_ARGUMENT);
        return a[i];
    }

    static double CallFunction(const std::string& name, const std::vector<double>& a)
    {
        if (name == "sin") return Sin(Arg(a, 0));
        if (name == "cos") return Cos(Arg(a, 0));
        if (name == "tan") return Tan(Arg(a, 0));
        if (name == "cot") return Cot(Arg(a, 0));
        if (name == "sec") return Sec(Arg(a, 0));
        if (name == "csc") return Csc(Arg(a, 0));
        if (name == "asin") return ArcSin(Arg(a, 0));
        if (name == "acos") return ArcCos(Arg(a, 0));
        if (name == "atan") return ArcTan(Arg(a, 0));
        if (name == "acot") return ArcCot(Arg(a, 0));
        if (name == "atan2") return ArcTan2(Arg(a, 0), Arg(a, 1));

        if (name == "asec") return ArcSec(Arg(a, 0));
        if (name == "acsc") return ArcCsc(Arg(a, 0));

        if (name == "sinh") return Sinh(Arg(a, 0));
        if (name == "cosh") return Cosh(Arg(a, 0));
        if (name == "tanh") return Tanh(Arg(a, 0));
        if (name == "coth") return Coth(Arg(a, 0));
        if (name == "sech") return Sech(Arg(a, 0));
        if (name == "csch") return Csch(Arg(a, 0));
        if (name == "asinh") return Asinh(Arg(a, 0));
        if (name == "acosh") return Acosh(Arg(a, 0));
        if (name == "atanh") return Atanh(Arg(a, 0));
        if (name == "acoth") return Acoth(Arg(a, 0));
        if (name == "asech") return Asech(Arg(a, 0));
        if (name == "acsch") return Acsch(Arg(a, 0));

        if (name == "ln") return Log(Arg(a, 0));
        if (name == "log") return Log10(Arg(a, 0));
        if (name == "log10") return Log10(Arg(a, 0));
        if (name == "log2") return Log2(Arg(a, 0));
        if (name == "logb") return LogBase(Arg(a, 0), Arg(a, 1));
        if (name == "exp") return Exp(Arg(a, 0));
        if (name == "exp2") return Exp2(Arg(a, 0));
        if (name == "exp10") return Exp10(Arg(a, 0));
        if (name == "log1p") return Log1p(Arg(a, 0));
        if (name == "expm1") return Expm1(Arg(a, 0));
        if (name == "sqrt") return SquareRoot(Arg(a, 0));
        if (name == "cbrt") return CubeRoot(Arg(a, 0));
        if (name == "root") return NthRoot(Arg(a, 0), Arg(a, 1));
        if (name == "abs") return Abs(Arg(a, 0));
        if (name == "sign") return Sign(Arg(a, 0));
        if (name == "floor") return Floor(Arg(a, 0));
        if (name == "ceil") return Ceil(Arg(a, 0));
        if (name == "round") return Round(Arg(a, 0));
        if (name == "trunc") return Truncate(Arg(a, 0));
        if (name == "frac") return FractionalPart(Arg(a, 0));
        if (name == "min") return Minimum(Arg(a, 0), Arg(a, 1));
        if (name == "max") return Maximum(Arg(a, 0), Arg(a, 1));
        if (name == "clamp") return Clamp(Arg(a, 0), Arg(a, 1), Arg(a, 2));
        if (name == "square") return Square(Arg(a, 0));
        if (name == "cube") return Cube(Arg(a, 0));
        if (name == "ipow") return IntPow(static_cast<long long>(Arg(a, 0)),
                                          static_cast<unsigned int>(Arg(a, 1)));
        if (name == "deg2rad") return DegreesToRadians(Arg(a, 0));
        if (name == "rad2deg") return RadiansToDegrees(Arg(a, 0));
        if (name == "nfactors")
        {
            unsigned long long factors[64];
            const unsigned long long n = static_cast<unsigned long long>(Arg(a, 0));
            return static_cast<double>(PrimeFactors(n, factors, 64));
        }
        if (name == "dms2deg") return DmsToDegrees(Arg(a, 0), static_cast<int>(Arg(a, 1)),
                                                   Arg(a, 2));

        /* Array statistics over the whole argument list (mean(2,4,6) -> 4). */
        if (name == "mean") return Mean(a);
        if (name == "median") return Median(a);
        if (name == "mode") return Mode(a);
        if (name == "variance") return Variance(a);
        if (name == "stddev") return StdDev(a);
        if (name == "pvariance") return PopulationVariance(a);
        if (name == "svariance") return SampleVariance(a);
        if (name == "sum") return Sum(a);
        if (name == "product") return Product(a);
        if (name == "amin") return ArrayMin(a);
        if (name == "amax") return ArrayMax(a);
        if (name == "sumsq") return SumOfSquares(a);
        if (name == "mad") return MeanAbsoluteDeviation(a);
        if (name == "dot")
        {
            const std::size_t half = a.size() / 2;
            Require(half * 2 == a.size(), NIM_ERR_INVALID_ARGUMENT);
            return DotProduct(std::span<const double>(a).first(half),
                              std::span<const double>(a).subspan(half));
        }

        if (name == "gamma") return Gamma(Arg(a, 0));
        if (name == "lgamma") return LogGamma(Arg(a, 0));
        if (name == "erf") return Erf(Arg(a, 0));
        if (name == "erfc") return Erfc(Arg(a, 0));
        if (name == "erfinv") return ErfInv(Arg(a, 0));
        if (name == "sinc") return Sinc(Arg(a, 0));
        if (name == "hypot") return Hypot(Arg(a, 0), Arg(a, 1));
        if (name == "pow") return Power(Arg(a, 0), Arg(a, 1));
        if (name == "beta") return Beta(Arg(a, 0), Arg(a, 1));
        if (name == "lbeta") return LogBeta(Arg(a, 0), Arg(a, 1));
        if (name == "igamma") return IncompleteGamma(Arg(a, 0), Arg(a, 1));
        if (name == "igammac") return IncompleteGammaUpper(Arg(a, 0), Arg(a, 1));
        if (name == "ibeta") return IncompleteBeta(Arg(a, 0), Arg(a, 1), Arg(a, 2));
        if (name == "legendre") return LegendreP(static_cast<int>(Arg(a, 0)), Arg(a, 1));
        if (name == "sbesselj") return SphericalBesselJ(static_cast<int>(Arg(a, 0)), Arg(a, 1));
        if (name == "sbessely") return SphericalBesselY(static_cast<int>(Arg(a, 0)), Arg(a, 1));
        if (name == "besselj") return BesselJ(static_cast<int>(Arg(a, 0)), Arg(a, 1));

        if (name == "fact") return Factorial(static_cast<unsigned int>(Arg(a, 0)));
        if (name == "fact2") return DoubleFactorial(static_cast<unsigned int>(Arg(a, 0)));
        if (name == "perm") return Permutations(static_cast<unsigned int>(Arg(a, 0)),
                                                static_cast<unsigned int>(Arg(a, 1)));
        if (name == "comb") return Combinations(static_cast<unsigned int>(Arg(a, 0)),
                                                static_cast<unsigned int>(Arg(a, 1)));
        if (name == "gcd") return Gcd(static_cast<unsigned long long>(Arg(a, 0)),
                                      static_cast<unsigned long long>(Arg(a, 1)));
        if (name == "lcm") return Lcm(static_cast<unsigned long long>(Arg(a, 0)),
                                      static_cast<unsigned long long>(Arg(a, 1)));
        if (name == "fib") return Fibonacci(static_cast<unsigned int>(Arg(a, 0)));
        if (name == "prime") return IsPrime(static_cast<unsigned long long>(Arg(a, 0)));
        if (name == "isprime" || name == "isdivisible0") return IsPrime(static_cast<unsigned long long>(Arg(a, 0)));
        if (name == "isdivisible") return IsDivisible(static_cast<unsigned long long>(Arg(a, 0)),
                                                      static_cast<unsigned long long>(Arg(a, 1)));
        if (name == "modinverse") return static_cast<double>(ModInverse(static_cast<unsigned long long>(Arg(a, 0)),
                                                                       static_cast<unsigned long long>(Arg(a, 1))));
        if (name == "npr") return Permutations(static_cast<unsigned int>(Arg(a, 0)),
                                               static_cast<unsigned int>(Arg(a, 1)));
        if (name == "nthroot") return NthRoot(Arg(a, 0), Arg(a, 1));
        if (name == "cabs") return ComplexAbs(NimComplex{ Arg(a, 0), Arg(a, 1) });
        if (name == "carg") return ComplexArg(NimComplex{ Arg(a, 0), Arg(a, 1) });
        if (name == "nextprime") return static_cast<double>(NextPrime(static_cast<unsigned long long>(Arg(a, 0))));
        if (name == "prevprime") return static_cast<double>(PreviousPrime(static_cast<unsigned long long>(Arg(a, 0))));
        if (name == "totient") return static_cast<double>(Totient(static_cast<unsigned long long>(Arg(a, 0))));
        if (name == "modpow") return static_cast<double>(ModPow(static_cast<unsigned long long>(Arg(a, 0)),
                                                                static_cast<unsigned long long>(Arg(a, 1)),
                                                                static_cast<unsigned long long>(Arg(a, 2))));

        if (name == "ncdf") return NormCDF(Arg(a, 0));
        if (name == "npdf") return NormPDF(Arg(a, 0));
        if (name == "ninv") return NormInv(Arg(a, 0));
        if (name == "chicdf") return ChiSquareCDF(Arg(a, 0), Arg(a, 1));
        if (name == "chiinv") return ChiSquareInv(Arg(a, 0), Arg(a, 1));
        if (name == "tcdf") return TCDF(Arg(a, 0), Arg(a, 1));
        if (name == "tinv") return TInv(Arg(a, 0), Arg(a, 1));
        if (name == "fcdf") return FCDF(Arg(a, 0), Arg(a, 1), Arg(a, 2));
        if (name == "finv") return FInv(Arg(a, 0), Arg(a, 1), Arg(a, 2));

        Throw(NIM_ERR_INVALID_ARGUMENT);
    }
};

} // namespace

/* Evaluates a calculator expression. Throws nim::Exception on failure. */
double Evaluate(const char* expression)
{
    Require(expression != nullptr, NIM_ERR_INVALID_ARGUMENT);
    Parser parser(expression);
    return parser.Parse();
}

} // namespace nim