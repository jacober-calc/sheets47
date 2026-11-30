#!/usr/bin/env python3
"""Capture real application screens and typeset the release artwork/manual.

Uses the installed Cairo/Pillow libraries and system document fonts. All output
and capture logs are retained in the repository; nothing is downloaded/deleted.
"""
from pathlib import Path
import subprocess
import time
import cairo
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]
MEDIA=ROOT/'docs/media'
PAPER=(0.96,0.95,0.91)
INK=(0.13,0.16,0.16)
MUTED=(0.34,0.38,0.37)
GOLD=(0.64,0.43,0.19)
DEMO=['key F5','key F4']
SCREENS=[
    ('01-worksheet',[], 'The working sheet', 'Inputs, formulas, and dependent results in one view.'),
    ('02-formula-entry',['key F1'],'Formula entry','Inspect and edit the source of the selected cell.'),
    ('03-range',['key LEFT','key LEFT','key F2','key DOWN','key DOWN'],'Range operations','Select a rectangle for copy, fill, clear, or formatting.'),
    ('04-function-categories',['key F3','key F3'],'Function categories','Eight groups organize 107 names and their argument hints.'),
    ('05-scientific-functions',['key F3','key F3','key DOWN','key ENTER'],'Scientific functions','Browse functions; insert the selected name into a formula.'),
    ('06-history',['key LEFT','key LEFT','key ENTER','key BSP','key 5','key ENTER','key F6','key F6'],'Edit history','Undo and redo values, formulas, formats, and row changes.'),
]

def text(c,value,x,y,size=12,bold=False,color=INK,mono=False):
    c.set_source_rgb(*color)
    c.select_font_face('DejaVu Sans Mono' if mono else 'Liberation Sans',
                       cairo.FONT_SLANT_NORMAL,cairo.FONT_WEIGHT_BOLD if bold else cairo.FONT_WEIGHT_NORMAL)
    c.set_font_size(size);c.move_to(x,y);c.show_text(value)

def paragraph(c,value,x,y,width,size=11,leading=None,color=INK):
    leading=leading or size*1.42
    for source in value.split('\n'):
        line=''
        for word in source.split():
            trial=(line+' '+word).strip()
            c.select_font_face('Liberation Sans',cairo.FONT_SLANT_NORMAL,cairo.FONT_WEIGHT_NORMAL);c.set_font_size(size)
            if c.text_extents(trial).x_advance>width and line:
                text(c,line,x,y,size,color=color);y+=leading;line=word
            else:line=trial
        if line:text(c,line,x,y,size,color=color);y+=leading
    return y

def rule(c,x,y,w,color=GOLD,weight=1):
    c.set_source_rgb(*color);c.set_line_width(weight);c.move_to(x,y);c.line_to(x+w,y);c.stroke()

def rectangle(c,x,y,w,h,color):
    c.set_source_rgb(*color);c.rectangle(x,y,w,h);c.fill()

def screen(c,name,x,y,width):
    source=cairo.ImageSurface.create_from_png(str(MEDIA/'screenshots'/(name+'.png')))
    height=width*240/400
    rectangle(c,x-2,y-2,width+4,height+4,INK)
    c.save();c.translate(x,y);c.scale(width/source.get_width(),height/source.get_height())
    c.set_source_surface(source,0,0);c.get_source().set_filter(cairo.FILTER_NEAREST)
    c.paint();c.restore()
    return y+height

def canvas(path,w,h):
    s=cairo.ImageSurface(cairo.FORMAT_RGB24,w,h);c=cairo.Context(s)
    rectangle(c,0,0,w,h,PAPER)
    return s,c

def capture():
    out=ROOT/'build'/('release-media-'+str(time.time_ns()));out.mkdir(parents=True)
    target=MEDIA/'screenshots';target.mkdir(parents=True,exist_ok=True)
    for name,keys,_,_ in SCREENS:
        pbm=out/(name+'.pbm')
        commands=DEMO+keys+['value D6','frame '+str(pbm),'quit']
        result=subprocess.run([str(ROOT/'build/host/sheets47-tests'),'--repl',str(out/name/'SHEETS47')],
                              input='\n'.join(commands)+'\n',text=True,capture_output=True,cwd=ROOT)
        (out/(name+'.log')).write_text(result.stdout+result.stderr)
        expected='23.50' if name=='06-history' else '18.50'
        if result.returncode or '\n'+expected+'\n' not in result.stdout:raise RuntimeError('Capture failed: '+name)
        with Image.open(pbm) as image:
            assert image.size==(400,240)
            image.resize((1200,720),Image.Resampling.NEAREST).save(target/(name+'.png'))
    return out

