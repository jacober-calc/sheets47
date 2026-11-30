// Original Sheets47 code, MIT license. Extensions to Spreader's scalar functions.
// Parsing, coercion, dependencies and errors remain in Spreader's evaluator.
#pragma once
#include "scalar-numeric-functions.h"
#include <cmath>
#include <cstdint>
#include <numbers>

namespace Spreader::Sheets47Scientific {
inline constexpr double Pi=std::numbers::pi_v<double>;
enum class Unary : uint8_t { Abs, Sqrt, Exp, Ln, Log10, Sin, Cos, Tan, Asin, Acos, Atan,
    Sinh, Cosh, Tanh, Asinh, Acosh, Atanh, Degrees, Radians, Fact };

// The twenty single-argument additions share one evaluator node (registered
// in finite-scalar-function.cpp), so their code exists once instead of once
// per function (about 15 KiB of flash). Spreader coerces the argument through
// ScalarNumberArgument exactly as for any scalar function; the operation is
// then applied to the coerced number, and a NaN result becomes #NUM!.
inline double apply_unary(Unary which, double x) noexcept {
    switch (which) {
    case Unary::Abs: return std::fabs(x);
    case Unary::Sqrt: return std::sqrt(x);
    case Unary::Exp: return std::exp(x);
    case Unary::Ln: return x > 0 ? std::log(x) : Numeric::notANumber;
    case Unary::Log10: return x > 0 ? std::log10(x) : Numeric::notANumber;
    case Unary::Sin: return std::sin(x);
    case Unary::Cos: return std::cos(x);
    case Unary::Tan: return std::tan(x);
    case Unary::Asin: return std::asin(x);
    case Unary::Acos: return std::acos(x);
    case Unary::Atan: return std::atan(x);
    case Unary::Sinh: return std::sinh(x);
    case Unary::Cosh: return std::cosh(x);
    case Unary::Tanh: return std::tanh(x);
    case Unary::Asinh: return std::asinh(x);
    case Unary::Acosh: return std::acosh(x);
    case Unary::Atanh: return std::fabs(x) < 1 ? std::atanh(x) : Numeric::notANumber;
    case Unary::Degrees: return x / Pi * 180.;
    case Unary::Radians: return x / 180. * Pi;
    case Unary::Fact: {
        if (x < 0 || x >= 171) return Numeric::notANumber;
        double result = 1;
        for (unsigned n = 2; n <= unsigned(x); ++n) result *= n;
        return result;
    }
    }
    return Numeric::notANumber;
}
struct IdentityOp { double operator()(Number number) const noexcept { return number.value(); } };
using ScalarNumberArgument = ScalarDetail::ScalarFunction<IdentityOp, Typelist<Number>>;
struct PiOp { double operator()() const noexcept { return Pi; } };
using ScalarPi=ScalarDetail::ScalarFunction<PiOp,Typelist<>>;
using ScalarPowerFunction=ScalarDetail::ScalarFunction<NumericFunctions::Power,Typelist<Number,Number>>;
struct LogOp {
    double operator()(Number value) const noexcept {
        return value.value()>0?std::log10(value.value()):Numeric::notANumber;
    }
    double operator()(Number value,Number base) const noexcept {
        if(value.value()<=0||base.value()<=0)return Numeric::notANumber;
        if(base.value()==1)return Numeric::divByZero;
        return std::log(value.value())/std::log(base.value());
    }
};
using ScalarLog=ScalarDetail::ScalarFunction<LogOp,Typelist<Number>,Typelist<Number>>;
struct Atan2Op {
    double operator()(Number x,Number y) const noexcept {
        if(x.value()==0&&y.value()==0)return Numeric::divByZero;
        return std::atan2(y.value(),x.value()); // Spreadsheet argument order: x,y.
    }
};
using ScalarAtan2=ScalarDetail::ScalarFunction<Atan2Op,Typelist<Number,Number>>;
struct TruncOp {
    double operator()(Number value) const noexcept { return std::trunc(value.value()); }
    double operator()(Number value,Number digits) const noexcept {
        const double places=std::trunc(digits.value()),x=value.value();
        if(places>=0){
            if(places>308)return x;
            double factor=std::pow(10.,places),scaled=x*factor;
            return std::isfinite(scaled)?std::trunc(scaled)/factor:x;
        }
        if(places< -308)return 0.;
        double factor=std::pow(10.,-places);
        return std::trunc(x/factor)*factor;
    }
};
using ScalarTrunc=ScalarDetail::ScalarFunction<TruncOp,Typelist<Number>,Typelist<Number>>;
}
