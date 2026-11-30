#!/usr/bin/env python3
"""Qualify the actual Sheets47 ARM application against retained function cases.

Runs original supported DMCP5 3.58 ROM routines with PG5Dock's bridged I/O.
Private ROM inputs stay in PG5Dock; no hardware or firmware is changed. All
virtual disks and captures are retained. No files are removed.
"""
import argparse
from collections import Counter
from decimal import Decimal
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys
import time
import zlib

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tests'))
from function_regression import load_cases,digest,CASES

def checksum(data):return data+struct.pack('<I',zlib.crc32(data))

def workbook(disk,records,active=0,top=0,column=0,generation=1):
    directory=disk/'SHEETS47';directory.mkdir(parents=True,exist_ok=True)
    data=b'S47W'+struct.pack('<HHIHHBHB',1,0,generation,len(records),active,column,top,0)
    for row,column,text in records:
        encoded=text.encode('ascii');assert len(encoded)<=143
        data+=struct.pack('<HBBH',row,column,0,len(encoded))+encoded
    (directory/f'B{generation:07}.S47').write_bytes(checksum(data))
    (directory/f'HEAD{generation%2}.S47').write_bytes(checksum(b'S47H'+struct.pack('<I',generation)))

def predicate(case):
    expression=case['formula'][1:]
    if case.get('function')=='TRANSPOSE':expression='INDEX(TRANSPOSE(A1:A3),1,1)'
    if case['kind']=='number':
        reference=repr(float(case['expected']))
        if Decimal(case['expected'])==0:
            result=f'=({expression})=0'
        else:result=f'=ABS(({expression})/({reference})-1)<={case["relative_tolerance"]}'
    else:
        expected=case['expected']
        errors={'#NULL!':1,'#DIV/0!':2,'#VALUE!':3,'#REF!':4,'#NAME?':5,'#NUM!':6,'#N/A':7,'#SPILL!':9}
        if expected in errors:result=f'=ERROR.TYPE({expression})={errors[expected]}'
        elif expected in ('TRUE','FALSE'):result=f'=({expression})={expected}'
        else:
            try:Decimal(expected)
            except ArithmeticError:literal='"'+expected.replace('"','""')+'"'
            else:literal=expected
            result=f'=({expression})={literal}'
    assert len(result)<=143,(case['id'],result)
    return result