def cover():
    s,c=canvas(MEDIA/'sheets47-cover.png',1600,900)
    text(c,'SHEETS47  /  SCIENTIFIC WORKSHEET',72,73,19,bold=True)
    text(c,'DM32',1438,73,23,bold=True,mono=True);rule(c,72,106,1456,weight=2)
    text(c,'SHEETS47',66,246,104,bold=True)
    text(c,'Scientific worksheet',74,319,38)
    text(c,'for the DM32.',74,365,38)
    paragraph(c,'Enter quantities. Relate them with formulas. Examine the results together.',74,438,505,25,36)
    rule(c,74,566,90,weight=4)
    text(c,'107 FUNCTION NAMES',74,617,25,bold=True)
    text(c,'Eight categories. Argument hints.',74,655,23,color=MUTED)
    text(c,'Ranges, references, and edit history.',74,696,23,color=MUTED)
    screen(c,'01-worksheet',728,236,800)
    text(c,'WORKSHEET VIEW  /  ORIGINAL DISPLAY OUTPUT',728,757,17,mono=True,color=MUTED)
    rule(c,72,807,1456,color=MUTED)
    text(c,'0.1.0  /  FIRST PRE-RELEASE',74,849,19,bold=True)
    text(c,'A worksheet at hand.',1195,849,23,color=MUTED)
    s.write_to_png(str(MEDIA/'sheets47-cover.png'))

