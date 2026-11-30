// Copyright (c) 2022, Eugene Gershnik
// SPDX-License-Identifier: BSD-3-Clause

#include "true-function-creation.h"
#include "../execution-context.h"
#include "../scalar-numeric-functions.h"
#include "../scalar-date-functions.h"
#include "../scalar-string-functions.h"
#include "../scalar-boolean-functions.h"
#include "../scalar-info-functions.h"

#include "engine/spreader_scientific.hpp"

#include <tuple>

namespace Spreader {

    template<class Op, bool HasArgs = (Op::minArgs > 0)>
    class FiniteScalarFunction : public TrueFunctionNodeBase {
        using Super = TrueFunctionNodeBase;

    protected:
        struct ExecutionStackEntry : Super::ExecutionStackEntry {
            using Super::ExecutionStackEntry::ExecutionStackEntry;

            SPR_NO_UNIQUE_ADDRESS Op op;
            Size extent{1,1};
        };
        
        FiniteScalarFunction(ArgumentList && args) noexcept:
            Super(std::move(args)) {
        }
        ~FiniteScalarFunction() noexcept = default;
    public:
        auto onAfterArgument(ExecutionContext & context) const -> TraversalEventOutcome override {

            auto entry = static_cast<ExecutionStackEntry *>(context.stackPointer);
            
            if (!context.suppressEvaluation) {
                
                if constexpr (Op::hasContext) {
                    if (entry->handledChildIdx == 0) {
                        setContext(entry->op, context);
                    }
                }
                
                bool res = context.generateScalar(context.returnedValue, [&, entry](const Scalar & val) {
                    entry->op.handleArgument(entry->handledChildIdx, val);
                });
                if (!res)
                    return TraversalEventOutcome::Pause;
            }
            
            entry->extent.extendTo(context.returnedExtent);
            return TraversalEventOutcome::Continue;
        }

        auto execute(ExecutionContext & context) const -> bool override {
            auto entry = static_cast<ExecutionStackEntry *>(context.stackPointer);
            if (!context.suppressEvaluation) {
                context.returnedValue = std::move(entry->op.result());
            }
            context.returnedExtent = entry->extent;
            return true;
        }
        
    private:
        template<class X = Op>
        requires(X::hasContext)
        static void setContext(X & op, ExecutionContext & context) {
            if constexpr (std::is_same_v<std::remove_cvref_t<typename X::Context>, NameManager>) {
                op.setContext(context.names());
            } else {
                static_assert(dependentFalse<X>, "context passing not defined");
            }
        }

    };

    template<class Op>
    class FiniteScalarFunction<Op, false> : public TrueFunctionNodeBase {
        using Super = TrueFunctionNodeBase;

    protected:
        FiniteScalarFunction(ArgumentList && args) noexcept:
            Super(std::move(args)) {
        }
        ~FiniteScalarFunction() noexcept = default;
    public:
        auto onAfterArgument(ExecutionContext & /*context*/) const -> TraversalEventOutcome override {
            SPR_FATAL_ERROR("arguments for function with no arguments");
        }

        auto execute(ExecutionContext & context) const -> bool override {
            if (!context.suppressEvaluation) {
                if constexpr (Op::hasContext) {
                 
                    Op op;
                    setContext(op, context);
                    context.returnedValue = std::move(op.result());
                } else {
                    context.returnedValue = std::move(Op().result());
                }
            }
            context.returnedExtent = Size{1, 1};
            return true;
        }
        
    private:
        template<class X = Op>
        requires(X::hasContext)
        static void setContext(X & op, ExecutionContext & context) {
            if constexpr (std::is_same_v<std::remove_cvref_t<typename X::Context>, NameManager>) {
                op.setContext(context.names());
            } else {
                static_assert(dependentFalse<X>, "context passing not defined");
            }
        }

    };

    #define SPR_MAP_FUNCTION(id, prefix, type) SPR_MAP_FUNCTION_ID_TO_IMPL(id, prefix, type::minArgs, type::maxArgs, FiniteScalarFunction<type>);