def host(binary,disk,commands,log):
    result=subprocess.run([str(binary),'--repl',str(disk)],input='\n'.join(commands+['quit'])+'\n',
                          text=True,capture_output=True,cwd=ROOT)
    log.write_text(result.stdout+result.stderr)
    if result.returncode:raise RuntimeError('Host fixture failed: '+str(log))
    return result.stdout

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pg5dock',type=Path,default=Path('/home/jacober/Projects/PG5Dock'))
    parser.add_argument('--program',type=Path,default=ROOT/'dist/sheets47-0.1.0/sheets47.pg5')
    args=parser.parse_args();binary=(ROOT/'build/host/sheets47-tests').resolve()
    out=ROOT/'build'/('pg5dock-functions-'+str(time.time_ns()));out.mkdir(parents=True)
    sys.path[:0]=[str(args.pg5dock),str(args.pg5dock/'.local/python')]
    from pg5dock.machine import Machine
    from pg5dock.keys import key_code
    from pg5dock.firmware import SHA256_358
    firmware=args.pg5dock/'.local/resources/DMCP5_flash_3.58.bin'
    assert digest(firmware)==SHA256_358
    record=load_cases();cases=record['cases'];checked=0;frames=0;peaks=[];checks=[]
    start=time.monotonic();program=args.program.resolve()
    qualification_inputs={str(path.relative_to(ROOT)):digest(path) for path in [Path(__file__).resolve(),ROOT/'tests/function_regression.py']}
    batch_size=112
    def tap(machine,key):
        code=key_code(key);machine.press_key(code);machine.settle();machine.release_key(code);machine.settle()
        assert machine.state in ('idle','usb','dmcp'),(key,machine.state,machine.error)
    def compare(machine,expected,path,grid_only=False):
        nonlocal frames
        actual=machine.pbm();path.write_bytes(actual)
        wanted=expected.read_bytes()
        if grid_only:
            header=len(b'P4\n400 240\n');region=slice(header+46*50,header+190*50)
            actual=actual[region];wanted=wanted[region]
        assert actual==wanted,'ARM frame differs from independently expected results: '+str(path)
        frames+=1
    fixtures=[(0,0,'1'),(1,0,'2'),(2,0,'3'),(0,1,'10'),(1,1,'20'),(2,1,'30')]
    # The application evaluates each predicate using its own ARM arithmetic.
    # Separate constant-result workbooks provide the expected summary pixels.
    # AND and SUM(IF()) evaluate every predicate; COUNTA verifies none are
    # missing. Positive/negative controls exercise both logical outcomes. The
    # active fixture is identical in both workbooks, including its source bar.
    for batch_start in range(0,len(cases),batch_size):
        batch=cases[batch_start:batch_start+batch_size];number=batch_start//batch_size
        folder=out/f'batch-{number:02d}';folder.mkdir()
        (folder/'cases.json').write_text(json.dumps(batch,indent=2)+'\n')
        actual_records=list(fixtures);expected_records=list(fixtures)
        for index,case in enumerate(batch):
            row=6+index;label=case['id']
            actual_records.extend([(row,0,label),(row,1,predicate(case))])
            expected_records.extend([(row,0,label),(row,1,'=TRUE')])
        # Both positive and negative controls prove that equality is sensitive
        # to TRUE/FALSE rather than just presence of formula-rendered content.
        last=6+len(batch)
        for offset,formula in enumerate(('=1=1','=1=2')):
            actual_records.extend([(last+offset,0,'CONTROL'),(last+offset,1,formula)])
            expected_records.extend([(last+offset,0,'CONTROL'),(last+offset,1,'=TRUE' if offset==0 else '=FALSE')])
        cells=f'B7:B{6+len(batch)}'
        summaries=[('ALL',f'=AND({cells})','=TRUE'),
                   ('BAD CONTROL','=AND(TRUE,FALSE)','=FALSE'),
                   ('GOOD CONTROL','=AND(TRUE,TRUE)','=TRUE'),
                   ('PASSED',f'=SUM(IF({cells},1,0))',str(len(batch))),
                   ('PRESENT',f'=COUNTA({cells})',str(len(batch))),
                   ('ANY FAILED',f'=NOT(AND({cells}))','=FALSE')]
        for row,(label,formula,expected) in enumerate(summaries):
            actual_records.extend([(row,2,label),(row,3,formula)])
            expected_records.extend([(row,2,label),(row,3,expected)])
        workbook(folder/'actual',actual_records);workbook(folder/'expected',expected_records)
        host(binary,folder/'expected'/'SHEETS47',['frame '+str(folder/'expected-summary.pbm')],folder/'expected.log')
        # Also check host predicates independently; no case is dropped merely
        # because it is not visible on the first six worksheet rows.
        values=host(binary,folder/'actual'/'SHEETS47',['value B'+str(7+i) for i in range(len(batch))],folder/'predicates.log')
        assert sum(line=='TRUE' for line in values.splitlines())==len(batch),'Host predicate fixture failed: '+str(folder)
        machine=Machine(program,folder/'actual',firmware=firmware)
        try:
            assert machine.settle()=='idle'
            compare(machine,folder/'expected-summary.pbm',folder/'arm-summary.pbm')
            peak=machine.heap.peak;peaks.append(peak)
            assert not machine.handles and not machine.write_enabled
            before=machine.frames;machine.settle();assert machine.frames==before,'Idle redraw'
            checked+=len(batch)
            print(f'PASS ARM function batch {number+1}: {len(batch)} cases ({checked}/{len(cases)})',flush=True)
        finally:machine.close()
    checks.append('all independent function predicates: AND, numeric pass count, presence count, positive/negative controls')
    # Native multi-cell results and their structural/undo paths are checked
    # against independent constant-value workbooks, including the old crash.
    folder=out/'spill-workflow';folder.mkdir()
    workbook(folder/'actual',[(0,0,'2'),(1,0,'3'),(0,2,'=TRANSPOSE($A$1:$A$2)'),(4,5,'99')])
    workbook(folder/'expected',[(0,0,'2'),(1,0,'3'),(0,2,'2'),(0,3,'3'),(4,5,'99')])
    steps=[([], 'initial'),(['F6','F2'],'insert'),(['F6','F1'],'undo'),(['F2'],'redo')]
    commands=[]
    for keys,name in steps:
        commands+=['key '+key for key in keys]+['frame '+str(folder/('expected-'+name+'.pbm'))]
    host(binary,folder/'expected'/'SHEETS47',commands,folder/'expected.log')
    machine=Machine(program,folder/'actual',firmware=firmware)
    try:
        assert machine.settle()=='idle'
        for keys,name in steps:
            for key in keys:tap(machine,key)
            compare(machine,folder/('expected-'+name+'.pbm'),folder/('arm-'+name+'.pbm'))
        # Preserve a literal clipboard when a child-only copy is refused, and
        # reject pasting into a child without turning its owner into #SPILL!.
        for key in ['EXIT','DOWN','F2','F1']+['RIGHT']*3+['F1']+['DOWN']*4+['RIGHT']*2+['F2']:
            tap(machine,key)
        for key in ['LEFT']*2+['UP']*4+['F2']:tap(machine,key)
        for key in ['EXIT','F5','F1']:tap(machine,key)
        restored=machine.replacement(program);machine.close();machine=restored
        assert machine.settle()=='idle'
        values=host(binary,folder/'actual'/'SHEETS47',['value C2','value D2','value F6'],folder/'restored.log')
        assert values.splitlines().count('3')==1 and values.splitlines().count('2')==2
        peaks.append(machine.heap.peak)
    finally:machine.close()
    checks.append('native TRANSPOSE spill, row insertion, undo/redo, partial-copy/paste protection and source-only save/reopen')
    folder=out/'fill-workflow';folder.mkdir()
    workbook(folder/'actual',[(0,0,'2'),(1,0,'3'),(0,2,'=$A$1:$A$2')])
    workbook(folder/'expected',[(0,0,'2'),(1,0,'3'),(0,2,'=#SPILL!'),(1,2,'2'),(2,2,'3')],active=1)
    host(binary,folder/'expected'/'SHEETS47',['frame '+str(folder/'expected.pbm')],folder/'expected.log')
    machine=Machine(program,folder/'actual',firmware=firmware)
    try:
        assert machine.settle()=='idle'
        for key in ['RIGHT','RIGHT','F2','DOWN','F3','LEFT','LEFT','EXIT']:tap(machine,key)
        # Constant golden cells establish independent values. Only the grid is
        # compared because the actual edit has a different dirty/status header.
        compare(machine,folder/'expected.pbm',folder/'arm.pbm',grid_only=True)
        for key in ['F5','F1']:tap(machine,key)
        restored=machine.replacement(program);machine.close();machine=restored
        assert machine.settle()=='idle'
        values=host(binary,folder/'actual'/'SHEETS47',['value C1','value C2','value C3'],folder/'restored.log')
        assert '\n#SPILL!\n' in values and '\n2\n' in values and '\n3\n' in values
        peaks.append(machine.heap.peak)
    finally:machine.close()
    checks.append('overlapping vertical-result fill and save/reopen without invalid spill references')
    # CRC-valid sources can still fail engine reconstruction (for example a
    # volatile formula whose result range grows after it was saved). Qualify
    # fallback and the following Save using the actual release ARM program.
    folder=out/'engine-recovery';folder.mkdir()
    workbook(folder/'actual',[(0,0,'7')])
    workbook(folder/'actual',[(0,0,'=B1:Z20')],generation=2)
    workbook(folder/'expected',[(0,0,'7')])
    expected=folder/'expected.pbm'
    host(binary,folder/'expected'/'SHEETS47',['frame '+str(expected)],folder/'expected.log')
    prior_head=folder/'actual'/'SHEETS47'/'HEAD1.S47'
    prior_bytes=prior_head.read_bytes()
    machine=Machine(program,folder/'actual',firmware=firmware)
    try:
        assert machine.settle()=='idle'
        compare(machine,expected,folder/'arm-recovered.pbm',grid_only=True)
        for key in ['F5','F1']:tap(machine,key)
        assert prior_head.read_bytes()==prior_bytes,'Save overwrote the only engine-valid prior head'
        assert (folder/'actual'/'SHEETS47'/'B0000003.S47').exists()
        reopened=machine.replacement(program);machine.close();machine=reopened
        assert machine.settle()=='idle'
        compare(machine,expected,folder/'arm-reopened.pbm',grid_only=True)
        peaks.append(machine.heap.peak)
    finally:machine.close()
    checks.append('engine-invalid newest generation falls back; subsequent Save preserves the loadable prior head and reopens')
    # Actual keypad/menu flow, editing, persistence and power on one public demo.
    disk=out/'workflow';machine=Machine(program,disk,firmware=firmware)
    try:
        assert machine.settle()=='idle'
        sequence=['F5','F4'];commands=['key '+key for key in sequence]
        expected=out/'workflow-demo.pbm';host(binary,out/'host-workflow',commands+['frame '+str(expected)],out/'workflow-demo.log')
        for key in sequence:tap(machine,key)
        compare(machine,expected,out/'arm-demo.pbm')
        for key in ['F5','F1','EXIT','4','4','ENTER','BSP','5','ENTER','F5','F1']:tap(machine,key)
        assert not machine.handles and not machine.write_enabled
        tap(machine,'SHIFT');tap(machine,'EXIT');assert not machine.powered
        tap(machine,'EXIT');assert machine.powered
        reopened=machine.replacement(program);machine.close();machine=reopened
        assert machine.settle()=='idle'
        expected=out/'workflow-reopened.pbm'
        host(binary,disk/'SHEETS47',['value D6','frame '+str(expected)],out/'workflow-reopened.log')
        assert '\n23.50\n' in (out/'workflow-reopened.log').read_text()
        compare(machine,expected,out/'arm-reopened.pbm')
        checks.extend(['demo pixels','edit/recalculate/save/reopen 18.50 -> 23.50','simulated off/on'])
        # New function categories and insertion exercised through real key codes.
        for key in ['EXIT','F3','F3','DOWN','ENTER']:tap(machine,key)
        (out/'arm-scientific-menu.pbm').write_bytes(machine.pbm())
        for key in ['DOWN']*5+['ENTER','0','F5','ENTER']:tap(machine,key) # SIN(0)
        for key in ['F5','F1']:tap(machine,key)
        text=host(binary,disk/'SHEETS47',['value B2'],out/'workflow-function.log')
        assert '\n0\n' in text
        checks.append('categorized scientific menu and SIN(0) insertion using device key adapter')
        tap(machine,'SETUP');assert machine.menu and machine.menu['native']
        tap(machine,'2');assert machine.menu and machine.menu['native']
        before=machine.serial.enabled;tap(machine,'2');assert machine.serial.enabled!=before
        tap(machine,'1');assert machine.state=='usb' and machine.filesystem.usb_owned
        (disk/'desktop-transfer.txt').write_text('Sheets47 validated ARM build\n')
        machine.eject_usb();machine.settle();tap(machine,'EXIT');tap(machine,'EXIT')
        assert machine.menu is None and machine.state=='idle'
        tap(machine,'SETUP');tap(machine,'1');assert machine.menu['native'];tap(machine,'EXIT')
        tap(machine,'3');tap(machine,'2');assert machine.menu['native']
        for _ in range(3):
            if machine.menu:tap(machine,'EXIT')
        assert machine.menu is None and machine.state=='idle'
        checks.append('native Setup/USB/console/Settings/System menus, modeled transfer/eject and return')
        home=machine.replacement();machine.close();machine=home
        assert machine.settle()=='idle' and machine.system_mode and machine.menu['native']
        checks.append('original DMCP launcher return')
    finally:machine.close()
    report={'date':'2026-11-30','status':'passed','program_sha256':digest(program),
            'interface':'3.18','firmware_version':'3.58','firmware_sha256':SHA256_358,
            'function_cases':checked,'function_groups':dict(Counter(c['group'] for c in cases)),
            'cases_sha256':digest(CASES),'oracle':record['oracle'],'compared_frames':frames,
            'qualification_inputs_sha256':qualification_inputs,
            'application_scope':checks,'installed_gui_passed':False,
            'guest_heap_peak_bytes':max(peaks),'elapsed_seconds':time.monotonic()-start,
            'evidence_directory':str(out.relative_to(ROOT)),
            'limits':'Selected original ROM routines with bridged I/O and synthetic RAM; no physical DM32 timing, memory, power or USB qualification'}
    (out/'report.json').write_text(json.dumps(report,indent=2)+'\n')
    (ROOT/'build/pg5dock-validation.json').write_text(json.dumps(report,indent=2)+'\n')
    print(f'PASS PG5Dock: {checked} ARM function cases, {frames} frame comparisons and menu/save/power workflows')

if __name__=='__main__':main()