def workflow():
    s,c=canvas(MEDIA/'sheets47-workflow.png',1800,1430)
    text(c,'A WORKSHEET, FROM ENTRY TO RESULT',64,69,36,bold=True)
    text(c,'Sheets47 0.1.0  /  Application display captures',64,108,21,color=MUTED)
    for n,index in enumerate([0,1,2,4]):
        name,_,title,caption=SCREENS[index];x=64+(n%2)*872;y=174+(n//2)*610
        text(c,f'0{n+1}  {title.upper()}',x,y-22,21,bold=True)
        screen(c,name,x,y,800)
        text(c,caption,x,y+516,20,color=MUTED)
    rule(c,64,1360,1672,color=MUTED)
    text(c,'Actual 400 × 240 display output, enlarged without smoothing.',64,1397,19,color=MUTED)
    s.write_to_png(str(MEDIA/'sheets47-workflow.png'))

W,H=595.276,841.89

def page(c,number,title,subtitle):
    rectangle(c,0,0,W,H,(1,1,1));rectangle(c,0,0,9,H,GOLD)
    text(c,'SHEETS47  /  OPERATING GUIDE',42,33,8.5,bold=True,mono=True)
    text(c,'DM32',510,33,9,bold=True,mono=True);rule(c,42,45,511)
    text(c,title,42,101,31,bold=True)
    paragraph(c,subtitle,43,126,505,11,color=MUTED)
    rule(c,42,795,511,color=MUTED,weight=0.5)
    text(c,'0.1.0  /  FIRST PRE-RELEASE',42,815,8.5,bold=True)
    text(c,f'{number:02}',535,815,9,mono=True)

def section(c,title,x,y,width=511):
    text(c,title.upper(),x,y,11,bold=True,color=GOLD);rule(c,x,y+8,width,color=(0.8,0.8,0.76),weight=0.5)
    return y+28

def pairs(c,rows,x,y,width=511,key_width=130,size=10.5):
    for key,meaning in rows:
        text(c,key,x,y,size,bold=True,mono=True)
        bottom=paragraph(c,meaning,x+key_width,y,width-key_width,size)
        y=max(y+22,bottom+7)
    return y

def guide(path):
    s=cairo.PDFSurface(str(path),W,H)
    for k,v in [(cairo.PDF_METADATA_TITLE,'Sheets47 — Operating Guide'),
                (cairo.PDF_METADATA_AUTHOR,'Eric James'),
                (cairo.PDF_METADATA_SUBJECT,'Scientific worksheet for the SwissMicros DM32; version 0.1.0, first pre-release'),
                (cairo.PDF_METADATA_CREATE_DATE,'2026-11-30T12:00:00Z'),
                (cairo.PDF_METADATA_MOD_DATE,'2026-11-30T12:00:00Z')]:s.set_metadata(k,v)
    c=cairo.Context(s)
    page(c,1,'Sheets47','Scientific worksheet for the SwissMicros DM32')
    y=paragraph(c,'Enter quantities, connect them with formulas, and examine the results together. Change an input and its dependent results recalculate in place.',43,181,492,13,19)
    screen(c,'01-worksheet',43,253,508)
    text(c,'01  The demonstration worksheet. D2 contains =B2*C2.',43,581,9.5,color=MUTED)
    y=section(c,'A worksheet at hand',43,630)
    y=paragraph(c,'107 function names in eight categories. Relative and absolute references. Copy, paste, and fill down. Row commands, number formats, and undo/redo.',43,y,492,12,18)
    y=paragraph(c,'This first pre-release is for evaluation. Complete physical DM32 qualification of the current image remains outstanding.',43,y+18,492,10.5,15,color=MUTED)
    assert y<780;c.show_page()

    page(c,2,'Installation & first run','DM32 · DMCP5 3.58 or later · USB data cable and computer')
    y=166
    steps=[
        ('01','Save your normal calculator state and back up the internal disk. Keep the normal DM32 .pg5 available for reloading.'),
        ('02','Connect USB. In the normal calculator select SETUP → File → Activate USB Disk.'),
        ('03','Copy SHEETS47.pg5 to /APPS on the calculator disk. Create /APPS if necessary. Keep the manuals and pictures on your computer.'),
        ('04','Safely eject the calculator disk, then leave USB disk mode.'),
        ('05','Select SETUP → System → Reset to DMCP menu. Choose Load program, select /APPS/SHEETS47.pg5, and press ENTER.'),
    ]
    y=pairs(c,steps,43,y,505,35,11)
    y=paragraph(c,'Sheets47 becomes the active application. No separate resource file is required. Loading and USB procedures: SwissMicros DM32 User Manual, sections 21.1.4 and 21.3.4.',43,y+1,505,10,14,color=MUTED)
    y=section(c,'Try the demonstration',43,y+27)
    y=pairs(c,[('FILE → DEMO','The worksheet opens with D2 selected. D6 totals 18.50.'),
               ('4, 4','Move left twice to B2.'),
               ('ENTER, BSP, 5','Replace the quantity 3 with 5; press ENTER to accept.'),
               ('Read D2 / D6','The line total is 12.50 and the total is 23.50.'),
               ('FILE → SAVE','Save the worksheet. Its unsaved-change asterisk disappears.')],43,y,505,146,10.5)
    y=section(c,'Returning to the normal calculator',43,y+16)
    y=paragraph(c,'Save, then open FILE → SETUP → System and return to the DMCP menu. Use Load program to reload your normal DM32 .pg5. FILE → NEW begins an empty worksheet; replacing unsaved work requires confirmation.',43,y,505,10.5,15)
    assert y<780,('page 2',y);c.show_page()

    page(c,3,'The worksheet & editor','Six contextual softkeys; one visible grid.')
    screen(c,'02-formula-entry',43,168,243);screen(c,'05-scientific-functions',309,168,243)
    text(c,'02  Edit the selected cell.',43,331,9.5,color=MUTED)
    text(c,'03  Browse and insert functions.',309,331,9.5,color=MUTED)
    y=section(c,'Move, enter, inspect',43,372)
    y=pairs(c,[('8 / 2 / 4 / 6','Move up, down, left, and right in the worksheet.'),
               ('ENTER or 5','Edit the selected cell. In the editor the numeric keys enter digits.'),
               ('ENTER / EXIT','Accept an entry / discard its draft. EXIT is the ON/C key.'),
               ('ABC','Letter and symbol palette; 8/2 changes banks. ENTER returns.'),
               ('REF','Pick a cell in the grid; ENTER inserts its address. : and $ are available.'),
               ('FUNC','Choose a category and function. ENTER inserts NAME( or NAME().'),
               ('F4 / F5','Insert ( / ). SHIFT then F4 inserts a comma; SHIFT then F5 inserts a double quote.')],43,y,505,130,10.5)
    y=section(c,'Formula entry',43,y+15)
    y=paragraph(c,'FORM starts an entry with =. Digits and arithmetic keys enter values and operators. Use FUNC for scientific functions; printed scientific keypad legends do not execute worksheet functions. A leading apostrophe forces text, as in \'00123.',43,y,505,10.5,15)
    y=paragraph(c,'Example: =SQRT(3^2+4^2) gives 5. Angles use radians: =SIN(RADIANS(30)) is approximately 0.5. Commas separate arguments; double quotes enclose text.',43,y+8,505,10.5,15)
    assert y<780,('page 3',y);c.show_page()

    page(c,4,'Working reference','Ranges, retained work, and the limits of this edition.')
    x1,x2,col=43,309,243
    y=section(c,'Ranges & references',x1,177,col)
    y=paragraph(c,'Choose RANGE and move to extend a rectangle. COPY captures its contents. Move to a destination and choose RANGE → PASTE. FILLDN repeats the top row down the selection. CLEAR asks before removing content.',x1,y,col,10.5,15)
    y=paragraph(c,'Copied relative references adjust; $A$1 stays fixed. INSROW and DELROW are on the first >> page. Edit the formula cell of a multi-cell result, not its calculated children.',x1,y+12,col,10.5,15)
    y=section(c,'Display & history',x1,y+24,col)
    y=paragraph(c,'FORMAT cycles General, Fixed2, and Scientific. In RANGE it changes populated cells throughout the selection. Display format leaves stored precision intact.',x1,y,col,10.5,15)
    y=paragraph(c,'Use >> → >> for UNDO / REDO. Up to eight steps are held in memory; large sheets may retain fewer. History and clipboard are not saved to disk.',x1,y+12,col,10.5,15)
    y=section(c,'Function groups',x1,y+24,col)
    y=paragraph(c,'Math; Scientific; Statistics; Logic; Text; Date & Time; Lookup & Reference; Information. FUNCTIONS.txt lists all 107 names, arguments, and hints. Compatibility aliases are included in that count.',x1,y,col,10.5,15)
    y2=section(c,'Save & power',x2,177,col)
    y2=paragraph(c,'FILE → SAVE stores committed work under /SHEETS47. Back up that entire directory. An asterisk marks unsaved changes. On startup the latest usable save opens; an earlier usable generation can be recovered when needed.',x2,y2,col,10.5,15)
    y2=paragraph(c,'SHIFT then EXIT requests power-off and attempts to save committed changes. Accept an edit and SAVE before reset or changing applications. An unaccepted draft is not saved.',x2,y2+12,col,10.5,15)
    y2=paragraph(c,'FILE → SETUP, or SHIFT then 0, opens settings and USB access. Saved generations accumulate. Check free space; if saving fails, retain the worksheet in memory and retry.',x2,y2+12,col,10.5,15)
    y2=section(c,'Version 0.1.0 limits',x2,y2+24,col)
    y2=paragraph(c,'A1:Z256; 256 populated/calculated cells. 143 printable ASCII characters per entry. IEEE 754 binary64; up to 17 significant input digits. Six-digit scientific or two-decimal display.',x2,y2,col,10.5,15)
    y2=paragraph(c,'One current worksheet. CSV, Excel/ODS, named workbooks, charts, and whole-row/column references are not provided. Dates are serial numbers; times are day fractions. Stored letter case is preserved.',x2,y2+12,col,10.5,15)
    assert max(y,y2)<746,('page 4',y,y2)
    rule(c,43,757,509,color=MUTED,weight=0.5)
    text(c,'Copyright © 2026 Eric James. MIT licensed; incorporated components retain their terms.',43,774,8.2,color=MUTED)
    c.show_page();s.finish()

def main():
    MEDIA.mkdir(parents=True,exist_ok=True)
    out=capture();cover();workflow();guide(MEDIA/'Sheets47-Operating-Guide.pdf')
    print('Captured six real application views; retained logs in',out.relative_to(ROOT))
    print('Rendered cover, workflow plate, and four-page operating guide.')

if __name__=='__main__':main()