    SPR_MAP_FUNCTION(FunctionId::Address,       "ADDRESS",    ScalarAddress);
    SPR_MAP_FUNCTION(FunctionId::Ceil,          "CEIL",       ScalarCeil);
    SPR_MAP_FUNCTION(FunctionId::Date,          "DATE",       ScalarDate);
    SPR_MAP_FUNCTION(FunctionId::DateDif,       "DATEDIF",    ScalarDateDif);
    SPR_MAP_FUNCTION(FunctionId::Day,           "DAY",        ScalarDay);
    SPR_MAP_FUNCTION(FunctionId::Days,          "DAYS",       ScalarDays);
    SPR_MAP_FUNCTION(FunctionId::EDate,         "EDATE",      ScalarEDate);
    SPR_MAP_FUNCTION(FunctionId::EOMonth,       "EOMONTH",    ScalarEOMonth);
    SPR_MAP_FUNCTION(FunctionId::ErrorType,     "ERROR.TYPE", ScalarErrorType);
    SPR_MAP_FUNCTION(FunctionId::Find,          "FIND",       ScalarFind);
    SPR_MAP_FUNCTION(FunctionId::Floor,         "FLOOR",      ScalarFloor);
    SPR_MAP_FUNCTION(FunctionId::Hour,          "HOUR",       ScalarHour);
    SPR_MAP_FUNCTION(FunctionId::Int,           "INT",        ScalarInt);
    SPR_MAP_FUNCTION(FunctionId::IsBlank,       "ISBLANK",    ScalarIsBlank);
    SPR_MAP_FUNCTION(FunctionId::IsErr,         "ISERR",      ScalarIsErr);
    SPR_MAP_FUNCTION(FunctionId::IsError,       "ISERROR",    ScalarIsError);
    SPR_MAP_FUNCTION(FunctionId::IsEven,        "ISEVEN",     ScalarIsEven);
    SPR_MAP_FUNCTION(FunctionId::IsLogical,     "ISLOGICAL",  ScalarIsLogical);
    SPR_MAP_FUNCTION(FunctionId::IsNA,          "ISNA",       ScalarIsNA);
    SPR_MAP_FUNCTION(FunctionId::IsNonText,     "ISNONTEXT",  ScalarIsNonText);
    SPR_MAP_FUNCTION(FunctionId::IsNumber,      "ISNUMBER",   ScalarIsNumber);
    SPR_MAP_FUNCTION(FunctionId::IsOdd,         "ISODD",      ScalarIsOdd);
    SPR_MAP_FUNCTION(FunctionId::IsoWeekNum,    "ISOWEEKNUM", ScalarIsoWeekNum);
    SPR_MAP_FUNCTION(FunctionId::IsText,        "ISTEXT",     ScalarIsText);
    SPR_MAP_FUNCTION(FunctionId::Left,          "LEFT",       ScalarLeft);
    SPR_MAP_FUNCTION(FunctionId::Len,           "LEN",        ScalarLen);
    SPR_MAP_FUNCTION(FunctionId::Lower,         "LOWER",      ScalarLower);
    SPR_MAP_FUNCTION(FunctionId::Mid,           "MID",        ScalarMid);
    SPR_MAP_FUNCTION(FunctionId::Minute,        "MINUTE",     ScalarMinute);
    SPR_MAP_FUNCTION(FunctionId::Mod,           "MOD",        ScalarMod);
    SPR_MAP_FUNCTION(FunctionId::Month,         "MONTH",      ScalarMonth);
    SPR_MAP_FUNCTION(FunctionId::MRound,        "MROUND",     ScalarMRound);
    SPR_MAP_FUNCTION(FunctionId::Not,           "NOT",        ScalarNot);
    SPR_MAP_FUNCTION(FunctionId::Now,           "NOW",        ScalarNow);
    SPR_MAP_FUNCTION(FunctionId::Replace,       "REPLACE",    ScalarReplace);
    SPR_MAP_FUNCTION(FunctionId::Right,         "RIGHT",      ScalarRight);
    SPR_MAP_FUNCTION(FunctionId::Round,         "ROUND",      ScalarRound);
    SPR_MAP_FUNCTION(FunctionId::RoundDown,     "ROUNDDOWN",  ScalarRoundDown);
    SPR_MAP_FUNCTION(FunctionId::RoundUp,       "ROUNDUP",    ScalarRoundUp);
    SPR_MAP_FUNCTION(FunctionId::Second,        "SECOND",     ScalarSecond);
    SPR_MAP_FUNCTION(FunctionId::Sign,          "SIGN",       ScalarSign);
    SPR_MAP_FUNCTION(FunctionId::Substitute,    "SUBSTITUTE", ScalarSubstitute);
    SPR_MAP_FUNCTION(FunctionId::Time,          "TIME",       ScalarTime);
    SPR_MAP_FUNCTION(FunctionId::Today,         "TODAY",      ScalarToday);
    SPR_MAP_FUNCTION(FunctionId::Trim,          "TRIM",       ScalarTrim);
    SPR_MAP_FUNCTION(FunctionId::Upper,         "UPPER",      ScalarUpper);
    SPR_MAP_FUNCTION(FunctionId::Weekday,       "WEEKDAY",    ScalarWeekday);
    SPR_MAP_FUNCTION(FunctionId::WeekNum,       "WEEKNUM",    ScalarWeekNum);
    SPR_MAP_FUNCTION(FunctionId::Year,          "YEAR",       ScalarYear);

