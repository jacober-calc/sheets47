// Original Sheets47 code, MIT license. Extensions to Spreader's scalar functions.
// Parsing, coercion, dependencies and errors remain in Spreader's evaluator.
#pragma once
#include "scalar-numeric-functions.h"
#include <cmath>
#include <numbers>

namespace Spreader::Sheets47Scientific {
inline constexpr double Pi=std::numbers::pi_v<double>;
enum class Unary { Abs, Sqrt, Exp, Ln, Log10, Sin, Cos, Tan, Asin, Acos, Atan,
    Sinh, Cosh, Tanh, Asinh, Acosh, Atanh, Degrees, Radians, Fact };
template<Unary Which> struct UnaryOp {
    double operator()(Number number) const noexcept {
        const double x=number.value();
        if constexpr(Which==Unary::Abs)return std::fabs(x);
        if constexpr(Which==Unary::Sqrt)return std::sqrt(x);
        if constexpr(Which==Unary::Exp)return std::exp(x);
        if constexpr(Which==Unary::Ln)return x>0?std::log(x):Numeric::notANumber;
        if constexpr(Which==Unary::Log10)return x>0?std::log10(x):Numeric::notANumber;
        if constexpr(Which==Unary::Sin)return std::sin(x);
        if constexpr(Which==Unary::Cos)return std::cos(x);
        if constexpr(Which==Unary::Tan)return std::tan(x);
        if constexpr(Which==Unary::Asin)return std::asin(x);
        if constexpr(Which==Unary::Acos)return std::acos(x);
        if constexpr(Which==Unary::Atan)return std::atan(x);
        if constexpr(Which==Unary::Sinh)return std::sinh(x);
        if constexpr(Which==Unary::Cosh)return std::cosh(x);
        if constexpr(Which==Unary::Tanh)return std::tanh(x);
        if constexpr(Which==Unary::Asinh)return std::asinh(x);
        if constexpr(Which==Unary::Acosh)return std::acosh(x);
        if constexpr(Which==Unary::Atanh)return std::fabs(x)<1?std::atanh(x):Numeric::notANumber;
        if constexpr(Which==Unary::Degrees)return x/Pi*180.;
        if constexpr(Which==Unary::Radians)return x/180.*Pi;
        if constexpr(Which==Unary::Fact){
            if(x<0||x>=171)return Numeric::notANumber;
            double result=1;for(unsigned n=2;n<=unsigned(x);++n)result*=n;return result;
        }
    }
};
template<Unary Which> using ScalarUnary=ScalarDetail::ScalarFunction<UnaryOp<Which>,Typelist<Number>>;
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
