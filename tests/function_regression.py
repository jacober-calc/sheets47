#!/usr/bin/env python3
"""Run retained independent numeric references through the real host adapter.

No downloads, cleanup or third-party Python dependencies. The same cases feed
PG5Dock tests of the actual application ARM binary.
"""
import argparse
from collections import Counter
from decimal import Decimal, localcontext
import hashlib
import json
from pathlib import Path
import subprocess
import time

ROOT=Path(__file__).resolve().parents[1]
CASES=ROOT/'tests/function_cases.json'

def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def load_cases():
    record=json.loads(CASES.read_text())
    assert record['schema']==1
    cases=record['cases']
    assert len({case['id'] for case in cases})==len(cases)
    assert len({case['function'] for case in cases if 'function' in case})==107
    assert all(len(case['formula'])<=143 for case in cases)
    return record

def matches(case,actual):
    if case['kind']=='exact':return actual==case['expected']
    try:
        with localcontext() as context:
            context.prec=90
            value=Decimal(actual);expected=Decimal(case['expected'])
            if not value.is_finite():return False
            tolerance=max(abs(expected)*Decimal(case['relative_tolerance']),Decimal(case['absolute_tolerance']))
            return abs(value-expected)<=tolerance
    except ArithmeticError:return False

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary',type=Path,default=ROOT/'build/host/sheets47-tests')
    parser.add_argument('--output',type=Path,default=ROOT/'build/host')
    args=parser.parse_args();args.output.mkdir(parents=True,exist_ok=True)
    record=load_cases();cases=record['cases'];start=time.monotonic()
    commands=['evaluate '+case['formula'] for case in cases]+['quit']
    result=subprocess.run([str(args.binary.resolve()),'--repl',str(args.output/'function-evaluation-disk')],
                          input='\n'.join(commands)+'\n',text=True,capture_output=True,cwd=ROOT)
    (args.output/'function-regression.log').write_text(result.stdout+result.stderr)
    actual=[line.partition('\t')[2] for line in result.stdout.splitlines() if line.startswith(('VALUE\t','REJECT\t'))]
    failures=[]
    for case,value in zip(cases,actual):
        if not matches(case,value):failures.append({'case':case,'actual':value})
    passed=result.returncode==0 and len(actual)==len(cases) and not failures
    report={'status':'passed' if passed else 'failed','cases':len(cases),'observed':len(actual),
            'groups':dict(Counter(case['group'] for case in cases)),'catalog_functions':107,
            'oracle':record['oracle'],'cases_sha256':digest(CASES),'binary_sha256':digest(args.binary),
            'elapsed_seconds':time.monotonic()-start,'failures':failures,
            'scope':'Real host Spreader adapter; independent retained high-precision references; no hardware claim'}
    (args.output/'function-regression.json').write_text(json.dumps(report,indent=2)+'\n')
    for failed in failures[:20]:print(f"FAIL {failed['case']['formula']}: {failed['actual']} expected {failed['case']['expected']}")
    if not passed:raise SystemExit(f'Function regression failed: {len(failures)} mismatches, {len(actual)}/{len(cases)} results, exit {result.returncode}')
    print(f'PASS {len(cases)} independent math/function regressions; all 107 catalog names covered')

if __name__=='__main__':main()
