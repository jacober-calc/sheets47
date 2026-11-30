// Copyright (c) 2022, Eugene Gershnik
// SPDX-License-Identifier: BSD-3-Clause

#ifndef SPR_HEADER_SCALAR_NUMERIC_FUNCTIONS_H_INCLUDED
#define SPR_HEADER_SCALAR_NUMERIC_FUNCTIONS_H_INCLUDED

#include <spreader/number.h>
#include "scalar-operators.h"
#include "scalar-function.h"

namespace Spreader {

    constexpr auto operator+(Number lhs, Number rhs) noexcept -> double { return lhs.value() + rhs.value(); }
    constexpr auto operator-(Number lhs, Number rhs) noexcept -> double { return lhs.value() - rhs.value(); }
    constexpr auto operator*(Number lhs, Number rhs) noexcept -> double { return lhs.value() * rhs.value(); }
    constexpr auto operator/(Number lhs, Number rhs) noexcept -> double {
        if (rhs.value() == 0.) {
            return Numeric::divByZero;
        }
        return lhs.value() / rhs.value();
    }

    constexpr auto operator-(Number arg) noexcept -> Number { return Number(-arg.m_value); }
    constexpr auto operator+(Number arg) noexcept -> Number { return arg; }

    struct NumericFunctions {

        struct Percent {
            constexpr auto operator()(Number arg) const noexcept -> Number
                { return Number(arg.m_value / 100); }
        };

        struct Sign {
            constexpr auto operator()(Number arg) const noexcept -> Number
                { return Numeric::signum(arg.m_value); }
        };

        struct Power {
            auto operator()(Number val, Number exp) const noexcept -> double {
            
                if (val.value() < 0 && std::trunc(exp.value()) != exp.value())
                    return Numeric::notANumber;
                if (val.value() == 0) {
                    if (exp.value() == 0)
                        return Numeric::notANumber;
                    if (exp.value() < 0)
                        return Numeric::divByZero;
                }
                return std::pow(val.value(), exp.value());
            }
        };

        template<Numeric::RoundMode Mode>
        struct RoundToMultiple {
            constexpr auto operator()(Number val, Number mult) const noexcept -> double {
                if (val.value() == 0 || mult.value() == 0)
                    return 0.;
                //For reasons unknown Excel has different error conditions for MROUND vs. CEILING/FLOOR
                if constexpr (Mode != Numeric::RoundMode::Round) {
                    if (val.value() > 0 && mult.value() < 0)
                        return Numeric::notANumber;
                } else {
                    if (std::signbit(val.value()) != std::signbit(mult.value()))
                        return Numeric::notANumber;
                }
                return Numeric::round<Mode>(val.value() / mult.value()) * mult.value();
            }
        };

        template<Numeric::RoundMode Mode>
        struct RoundToPrecision {
            static auto roundMagnitude(double value) noexcept -> double {
                if constexpr(Mode==Numeric::RoundMode::Round)return std::round(value);
                // ROUNDUP/ROUNDDOWN act away from/toward zero, including negatives.
                return std::copysign(Numeric::round<Mode>(std::fabs(value)),value);
            }
            auto operator()(Number val, Number precision) const noexcept -> double {
                double digits=std::trunc(precision.value()),value=val.value();
                if(digits>=0){
                    if(digits>308)return value;
                    double power=std::pow(10.,digits),scaled=value*power;
                    if(!std::isfinite(scaled))return value;
                    return roundMagnitude(scaled)/power;
                }
                if(digits< -308)return 0.;
                double power=std::pow(10.,-digits);
                // Return double so nonfinite rounding results use normal #NUM!
                // conversion rather than entering Number as an invalid value.
                return roundMagnitude(value/power)*power;
            }
        };

        struct Int {
            auto operator()(Number val) const noexcept -> Number {
                return Number(std::floor(val.m_value));
            }
        };

        struct Mod {
            auto operator()(Number val, Number divisor) const noexcept -> double{
                if (divisor.value() == 0)
                    return Numeric::divByZero;
                return Numeric::flooredModulo(val.value(), divisor.value());
            }
        };
    };

    using ScalarNegate =    ScalarDetail::UnaryOperator<std::negate<>,              true,  Number>;
    using ScalarAffirm =    ScalarDetail::UnaryOperator<std::identity,              true,  Number>;
    using ScalarPercent =   ScalarDetail::UnaryOperator<NumericFunctions::Percent,  false, Number>;

    using ScalarAdd =       ScalarDetail::BinaryOperator<std::plus<>,               Number>;
    using ScalarSubtract =  ScalarDetail::BinaryOperator<std::minus<>,              Number>;
    using ScalarMultiply =  ScalarDetail::BinaryOperator<std::multiplies<>,         Number>;
    using ScalarDivide =    ScalarDetail::BinaryOperator<std::divides<>,            Number>;
    using ScalarPower =     ScalarDetail::BinaryOperator<NumericFunctions::Power,   Number>;


    using ScalarCeil =      ScalarDetail::ScalarFunction<NumericFunctions::RoundToMultiple<Numeric::RoundMode::Ceiling>, Typelist<Number, Number>>;
    using ScalarFloor =     ScalarDetail::ScalarFunction<NumericFunctions::RoundToMultiple<Numeric::RoundMode::Floor>, Typelist<Number, Number>>;
    using ScalarInt =       ScalarDetail::ScalarFunction<NumericFunctions::Int, Typelist<Number>>;
    using ScalarMod =       ScalarDetail::ScalarFunction<NumericFunctions::Mod, Typelist<Number, Number>>;
    using ScalarMRound =    ScalarDetail::ScalarFunction<NumericFunctions::RoundToMultiple<Numeric::RoundMode::Round>, Typelist<Number, Number>>;
    using ScalarRound =     ScalarDetail::ScalarFunction<NumericFunctions::RoundToPrecision<Numeric::RoundMode::Round>, Typelist<Number, Number>>;
    using ScalarRoundUp =   ScalarDetail::ScalarFunction<NumericFunctions::RoundToPrecision<Numeric::RoundMode::Ceiling>, Typelist<Number, Number>>;
    using ScalarRoundDown = ScalarDetail::ScalarFunction<NumericFunctions::RoundToPrecision<Numeric::RoundMode::Floor>, Typelist<Number, Number>>;
    using ScalarSign =      ScalarDetail::ScalarFunction<NumericFunctions::Sign, Typelist<Number>>;
}


#endif 
