#!/usr/bin/env python3
"""Regenerate retained golden cases using independent 80-digit mpmath arithmetic.

Only regeneration requires mpmath. Routine regression uses Python's standard
library and the checked-in cases. No TI tools or reference-project code runs.
"""
import json
from pathlib import Path
import mpmath as mp

ROOT=Path(__file__).resolve().parents[1]
mp.mp.dps=80
cases=[]

def numeric(group,formula,reference,tolerance='3e-12',absolute='0'):
    cases.append({'id':f'{group}-{len(cases):04d}','group':group,'formula':'='+formula,
                  'expected':mp.nstr(reference,65),'kind':'number',
                  'relative_tolerance':tolerance,'absolute_tolerance':absolute})

def exact(group,formula,expected):
    cases.append({'id':f'{group}-{len(cases):04d}','group':group,'formula':formula,'expected':expected,'kind':'exact'})

def arg(text):
    # Input formulas run in binary64. Quantize the input, then evaluate it with
    # independent high precision, rather than comparing different inputs.
    return mp.mpf(float(text))

def main():
    for example in json.loads((ROOT/'tests/function_examples.json').read_text()):
        try:value=mp.mpf(example['expected'])
        except ValueError:exact('catalog',example['formula'],example['expected'])
        else:numeric('catalog',example['formula'][1:],value)
        cases[-1]['function']=example['function']
    common=['-100','-10','-2.5','-1','-0.3','-1e-12','0','1e-100','1e-12','0.3','1','2.5','10','100']
    operations={
        'ABS':(mp.fabs,common+['-1e300','1e300']),
        'SQRT':(mp.sqrt,['0','1e-300','1e-100','0.25','1','2','81','1e100','1e300']),
        'EXP':(mp.exp,['-700','-100','-1','-1e-12','0','1e-12','1','100','700']),
        'LN':(mp.log,['1e-300','1e-100','0.1','0.999999','1','1.000001','2','10','1e300']),
        'LOG10':(mp.log10,['1e-300','1e-100','0.1','1','2','10','1e300']),
        'SIN':(mp.sin,common),'COS':(mp.cos,common),'TAN':(mp.tan,common),
        'ASIN':(mp.asin,['-1','-0.999','-0.5','-1e-100','0','1e-100','0.5','0.999','1']),
        'ACOS':(mp.acos,['-1','-0.999','-0.5','0','0.5','0.999','1']),
        'ATAN':(mp.atan,common+['-1e100','1e100']),
        'SINH':(mp.sinh,common),'COSH':(mp.cosh,common),'TANH':(mp.tanh,common),
        'ASINH':(mp.asinh,common+['-1e100','1e100']),
        'ACOSH':(mp.acosh,['1','1.000001','2','10','1e100','1e300']),
        'ATANH':(mp.atanh,['-0.999','-0.5','-1e-100','0','1e-100','0.5','0.999']),
        'DEGREES':(lambda x:x*180/mp.pi,common),
        'RADIANS':(lambda x:x*mp.pi/180,common),
    }
    for name,(function,values) in operations.items():
        for value in values:numeric('scientific',f'{name}({value})',function(arg(value)))
    for x in ['-10','-1','0','1','10']:
        for y in ['-10','-1','0','1','10']:
            if x=='0' and y=='0':continue
            numeric('quadrants',f'ATAN2({x},{y})',mp.atan2(arg(y),arg(x)))
    for base in ['0.5','2','10']:
        for x in ['1e-100','0.1','1','2','100','1e100']:
            numeric('logarithms',f'LOG({x},{base})',mp.log(arg(x))/mp.log(arg(base)))
    for x in ['-3','-2','0.25','0.5','1','2','3','10']:
        for y in ['-5','-1','0','1','2','5']:
            numeric('powers',f'POWER({x},{y})',mp.power(arg(x),arg(y)))
    for n in list(range(21))+[50,100,170]:numeric('factorial',f'FACT({n})',mp.factorial(n))
    for value in ['-1234.5678','-12.75','-1.25','-0.125','0','0.125','1.25','12.75','1234.5678','1.23456789e100','1.23456789e-100']:
        for digits in [-101,-100,-20,-3,-1,0,1,2,6,20,100,101]:
            scaled=mp.mpf(float(arg(value)*mp.power(10,digits))) # Binary64 scaled argument before integer rounding.
            magnitude=abs(scaled)
            for name in ['ROUND','ROUNDUP','ROUNDDOWN','TRUNC']:
                if name=='ROUND':rounded=mp.floor(magnitude+mp.mpf('0.5'))
                elif name=='ROUNDUP':rounded=mp.ceil(magnitude)
                else:rounded=mp.floor(magnitude)
                expected=mp.sign(scaled)*rounded/mp.power(10,digits)
                numeric('rounding',f'{name}({value},{digits})',expected)
    for values in [[1,2,3],[-1,0,1],[-3,-2,-1],[0,0,0],[1000000000000,1000000000001,1000000000002]]:
        args=','.join(map(str,values));mean=mp.fsum(values)/len(values)
        square=mp.fsum((mp.mpf(v)-mean)**2 for v in values)
        for name,expected in [('SUM',mp.fsum(values)),('AVERAGE',mean),('MIN',min(values)),('MAX',max(values)),
                              ('STDEV.S',mp.sqrt(square/(len(values)-1))),('STDEV.P',mp.sqrt(square/len(values)))]:
            numeric('statistics',f'{name}({args})',expected)
    errors={'SQRT(-1)':'#NUM!','LN(0)':'#NUM!','LN(-1)':'#NUM!','LOG(2,1)':'#DIV/0!',
            'LOG(2,-1)':'#NUM!','POWER(0,-1)':'#DIV/0!','POWER(-2,0.5)':'#NUM!',
            'EXP(1000)':'#NUM!','ASIN(2)':'#NUM!','ACOS(-2)':'#NUM!','ACOSH(0)':'#NUM!',
            'ATANH(1)':'#NUM!','ATANH(-1)':'#NUM!','ATAN2(0,0)':'#DIV/0!',
            'FACT(171)':'#NUM!','FACT(-0.1)':'#NUM!','ROUND(1.7e308,-308)':'#NUM!',
            'ABS("bad")':'#VALUE!','INDIRECT("AA1")':'#REF!','INDIRECT("A257")':'#REF!',
            'MOD(1,0)':'#DIV/0!','MATCH(9,A1:A3,0)':'#N/A','SQRT(1/0)':'#DIV/0!'}
    for formula,expected in errors.items():exact('errors','='+formula,expected)
    for formula,expected in [('=2+3*4','14'),('=10-2*3','4'),('=2+3^2','11'),('=(2+3)*4','20'),('=SUM(TRANSPOSE(A1:A3))','6'),
                             ('=IF(FALSE,SQRT(-1),7)','7'),('=DAY(DATE(2000,3,0))','29'),
                             ('=DAY(DATE(2100,3,0))','28'),('=HOUR(TIME(23,59,59))','23'),
                             ('=MINUTE(TIME(23,59,59))','59'),('=SECOND(TIME(23,59,59))','59'),
                             ('=TRIM(" a   b ")','a b'),('=CONCAT("LOG10(","ATAN2(")','LOG10(ATAN2('),
                             ('=LOG10(100)+ATAN2(1,0)+LOG10(10)','3'),('=ISNA(#N/A)','TRUE'),('=HOUR(0.99999999999)','23'),
                             ('=MINUTE(0.99999999999)','59'),('=SECOND(0.99999999999)','59')]:
        exact('regressions',formula,expected)
    for literal in ['0.36787944117144233','0.99999999999999999','1.7976931348623157e308']:
        numeric('regressions',literal,arg(literal))
    numeric('regressions','1e-3+2e-3*4',mp.mpf(9)/1000)
    # Literals longer than binary64's 17 significant digits keep the leading
    # digits (rounded) instead of failing to parse; expected values are exact.
    for literal in ['0.12345678901234567891','123456789012345678901234','-3.14159265358979323846264338327950288',
                    '0.000000000000000000001234567890123456789']:
        numeric('regressions',literal,mp.mpf(literal))
    record={'schema':1,'oracle':f'mpmath {mp.__version__}, 80 decimal digits; binary64 input values',
            'cases':cases,'note':'Golden values are generated independently of Spreader. Relative tolerance does not mask tiny nonzero results.'}
    (ROOT/'tests/function_cases.json').write_text(json.dumps(record,indent=2)+'\n')
    print(f'Generated {len(cases)} independent function cases')

if __name__=='__main__':main()