    // Sheets47 additions use the same scalar/coercion/evaluation machinery.
    using namespace Sheets47Scientific;

    // The twenty single-argument additions share this node: argument handling
    // is the single FiniteScalarFunction<ScalarNumberArgument> instantiation,
    // and execute() applies the selected operation to the coerced number. The
    // double result converts through Scalar(double) exactly as a scalar
    // function's result does (NaN becomes #NUM!, the division pattern #DIV/0!).
    class Sheets47UnaryNode : public FiniteScalarFunction<ScalarNumberArgument> {
        using Super = FiniteScalarFunction<ScalarNumberArgument>;
    protected:
        Sheets47UnaryNode(ArgumentList && args, Unary which) noexcept:
            Super(std::move(args)),
            m_which(which) {
        }
        ~Sheets47UnaryNode() noexcept = default;
    public:
        auto execute(ExecutionContext & context) const -> bool override {
            auto entry = static_cast<ExecutionStackEntry *>(context.stackPointer);
            if (!context.suppressEvaluation) {
                Scalar argument = entry->op.result();
                if (auto number = get<Number>(&argument))
                    context.returnedValue = Scalar(apply_unary(m_which, number->value()));
                else
                    context.returnedValue = std::move(argument);
            }
            context.returnedExtent = entry->extent;
            return true;
        }
    private:
        Unary m_which;
    };

    template<Unary Which>
    class Sheets47Unary : public Sheets47UnaryNode {
    protected:
        Sheets47Unary(ArgumentList && args) noexcept:
            Sheets47UnaryNode(std::move(args), Which) {
        }
        ~Sheets47Unary() noexcept = default;
    };
    #define SHEETS47_MAP_UNARY(id, prefix, which) SPR_MAP_FUNCTION_ID_TO_IMPL(id, prefix, 1, 1, Sheets47Unary<which>)

    SHEETS47_MAP_UNARY(FunctionId::Abs, "ABS", Unary::Abs);
    SHEETS47_MAP_UNARY(FunctionId::Sqrt, "SQRT", Unary::Sqrt);
    SHEETS47_MAP_UNARY(FunctionId::Exp, "EXP", Unary::Exp);
    SHEETS47_MAP_UNARY(FunctionId::Ln, "LN", Unary::Ln);
    SHEETS47_MAP_UNARY(FunctionId::Log10, "LOG10", Unary::Log10);
    SHEETS47_MAP_UNARY(FunctionId::Sin, "SIN", Unary::Sin);
    SHEETS47_MAP_UNARY(FunctionId::Cos, "COS", Unary::Cos);
    SHEETS47_MAP_UNARY(FunctionId::Tan, "TAN", Unary::Tan);
    SHEETS47_MAP_UNARY(FunctionId::Asin, "ASIN", Unary::Asin);
    SHEETS47_MAP_UNARY(FunctionId::Acos, "ACOS", Unary::Acos);
    SHEETS47_MAP_UNARY(FunctionId::Atan, "ATAN", Unary::Atan);
    SHEETS47_MAP_UNARY(FunctionId::Sinh, "SINH", Unary::Sinh);
    SHEETS47_MAP_UNARY(FunctionId::Cosh, "COSH", Unary::Cosh);
    SHEETS47_MAP_UNARY(FunctionId::Tanh, "TANH", Unary::Tanh);
    SHEETS47_MAP_UNARY(FunctionId::Asinh, "ASINH", Unary::Asinh);
    SHEETS47_MAP_UNARY(FunctionId::Acosh, "ACOSH", Unary::Acosh);
    SHEETS47_MAP_UNARY(FunctionId::Atanh, "ATANH", Unary::Atanh);
    SHEETS47_MAP_UNARY(FunctionId::Degrees, "DEGREES", Unary::Degrees);
    SHEETS47_MAP_UNARY(FunctionId::Radians, "RADIANS", Unary::Radians);
    SHEETS47_MAP_UNARY(FunctionId::Fact, "FACT", Unary::Fact);
    SPR_MAP_FUNCTION(FunctionId::Power, "POWER", ScalarPowerFunction);
    SPR_MAP_FUNCTION(FunctionId::Log, "LOG", ScalarLog);
    SPR_MAP_FUNCTION(FunctionId::Pi, "PI", ScalarPi);
    SPR_MAP_FUNCTION(FunctionId::Atan2, "ATAN2", ScalarAtan2);
    SPR_MAP_FUNCTION(FunctionId::Trunc, "TRUNC", ScalarTrunc);
}
