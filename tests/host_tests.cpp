// Original Sheets47 code, MIT license. Real Spreader + commands/storage/renderer.
#include "app/application.hpp"
#include "ui/renderer.hpp"
#include "platform/host/files.hpp"
#include "engine/number_format.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <new>
#include <sstream>
#include <execinfo.h>
#include <exception>

// Deterministic failure injection for C++ allocations (not libc malloc).
static long fail_after=-1;
static bool fail_once=false,allocation_failed=false;
static long c_fail_after=-1;
static size_t live_bytes=0,peak_bytes=0,allocation_calls=0;
struct alignas(std::max_align_t) Allocation {size_t size;};
extern "C" void* __real_malloc(size_t);
extern "C" void* __real_realloc(void*,size_t);
extern "C" void* __wrap_malloc(size_t n){if(c_fail_after==0){errno=ENOMEM;return nullptr;}if(c_fail_after>0)--c_fail_after;return __real_malloc(n);}
extern "C" void* __wrap_realloc(void* p,size_t n){if(c_fail_after==0){errno=ENOMEM;return nullptr;}if(c_fail_after>0)--c_fail_after;return __real_realloc(p,n);}
void* operator new(std::size_t n){
    if(fail_after==0){allocation_failed=true;if(fail_once)fail_after=-1;throw std::bad_alloc();}
    if(fail_after>0)--fail_after;
    auto* p=static_cast<Allocation*>(std::malloc(sizeof(Allocation)+std::max(n,size_t(1))));
    if(!p)throw std::bad_alloc();
    p->size=n;live_bytes+=n;peak_bytes=std::max(peak_bytes,live_bytes);++allocation_calls;return p+1;
}
void operator delete(void* p) noexcept {if(p){auto* h=static_cast<Allocation*>(p)-1;live_bytes-=h->size;std::free(h);}}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete[](void* p) noexcept {::operator delete(p);}
void operator delete(void* p,std::size_t) noexcept {::operator delete(p);}
void operator delete[](void* p,std::size_t) noexcept {::operator delete(p);}

using namespace sheets47;
static unsigned checks=0;
static std::string output(const char* name){auto* folder=std::getenv("SHEETS47_TEST_OUTPUT");return std::string(folder?folder:"build/host")+"/"+name;}
static std::string compact(std::string text){text.erase(std::remove(text.begin(),text.end(),' '),text.end());return text;}
static void require(bool ok,const char* message){++checks;if(!ok){std::cerr<<"FAIL: "<<message<<'\n';std::exit(1);}}
struct MemoryFiles final:FilePort {
    std::map<std::string,std::vector<uint8_t>> data;
    long fail_write_after=-1;
    bool partial=false,unavailable=false,read_only=false;
    bool stop_faults_on_write=false;
    std::string read_error_name,read_error;
    unsigned writes=0,full_reads=0;
    bool prepare() override{return !unavailable&&!read_only;}
    const char* error() const override{return read_error.empty()?nullptr:read_error.c_str();}
    ReadResult read(const std::string& name,std::vector<uint8_t>& out,size_t max) override{
        read_error.clear();
        if(name==read_error_name){read_error="File open failed (code 1); worksheet retained";return ReadResult::Error;}
        if(unavailable)return ReadResult::Error; // Like a disk that is not ready.
        auto it=data.find(name);if(it==data.end())return ReadResult::Missing;
        if(it->second.size()>max)return ReadResult::Invalid;
        if(max>64&&name[0]=='B')++full_reads;
        out=it->second;return ReadResult::Ok;
    }
    bool write(const std::string& name,const std::vector<uint8_t>& in,bool exclusive) override{
        if(stop_faults_on_write)fail_after=-1;
        ++writes;if(exclusive&&data.count(name))return false;
        if(fail_write_after==0){if(partial)data[name]=std::vector<uint8_t>(in.begin(),in.begin()+in.size()/2);return false;}
        if(fail_write_after>0)--fail_write_after;
        data[name]=in;return true;
    }
};
struct RecordingDisplay final:DisplayPort {
    unsigned rows=0,flushes=0;
    void row(unsigned,const uint8_t*) override{++rows;}
    void refresh(unsigned,unsigned) override{++flushes;}
};
static void picture(Renderer& renderer,const std::string& path){
    std::ofstream out(path,std::ios::binary);out<<"P4\n400 240\n";
    out.write(reinterpret_cast<const char*>(renderer.canvas.pixels.data()),renderer.canvas.pixels.size());
    require(bool(out),"write host screenshot");
}
static void formulas(){
    Workbook w;require(w.demo(),"load demo");require(w.display({5,3})=="18.50","demo SUM");
    require(w.set({1,1},"5"),"edit quantity");require(w.display({1,3})=="12.50","dependent multiplication");
    require(w.display({5,3})=="23.50","dependent sum");
    require(w.set({8,0},"=IF(B2>3,ROUND(9.125,2),0)"),"IF/ROUND");
    require(w.display({8,0})=="9.13","nested formula result");
    const std::pair<const char*,const char*> functions[]={{"=AVERAGE(1,2,3)","2"},{"=MIN(1,2)","1"},{"=MAX(1,2)","2"},{"=COUNT(1,2)","2"},{"=ROUNDUP(1.21,1)","1.3"},{"=ROUNDDOWN(1.29,1)","1.2"}};
    for(auto [formula,expected]:functions){require(w.set({8,0},formula),"offered function accepted");require(w.display({8,0})==expected,"offered function calculates");}
    require(w.set({8,0},"=SQRT(81)+ABS(-9)")&&w.display({8,0})=="18","scientific additions use Spreader");
    require(w.set({9,0},"=1/0"),"error-valued formula retained");require(w.display({9,0})=="#DIV/0!","division error visible");
    require(w.set({9,1},"=SUM("),"invalid syntax remains editable");require(w.display({9,1})[0]=='#',"syntax error visible");
    require(!w.set({9,1},"=UNKNOWN(1)"),"unknown function rejected");
    require(!w.set({9,1},"=SUM(A:A)"),"unbounded column range rejected");
    require(!w.set({9,1},"=SUM(1:2)"),"unbounded row range rejected");
    require(!w.set({9,1},"=A257"),"reference bound enforced");
    require(!w.set({9,1},std::string(144,'A')),"input length enforced");
    require(w.set({10,0},"'00123"),"text literal");require(w.display({10,0})=="00123","numeric-looking text preserved");
    require(w.set({10,1},"=C11")&&w.set({10,2},"=B11"),"create circular dependency");
    require(w.display({10,1})[0]=='#',"cycle returns an error");
    std::puts("PASS formulas, dependency updates, cycles, errors, input limits");
}
static void function_catalog(){
    struct Example { const char* name; const char* formula; const char* expected; };
    static const Example examples[]={
        {"ABS","=ABS(-9)","9"},
        {"SQRT","=SQRT(81)","9"},
        {"POWER","=POWER(2,10)","1024"},
        {"INT","=INT(-1.2)","-2"},
        {"TRUNC","=TRUNC(-1.29,1)","-1.2"},
        {"MOD","=MOD(-3,2)","1"},
        {"SIGN","=SIGN(-7)","-1"},
        {"ROUND","=ROUND(9.125,2)","9.13"},
        {"ROUNDUP","=ROUNDUP(-1.21,1)","-1.3"},
        {"ROUNDDOWN","=ROUNDDOWN(-1.29,1)","-1.2"},
        {"MROUND","=MROUND(13,5)","15"},
        {"CEIL","=CEIL(13,5)","15"},
        {"FLOOR","=FLOOR(13,5)","10"},
        {"FACT","=FACT(5.9)","120"},
        {"PI","=PI()","3.141592653589793"},
        {"EXP","=EXP(1)","2.718281828459045"},
        {"LN","=LN(EXP(2))","2"},
        {"LOG","=LOG(8,2)","3"},
        {"LOG10","=LOG10(1000)","3"},
        {"SIN","=SIN(RADIANS(30))","0.5"},
        {"COS","=COS(PI())","-1"},
        {"TAN","=TAN(PI()/4)","1"},
        {"ASIN","=DEGREES(ASIN(0.5))","30"},
        {"ACOS","=ACOS(1)","0"},
        {"ATAN","=DEGREES(ATAN(1))","45"},
        {"ATAN2","=DEGREES(ATAN2(-1,1))","135"},
        {"SINH","=SINH(1)","1.1752011936438014"},
        {"COSH","=COSH(1)","1.5430806348152437"},
        {"TANH","=TANH(1)","0.7615941559557649"},
        {"ASINH","=ASINH(1)","0.881373587019543"},
        {"ACOSH","=ACOSH(2)","1.3169578969248166"},
        {"ATANH","=ATANH(0.5)","0.5493061443340548"},
        {"DEGREES","=DEGREES(PI())","180"},
        {"RADIANS","=RADIANS(180)","3.141592653589793"},
        {"SUM","=SUM(A1:A3)","6"},
        {"SUMIF","=SUMIF(A1:A3,\">1\",B1:B3)","50"},
        {"AVERAGE","=AVERAGE(A1:A3)","2"},
        {"AVERAGEA","=AVERAGEA(1,TRUE,0)","0.6666666666666666"},
        {"AVERAGEIF","=AVERAGEIF(A1:A3,\">1\",B1:B3)","25"},
        {"MIN","=MIN(A1:A3)","1"},
        {"MINA","=MINA(2,FALSE)","0"},
        {"MAX","=MAX(A1:A3)","3"},
        {"MAXA","=MAXA(0,TRUE)","1"},
        {"COUNT","=COUNT(A1:A3)","3"},
        {"COUNTA","=COUNTA(A1:A3,\"text\")","4"},
        {"STDEV.S","=STDEV.S(A1:A3)","1"},
        {"STDEV.P","=STDEV.P(A1:A3)","0.816496580927726"},
        {"STDEV","=STDEV(A1:A3)","1"},
        {"STDEVP","=STDEVP(A1:A3)","0.816496580927726"},
        {"STDEVA","=STDEVA(1,2,3)","1"},
        {"STDEVPA","=STDEVPA(1,2,3)","0.816496580927726"},
        {"IF","=IF(2>1,7,9)","7"},
        {"AND","=AND(TRUE,1)","TRUE"},
        {"OR","=OR(FALSE,TRUE)","TRUE"},
        {"NOT","=NOT(FALSE)","TRUE"},
        {"XOR","=XOR(TRUE,FALSE)","TRUE"},
        {"SWITCH","=SWITCH(2,1,\"one\",2,\"two\",\"other\")","two"},
        {"CONCAT","=CONCAT(\"a\",A1:A3)","a123"},
        {"CONCATENATE","=CONCATENATE(\"a\",\"b\")","ab"},
        {"LEFT","=LEFT(\"abcd\",2)","ab"},
        {"RIGHT","=RIGHT(\"abcd\",2)","cd"},
        {"MID","=MID(\"abcd\",2,2)","bc"},
        {"LEN","=LEN(\"abcd\")","4"},
        {"FIND","=FIND(\"b\",\"abcd\")","2"},
        {"REPLACE","=REPLACE(\"abcd\",2,2,\"Z\")","aZd"},
        {"SUBSTITUTE","=SUBSTITUTE(\"aba\",\"a\",\"x\")","xbx"},
        {"TRIM","=TRIM(\" a   b \")","a b"},
        {"UPPER","=UPPER(\"abc\")","ABC"},
        {"LOWER","=LOWER(\"ABC\")","abc"},
        {"DATE","=DATE(2024,1,1)","45292"},
        {"DATEDIF","=DATEDIF(DATE(2024,1,1),DATE(2024,2,1),\"D\")","31"},
        {"DAYS","=DAYS(DATE(2024,2,1),DATE(2024,1,1))","31"},
        {"EDATE","=EDATE(DATE(2024,1,1),1)","45323"},
        {"EOMONTH","=EOMONTH(DATE(2024,1,1),1)","45351"},
        {"DAY","=DAY(DATE(2024,2,29))","29"},
        {"MONTH","=MONTH(DATE(2024,2,29))","2"},
        {"YEAR","=YEAR(DATE(2024,2,29))","2024"},
        {"WEEKDAY","=WEEKDAY(DATE(2024,1,1),2)","1"},
        {"WEEKNUM","=WEEKNUM(DATE(2024,1,1),2)","1"},
        {"ISOWEEKNUM","=ISOWEEKNUM(DATE(2024,1,1))","1"},
        {"TIME","=TIME(12,0,0)","0.5"},
        {"HOUR","=HOUR(TIME(12,34,56))","12"},
        {"MINUTE","=MINUTE(TIME(12,34,56))","34"},
        {"SECOND","=SECOND(TIME(12,34,56))","56"},
        {"TODAY","=YEAR(TODAY())>=2020","TRUE"},
        {"NOW","=NOW()>=TODAY()","TRUE"},
        {"VLOOKUP","=VLOOKUP(2,A1:B3,2,FALSE)","20"},
        {"HLOOKUP","=HLOOKUP(10,A1:B3,2,FALSE)","20"},
        {"INDEX","=INDEX(A1:B3,2,2)","20"},
        {"MATCH","=MATCH(2,A1:A3,0)","2"},
        {"CHOOSE","=CHOOSE(2,\"a\",\"b\")","b"},
        {"ADDRESS","=ADDRESS(2,2)","$B$2"},
        {"ROW","=ROW(A3)","3"},
        {"COLUMN","=COLUMN(B1)","2"},
        {"INDIRECT","=INDIRECT(\"B2\")","20"},
        {"TRANSPOSE","=TRANSPOSE(A1:A3)","1"},
        {"ISBLANK","=ISBLANK(Y255)","TRUE"},
        {"ISNUMBER","=ISNUMBER(1)","TRUE"},
        {"ISTEXT","=ISTEXT(\"abc\")","TRUE"},
        {"ISNONTEXT","=ISNONTEXT(1)","TRUE"},
        {"ISLOGICAL","=ISLOGICAL(TRUE)","TRUE"},
        {"ISERROR","=ISERROR(1/0)","TRUE"},
        {"ISERR","=ISERR(1/0)","TRUE"},
        {"ISNA","=ISNA(MATCH(9,A1:A3,0))","TRUE"},
        {"ISEVEN","=ISEVEN(4)","TRUE"},
        {"ISODD","=ISODD(3)","TRUE"},
        {"ERROR.TYPE","=ERROR.TYPE(1/0)","2"},
    };
    require(std::size(examples)==FunctionCount,"every catalog function has an independent example");
    Workbook w;require(w.replace({{{0,0},Format::General,"1"},{{1,0},Format::General,"2"},{{2,0},Format::General,"3"},
        {{0,1},Format::General,"10"},{{1,1},Format::General,"20"},{{2,1},Format::General,"30"}}),"function example fixture");
    bool all_examples=true;
    for(const auto& example:examples){
        require(find_function(example.name)!=nullptr,"example belongs to exposed catalog");
        bool accepted=w.set({9,4},example.formula);
        std::string actual=w.display({9,4});
        char* end=nullptr;double expected=std::strtod(example.expected,&end);
        bool numeric=end!=example.expected && *end==0;
        char* actual_end=nullptr;double value=std::strtod(actual.c_str(),&actual_end);
        bool matches=numeric?(actual_end!=actual.c_str() && *actual_end==0 && std::isfinite(value) &&
            std::fabs(value-expected)<=1e-12*std::max(1.,std::fabs(expected))):actual==example.expected;
        if(!accepted||!matches)std::cerr<<"Function "<<example.name<<" got "<<actual<<" expected "<<example.expected<<" error "<<w.error()<<'\n';
        all_examples=all_examples&&accepted&&matches;
    }
    require(all_examples,"all catalog examples calculate expected values");
    bool unique_names=true;
    for(unsigned i=0;i<FunctionCount;++i)for(unsigned j=0;j<i;++j)
        unique_names=unique_names&&std::string_view(Functions[i].name)!=Functions[j].name;
    require(unique_names,"catalog function names are unique");
    const std::pair<const char*,const char*> edges[]={
        {"=SQRT(-1)","#NUM!"},{"=LN(0)","#NUM!"},{"=LOG(-1)","#NUM!"},{"=LOG(8,1)","#DIV/0!"},
        {"=POWER(0,-1)","#DIV/0!"},{"=POWER(-2,0.5)","#NUM!"},{"=ATAN2(0,0)","#DIV/0!"},
        {"=ASIN(2)","#NUM!"},{"=ACOS(-2)","#NUM!"},{"=ACOSH(0)","#NUM!"},{"=ATANH(1)","#NUM!"},
        {"=EXP(1000)","#NUM!"},{"=FACT(-1)","#NUM!"},{"=FACT(171)","#NUM!"},{"=FACT(0)","1"},
        {"=TRUNC(-12.8)","-12"},{"=TRUNC(1234,-2)","1200"},{"=TRUNC(1234,-999)","0"},
        {"=TRUNC(1.25,999)","1.25"},{"=LOG(100)","2"},{"=SQRT(1/0)","#DIV/0!"},
        {"=ABS(\"bad\")","#VALUE!"},{"=IF(FALSE,SQRT(-1),7)","7"},
        {"=SUMIF(A1:A3,\">9\")","0"},{"=MATCH(9,A1:A3,0)","#N/A"},
        {"=LEFT(\"abc\",-1)","#VALUE!"},{"=ISERR(MATCH(9,A1:A3,0))","FALSE"},{"=ISNA(#N/A)","TRUE"},
        {"=INDIRECT(\"AA1\")","#REF!"},{"=INDIRECT(\"A257\")","#REF!"},
        {"=sqrt(81)+log10(100)","11"},{"=STDEV.S(A1:A3)+ERROR.TYPE(1/0)","3"},
        {"=SUM($A$1:A$3)","6"}
    };
    for(auto [formula,expected]:edges){
        bool ok=w.set({9,4},formula);auto actual=w.display({9,4});
        if(!ok||actual!=expected)std::cerr<<formula<<" got "<<actual<<" expected "<<expected<<'\n';
        require(ok&&actual==expected,"function domain, optional arguments and errors");
    }
    for(auto formula:{"=PI(1)","=SQRT()","=LOG(1,2,3)"})
        require(w.set({9,4},formula)&&w.display({9,4}).starts_with('#'),"wrong argument count is a visible formula error");
    auto before=w.records();auto revision=w.revision();
    require(!w.set({9,4},"=NOTAFUNCTION(1)")&&w.records()==before&&w.revision()==revision,"unknown function rejection is atomic");
    require(w.set({9,4},"=SQRT(A1)+SUMIF(A1:A3,\">1\")"),"mixed scientific/upstream formula");
    require(w.set({0,0},"16")&&w.display({9,4})=="25","scientific and conditional dependencies recalculate");
    require(w.copy({{9,4},{9,4}},{10,4}),"copy new function formula");
    require(compact(w.input({10,4}))=="=SQRT(A2)+SUMIF(A2:A4,\">1\")","Spreader rewrites new function references");
    require(w.insert_row(0)&&w.erase_row(0)&&w.undo()&&w.redo(),"new functions participate in structural history");
    std::puts("PASS all 107 catalog examples, scientific domains, optional arguments, errors and dependencies");
}
static void edits(){
    Workbook w;require(w.demo(),"edit fixture");require(w.copy({{1,3},{1,3}},{2,3}),"copy formula");
    require(compact(w.input({2,3}))=="=B3*C3","relative copy references");
    require(w.set({1,3},"=B2*$C$2"),"absolute reference");require(w.copy({{1,3},{1,3}},{2,3}),"copy mixed formula");
    require(compact(w.input({2,3}))=="=B3*$C$2","absolute reference preserved");
    require(w.insert_row(1),"insert row");require(compact(w.input({2,3}))=="=B3*$C$3","insert rewrites references");
    require(w.erase_row(1),"delete inserted row");require(compact(w.input({1,3}))=="=B2*$C$2","delete reverses reference shift");
    Workbook refs;require(refs.set({0,0},"5")&&refs.set({1,1},"=A1"),"reference fixture");
    require(refs.erase_row(0),"delete referenced row");require(refs.display({0,1})=="#REF!","deleted reference error");
    require(refs.set({0,2},"7"),"edit after generated REF error");
    require(refs.input({0,1}).find("#REF!")!=std::string::npos,"REF error preserved across rebuild");
    Workbook copy;require(copy.demo(),"clipboard fixture");auto captured=copy.records();
    require(copy.set({1,1},"100"),"change source after copy");
    require(copy.paste(captured,{{1,1},{3,3}},{10,1}),"paste captured block");
    require(copy.display({10,3})=="7.50","clipboard uses captured inputs and shifted formulas");
    require(!copy.copy({{1,1},{3,3}},{255,25}),"reject out-of-bounds paste");
    Workbook filled;require(filled.demo(),"fill fixture");require(filled.fill_down({{1,3},{3,3}}),"fill down");
    require(compact(filled.input({3,3}))=="=B4*C4","fill down references");
    std::puts("PASS copy/paste snapshots, absolute/relative references, row edits, fill");
}
static void capacity(){
    std::vector<Record> data;
    for(unsigned i=0;i<MaxCells;++i)data.push_back({{uint16_t(i/16),uint8_t(i%16)},Format::General,std::to_string(i+1)});
    Workbook dense;require(dense.replace(data),"256 clustered cells");
    require(dense.display({15,15})=="256","clustered cell result");auto generation=dense.generation();
    require(!dense.set({255,25},"extra")&&dense.generation()==generation,"257th populated cell rejected atomically");
    for(unsigned i=0;i<MaxCells;++i)data[i].cell={uint16_t(i),uint8_t(i%26)};
    Workbook sparse;require(sparse.replace(data),"256 scattered cells");
    require(sparse.display({255,uint8_t(255%26)})=="256","scattered cell result");
    data.clear();
    for(unsigned i=0;i<128;++i)data.push_back({{uint16_t(i),0},Format::General,i?"=A"+std::to_string(i)+"+1":"1"});
    Workbook chain;require(chain.replace(data),"128-cell forward dependency chain");require(chain.display({127,0})=="128","forward chain result");
    for(unsigned i=0;i<128;++i)data[i].input=i==127?"1":"=A"+std::to_string(i+2)+"+1";
    require(chain.replace(data),"128-cell reverse dependency chain");require(chain.display({0,0})=="128","reverse chain result");
    Workbook scalar;require(scalar.set({0,0},"=B1:B3"),"bounded range output supported");
    require(scalar.set({0,0},"=81^0.5")&&scalar.display({0,0})=="9","power expression");
    require(scalar.set({1,0},"=A256"),"last-row reference fixture");auto before=scalar.generation();
    require(!scalar.insert_row(0)&&scalar.generation()==before,"reference shifted beyond application bounds rejected");
    std::puts("PASS populated-cell cap, clustered/scattered cells, forward/reverse chains, array and structural bounds");
}
static void history(){
    Workbook w;require(!w.undo()&&!w.redo(),"empty history reports unavailable");
    require(w.demo()&&w.undo_count()==0,"demo starts a new document history");
    auto initial=w.revision();
    require(w.set({1,1},"5")&&w.undo_count()==1,"edit records prior state");auto edited=w.revision();
    require(w.undo()&&w.display({5,3})=="18.50"&&w.revision()==initial,"undo restores values and exact revision");
    require(w.redo()&&w.display({5,3})=="23.50"&&w.revision()==edited,"redo restores calculation and exact revision");
    require(w.set_format({{1,1},{1,1}},Format::Scientific),"format history fixture");
    require(w.undo()&&w.format({1,1})==Format::General,"format undo");
    require(w.redo()&&w.format({1,1})==Format::Scientific,"format redo");
    require(w.insert_row(1),"structural history fixture");
    require(compact(w.input({2,3}))=="=B3*C3","inserted formula references");
    require(w.undo()&&compact(w.input({1,3}))=="=B2*C2"&&w.display({5,3})=="23.50","undo restores structural sources and calculations");
    require(w.redo()&&compact(w.input({2,3}))=="=B3*C3","redo structural edit");
    require(w.erase_row(1)&&w.undo()&&w.redo(),"row deletion participates in history");
    require(w.demo(),"reset fixture before range history");
    auto captured=w.records();require(w.paste(captured,{{1,1},{3,3}},{10,1}),"range paste history fixture");
    require(w.undo()&&w.input({10,3}).empty(),"paste undo removes complete pasted block");
    require(w.redo()&&w.display({10,3})=="7.50","paste redo restores formulas and formats");
    require(w.fill_down({{1,3},{3,3}})&&w.undo()&&w.redo(),"fill is one reversible edit");
    require(w.clear({{1,0},{3,3}}),"clear history fixture");
    require(w.undo()&&w.display({1,3})=="7.50","clear undo restores records");
    auto revision=w.revision();auto before=w.records();auto undo=w.undo_count(),redo=w.redo_count();
    require(!w.set({0,0},"=UNKNOWN()")&&w.revision()==revision&&w.records()==before,"rejected edit preserves state and revision");
    require(w.undo_count()==undo&&w.redo_count()==redo,"rejected edit preserves both history directions");
    require(w.set({0,0},w.input({0,0}))&&w.revision()==revision&&w.redo_count()==redo,"same input preserves redo branch");
    require(w.clear({{250,25},{255,25}})&&w.revision()==revision,"empty clear creates no history entry");
    require(w.set_format({{0,0},{0,0}},w.format({0,0}))&&w.revision()==revision,"unchanged format is a no-op");
    require(w.set({0,0},"branch")&&w.redo_count()==0&&w.revision()>edited,"new edit replaces redo branch with a unique revision");
    require(w.replace({})&&w.undo_count()==0&&w.redo_count()==0,"document replacement resets history");
    for(unsigned i=1;i<=20;++i)require(w.set({0,0},std::to_string(i)),"bounded history edit");
    require(w.undo_count()==Workbook::HistorySteps,"history obeys step cap");
    for(unsigned i=0;i<Workbook::HistorySteps;++i)require(w.undo(),"retained small edit can undo");
    require(w.display({0,0})=="12"&&!w.undo(),"oldest edits evicted at depth bound");
    for(unsigned i=0;i<Workbook::HistorySteps;++i)require(w.redo(),"retained small edit can redo");
    require(w.display({0,0})=="20"&&!w.redo(),"redo reaches newest state");
    revision=w.revision();w.clear_history();
    require(w.undo_count()==0&&w.redo_count()==0&&w.history_bytes()==0&&w.revision()==revision,"clearing RAM history does not modify document");

    std::vector<Record> small,large;
    for(unsigned i=0;i<MaxCells;++i)large.push_back({{uint16_t(i/16),uint8_t(i%16)},Format::General,std::string(MaxInput-1,'A')});
    small.assign(large.begin(),large.begin()+64);require(w.replace(small),"history byte-cap fixture");
    for(unsigned i=0;i<12;++i){
        require(w.set_format({{0,0},{0,0}},i%2?Format::Fixed2:Format::Scientific),"medium state history fixture");
        require(w.history_bytes()<=Workbook::HistoryBudget,"history respects byte cap before bulk edit");
    }
    require(w.paste(large,{{0,0},{15,15}},{0,0}),"larger bulk change commits as one edit");
    require(w.undo()&&w.records().size()==64,"undo evicts distant history to retain a larger redo snapshot");
    require(w.history_bytes()<=Workbook::HistoryBudget,"shared undo/redo source budget holds after swap");
    require(w.redo()&&w.records().size()==256,"large bulk redo remains available");
    for(unsigned i=0;i<12;++i){
        require(w.set({0,0},std::string(MaxInput,char('B'+i))),"large state edit");
        require(w.history_bytes()<=Workbook::HistoryBudget,"large state history stays within byte cap");
    }
    require(w.undo()&&w.redo(),"large states remain reversible within byte budget");
    std::puts("PASS shared edit history, revisions, no-ops, branching, range/structural edits, depth and byte limits");
}
static void history_allocation_failures(){
    for(bool c_fault:{false,true})for(unsigned operation=0;operation<3;++operation){
        unsigned failures=0;bool succeeded=false;
        for(long n=0;n<1000;++n){
            Workbook w;require(w.demo()&&w.set({1,1},"5")&&w.set({1,1},"7")&&w.undo(),"history allocation fixture");
            auto revision=w.revision();auto generation=w.generation();auto undo=w.undo_count(),redo=w.redo_count();auto bytes=w.history_bytes();
            std::string input="9";
            if(c_fault)c_fail_after=n;else fail_after=n;
            bool ok=operation==0?w.set({1,1},input):operation==1?w.undo():w.redo();
            fail_after=c_fail_after=-1;
            if(ok){succeeded=true;break;}
            ++failures;
            require(w.revision()==revision&&w.generation()==generation&&w.display({5,3})=="23.50","failed edit/undo/redo preserves current state");
            require(w.undo_count()==undo&&w.redo_count()==redo&&w.history_bytes()==bytes,"failure preserves history and its memory budget");
            require(w.redo()&&w.display({5,3})=="28.50"&&w.undo(),"history usable after allocation failure");
        }
        require(succeeded&&failures>5,"history allocation sweep reaches success");
        std::printf("PASS %s allocation failure at %u points for history operation %u\n",c_fault?"C":"C++",failures,operation);
    }
}
static unsigned allocation_failures(){
    unsigned failures=0;bool succeeded=false;
    for(long n=0;n<2000;++n){
        Workbook w;require(w.demo(),"allocation fixture");
        auto before=w.generation();std::string formula="=SUM(B2:B4)";
        fail_after=n;bool ok=w.set({8,1},formula);fail_after=-1;
        if(ok){succeeded=true;break;}
        ++failures;require(w.generation()==before,"allocation failure does not commit");
        require(w.display({5,3})=="18.50","allocation failure preserves calculations");
        require(w.input({8,1}).empty(),"failed cell edit absent");
        require(w.set({8,2},"8"),"worksheet usable after failed edit");
    }
    require(succeeded&&failures>5,"allocation failure sweep reached success");
    std::printf("PASS allocation failure at %u successive C++ allocation points\n",failures);return failures;
}
static unsigned c_allocation_failures(){
    unsigned failures=0;bool succeeded=false;
    for(long n=0;n<2000;++n){
        Workbook w;require(w.demo(),"C allocation fixture");std::string formula="=SUM(B2:B4)";auto before=w.generation();
        c_fail_after=n;bool ok=w.set({8,1},formula);c_fail_after=-1;
        if(ok){succeeded=true;break;}
        ++failures;require(w.generation()==before,"C allocation failure does not commit");
        require(w.display({5,3})=="18.50","C allocation failure preserves values");
        require(w.set({8,2},"8"),"workbook usable after C allocation failure");
    }
    require(succeeded&&failures>5,"C allocation failure sweep reached success");
    std::printf("PASS allocation failure at %u successive project malloc/realloc points\n",failures);return failures;
}
static void storage(){
    MemoryFiles files;Storage store(files);Workbook w;ViewState view;require(w.demo(),"storage fixture");
    view.active={1,3};require(store.save(w,view),"initial save");
    auto first=files.data;require(w.set({1,1},"7"),"save edit");require(store.save(w,view),"second generation");
    require(files.data.count("B0000001.S47")&&files.data.count("B0000002.S47"),"old generations retained");
    Workbook restored;ViewState restored_view;Storage reader(files);
    require(reader.load(restored,restored_view)==LoadResult::Loaded,"load saved workbook");
    require(restored.display({1,3})=="17.50"&&restored_view.active==view.active,"formulas, formats and viewport restored");
    files.data["B0000002.S47"][25]^=1;
    require(reader.load(restored,restored_view)==LoadResult::Loaded,"corrupt latest generation falls back");
    require(restored.display({1,3})=="7.50","fallback uses older valid workbook");
    files.fail_write_after=1;files.partial=true;
    require(!reader.save(w,view),"failed save after fallback reports failure");files.fail_write_after=-1;
    require(reader.load(restored,restored_view)==LoadResult::Loaded&&restored.display({1,3})=="7.50","failed save preserves the actually valid fallback head");
    for(long point=0;point<2;++point){
        files.data=first;files.fail_write_after=point;files.partial=true;Storage broken(files);
        require(!broken.save(w,view),"partial write fails Save");files.fail_write_after=-1;
        Storage recover(files);require(recover.load(restored,restored_view)==LoadResult::Loaded,"old save survives failed write");
        require(restored.display({1,3})=="7.50","failed save leaves prior generation");
    }
    MemoryFiles unavailable;unavailable.unavailable=true;Storage bad(unavailable);auto before=w.generation();
    require(bad.load(w,view)==LoadResult::Failed&&w.generation()==before,"failed load leaves workbook unchanged");
    require(!bad.save(w,view),"unavailable/full storage reports failure");
    std::puts("PASS save/load, CRC fallback, partial data/header writes, unavailable storage");
}
static void application(){
    MemoryFiles files;Storage store(files);Application app(store);Renderer renderer;RecordingDisplay display;
    require(app.start(),"empty startup");renderer.draw(app);require(renderer.present(display)==240,"initial full display");
    renderer.draw(app);require(renderer.present(display)==0,"unchanged frame sends no rows");
    require(app.handle({Key::Down}),"navigate");renderer.draw(app);auto changed=renderer.present(display);
    require(changed>0&&changed<240,"navigation changes only some display rows");
    app.handle({Key::F5});app.handle({Key::F4});require(app.workbook.display({5,3})=="18.50","demo through file menu");
    renderer.draw(app);picture(renderer,output("worksheet.pbm"));
    app.view.active={1,1};app.handle({Key::F1});app.handle({Key::Backspace});app.handle({Key::Digit,'5'});app.handle({Key::Enter});
    require(app.workbook.display({5,3})=="23.50","editor commit recalculates demo");
    app.handle({Key::F1});app.handle({Key::Backspace});app.handle({Key::Digit,'9'});app.handle({Key::Exit});
    require(app.workbook.input({1,1})=="5","cancel preserves stored content");
    app.view.active={1,3};app.handle({Key::F3});app.handle({Key::F2});app.handle({Key::Left});app.handle({Key::Left});app.handle({Key::Enter});
    app.handle({Key::Multiply});app.handle({Key::F2});app.handle({Key::Right});app.handle({Key::Enter});app.handle({Key::Enter});
    require(app.workbook.input({1,3})=="=B2*C2","reference picker edits original cell");
    app.handle({Key::F2});app.handle({Key::Down});renderer.draw(app);picture(renderer,output("range.pbm"));app.handle({Key::F6});
    require(app.save(),"application save");unsigned writes=files.writes;
    app.handle({Key::Down});require(app.suspend()&&files.writes==writes,"cursor-only sleep causes no storage writes");
    app.resumed();renderer.invalidate();renderer.draw(app);require(renderer.present(display)==240,"wake forces a full restore");
    app.handle({Key::F1});app.handle({Key::F1});require(app.mode==Mode::Alphabet,"on-screen letters reachable");app.handle({Key::F1});app.handle({Key::Enter});
    require(app.editor.back()=='A',"palette inserts letter and returns to editor");
    renderer.draw(app);picture(renderer,output("editor.pbm"));app.handle({Key::Exit});
    require(!app.dirty(),"draft cancellation leaves saved workbook clean");
    std::puts("PASS UI key flows, editing/ref picker, alphabet, partial redraw, suspend/resume model");
}
static void history_application(){
    MemoryFiles files;Storage storage(files);Application app(storage);require(app.start(),"history app startup");
    app.handle({Key::F5});app.handle({Key::F4});require(app.save(),"save baseline demo");
    auto saved=app.workbook.revision();unsigned writes=files.writes;
    app.view.active={1,1};app.handle({Key::F1});app.handle({Key::Backspace});app.handle({Key::Digit,'5'});app.handle({Key::Enter});
    require(app.dirty(),"cell edit makes workbook dirty");
    app.handle({Key::F6});app.handle({Key::F6});require(app.menu==Menu::History&&std::string(app.softkeys()[0])=="UNDO","history page reachable through More");
    Renderer renderer;renderer.draw(app);picture(renderer,output("history.pbm"));
    app.handle({Key::F1});require(!app.dirty()&&app.workbook.revision()==saved&&app.workbook.display({5,3})=="18.50","undo to saved revision clears dirty indicator");
    require(app.suspend()&&files.writes==writes,"undo to saved state needs no disk write on sleep");
    app.handle({Key::F2});require(app.dirty()&&app.workbook.display({5,3})=="23.50","redo restores unsaved edit");
    require(app.save(),"save after redo");saved=app.workbook.revision();writes=files.writes;
    app.handle({Key::F1});require(app.dirty(),"undo away from saved revision is unsaved");
    app.handle({Key::F2});require(!app.dirty()&&app.workbook.revision()==saved&&files.writes==writes,"redo to saved revision becomes clean without writing");
    app.handle({Key::F6});require(app.menu==Menu::More,"registered Back uses parent page");
    app.handle({Key::Exit});require(app.menu==Menu::Worksheet,"Exit returns to worksheet");
    require(app.workbook.undo()&&app.workbook.set({1,1},"8"),"branch from older revision");
    require(app.dirty()&&app.workbook.redo_count()==0,"branch cannot accidentally reuse saved revision");
    files.unavailable=true;auto undo=app.workbook.undo_count();
    require(!app.save()&&app.dirty()&&app.workbook.undo_count()==undo,"failed Save preserves saved marker and history");
    app.handle({Key::F5});app.handle({Key::F2});require(app.mode==Mode::Confirm,"Open confirms unsaved branch");app.handle({Key::F1});
    require(app.workbook.undo_count()==undo&&app.dirty(),"failed Open preserves history");
    files.unavailable=false;
    app.handle({Key::F5});app.handle({Key::F2});app.handle({Key::F1});
    require(!app.dirty()&&app.workbook.undo_count()==0&&app.workbook.redo_count()==0,"successful Open starts a clean document history");
    require(menu_page(Menu::History)->section==MenuSection::Onsheets,"history registered as onsheet functionality");
    std::puts("PASS saved revision identity, no-write undo/redo, menu parents, failed Save/Open and successful Open history reset");
}
static void function_menus(){
    MemoryFiles files;Storage storage(files);Application app(storage);Renderer renderer;RecordingDisplay display;
    require(app.start(),"function-menu startup");unsigned visited=0;
    app.handle({Key::F3});require(app.editor=="=","formula entry before function menu");
    for(unsigned category=0;category<FunctionCategoryCount;++category){
        app.handle({Key::F3});require(app.mode==Mode::Functions&&app.function_category<0,"FUNC opens categories");
        app.function_category_index=0;
        for(unsigned n=0;n<category;++n)app.handle({Key::Down});
        app.handle({Key::Enter});require(app.function_category==int(category),"ENTER opens chosen category");
        if(category==1){renderer.draw(app);picture(renderer,output("scientific-functions.pbm"));}
        auto count=function_count(FunctionCategory(category));
        app.handle({Key::Up});require(app.function_index==count-1,"function list wraps up");
        app.handle({Key::Down});require(app.function_index==0,"function list wraps down");
        for(unsigned n=0;n<count;++n){
            const auto& fn=category_function(FunctionCategory(category),n);
            require(app.function_index==n,"every categorized function is reachable");
            app.editor="=1+";app.edit_cursor=3;
            app.handle({Key::F1});
            auto text=std::string(fn.name)+(std::string_view(fn.signature).ends_with("()")?"()":"(");
            require(app.mode==Mode::Editor&&app.editor=="=1+"+text,"INSERT preserves draft and uses correct parentheses");
            require(std::string(app.status)==fn.signature,"inserted function shows its argument signature");
            app.handle({Key::F3}); // Categories again; ENTER restores the same selected category.
            app.handle({Key::Enter});
            for(unsigned move=0;move<n+1;++move)app.handle({Key::Down});
            ++visited;
        }
        app.handle({Key::F6});require(app.mode==Mode::Functions&&app.function_category<0,"BACK returns to parent category list");
        app.handle({Key::F6});require(app.mode==Mode::Editor,"BACK returns to unchanged editor");
    }
    require(visited==FunctionCount,"all catalog entries inserted through menus");
    app.handle({Key::F3});app.function_category_index=0;renderer.draw(app);picture(renderer,output("function-categories.pbm"));
    renderer.present(display);renderer.draw(app);require(renderer.present(display)==0,"function picker has no idle redraw");
    app.handle({Key::F6});app.editor="=SUM(1";app.edit_cursor=app.editor.size();
    app.handle({Key::Shift});require(std::string(app.softkeys()[3])==","&&std::string(app.softkeys()[4])=="\"","SHIFT exposes comma and quote");
    app.handle({Key::F4});app.handle({Key::Digit,'2'});app.handle({Key::F5});
    require(app.editor=="=SUM(1,2)","comma shortcut and parentheses build a complete formula");
    app.handle({Key::Enter});require(app.workbook.display({0,0})=="3","function edit commits");
    app.handle({Key::F3});app.editor=std::string(MaxInput,'1');app.edit_cursor=app.editor.size();
    app.handle({Key::F3});app.handle({Key::Enter});auto full=app.editor;
    app.handle({Key::Enter});require(app.mode==Mode::Functions&&app.editor==full,"full draft stays intact in picker");
    require(!app.prepare_setup(),"SETUP cannot discard a function draft");
    app.handle({Key::F6});app.handle({Key::F6});app.handle({Key::Exit});
    require(files.writes==0,"browsing/inserting/canceling function drafts does not write storage");
    std::puts("PASS categorized function menus, all insertions, hints, Back, input bounds and argument shortcuts");
}
static void function_spills(){
    Workbook w;require(w.replace({{{0,0},Format::General,"2"},{{1,0},Format::General,"3"}}),"spill fixture");
    require(w.set({0,2},"=TRANSPOSE($A$1:$A$2)")&&w.display({0,2})=="2"&&w.display({0,3})=="3","TRANSPOSE fills bounded output");
    auto revision=w.revision();
    require(!w.set({0,3},"7")&&!w.clear({{0,3},{0,3}})&&w.revision()==revision,"spill children cannot be overwritten or cleared independently");
    require(w.set({1,0},"8")&&w.display({0,3})=="8","spill dependency updates");
    require(w.copy({{0,2},{0,2}},{2,2})&&w.display({2,3})=="8","copy spill owner");
    require(w.records().size()==4&&w.input({2,3}).empty(),"spill results are not materialized as sources");
    require(w.insert_row(0)&&w.erase_row(0)&&w.display({2,3})=="8","row edits preserve spill ownership");
    require(w.undo()&&w.redo()&&w.display({2,3})=="8","spill history reconstructs results");
    MemoryFiles files;Storage storage(files);ViewState view;require(storage.save(w,view),"save spill workbook");
    Workbook restored;require(storage.load(restored,view)==LoadResult::Loaded&&restored.records()==w.records()&&restored.display({2,3})=="8","restore spill from formulas only");
    auto before=w.records();revision=w.revision();
    require(!w.set({5,25},"=TRANSPOSE(A1:A2)")&&w.records()==before&&w.revision()==revision,"out-of-grid spill rejected atomically");
    require(!w.set({5,4},"=A1:Z20")&&w.records()==before,"more than 256 output cells refused before allocation");
    require(w.set({4,4},"=TRANSPOSE(A1:A2)")&&w.set({4,4},"=TRANSPOSE(A1)"),"shrinking spill removes old output");
    require(w.display({4,5}).empty(),"obsolete spill cell cleared");
    require(w.clear({{0,2},{0,2}})&&w.display({0,3}).empty(),"clearing owner removes result cells");
    require(w.set({10,2},"occupied")&&w.set({10,1},"=TRANSPOSE(A1:A2)")&&w.display({10,1})=="#SPILL!"&&w.display({10,2})=="occupied","spill collision preserves occupied cells");
    std::puts("PASS bounded spills, ownership, recalculation, structural history, persistence and limits");
}
static void spill_transforms(){
    Workbook constants;require(constants.set({0,0},"=SUM(1,2)"),"reference-free formula fixture");
    require(constants.copy({{0,0},{0,0}},{1,0})&&constants.display({1,0})=="3","copy formulas without a reference table");
    require(constants.fill_down({{0,0},{3,0}})&&constants.display({3,0})=="3","fill formulas without a reference table");

    Workbook vertical;
    require(vertical.replace({{{0,0},Format::General,"2"},{{1,0},Format::General,"3"},
        {{2,0},Format::General,"4"},{{3,0},Format::General,"5"},
        {{7,2},Format::General,"=$A$1:$A$4"}}),"cross-tile vertical result fixture");
    require(vertical.fill_down({{7,2},{8,2}}),"fill across an existing vertical result");
    require(vertical.display({7,2})=="#SPILL!"&&vertical.display({8,2})=="2"&&vertical.display({11,2})=="5",
        "overlapping result owners report collision and regenerate their children");
    require(vertical.undo()&&vertical.display({8,2})=="3"&&vertical.redo()&&vertical.display({8,2})=="2",
        "overlapping fill participates in source-only history");
    require(vertical.copy({{8,2},{11,2}},{15,5})&&vertical.display({18,5})=="5","cross-tile result copy remains dynamic");
    require(vertical.records().size()==7,"copy/fill do not materialize calculated children");
    Workbook horizontal;
    require(horizontal.replace({{{0,0},Format::General,"2"},{{1,0},Format::General,"3"},{{2,0},Format::General,"4"},
        {{0,2},Format::General,"=TRANSPOSE($A$1:$A$3)"}}),"horizontal result fixture");
    require(horizontal.fill_down({{0,2},{2,3}})&&horizontal.display({2,4})=="4"&&horizontal.records().size()==6,
        "fill of horizontal results keeps formula owners and regenerated children");
    for(bool c_heap:{false,true})for(unsigned operation=0;operation<2;++operation){
        bool succeeded=false;unsigned failures=0;
        for(long n=0;n<500;++n){
            Workbook w;require(w.replace({{{0,0},Format::General,"2"},{{1,0},Format::General,"3"},
                {{0,2},Format::General,"=$A$1:$A$2"}}),"result transform allocation fixture");
            auto before=w.records();auto revision=w.revision();
            if(c_heap)c_fail_after=n;else fail_after=n;
            bool ok=operation?w.copy({{0,2},{1,2}},{8,4}):w.fill_down({{0,2},{1,2}});
            fail_after=c_fail_after=-1;
            if(ok){succeeded=true;break;}
            ++failures;
            require(w.records()==before&&w.revision()==revision&&w.display({1,2})=="3",
                "result transform allocation failure preserves the old engine and sources");
            require(w.set({10,10},"7"),"workbook survives failed result transform");
        }
        require(succeeded&&failures>0,"result transform failure sweep reaches success");
    }
    std::puts("PASS overlapping/cross-tile result transforms, source-only history and C++/C rollback");
}
static void clipboard_safety(){
    Workbook w;
    require(w.replace({{{0,0},Format::General,"2"},{{1,0},Format::General,"3"},
        {{0,2},Format::General,"=TRANSPOSE($A$1:$A$2)"},{{4,5},Format::General,"99"}}),"clipboard result fixture");
    auto before=w.records();auto revision=w.revision();
    require(!w.copy({{0,3},{0,3}},{4,5})&&w.records()==before&&w.revision()==revision,
        "copying only a calculated child cannot erase the destination");
    std::vector<Record> captured;
    require(w.capture({{0,0},{0,0}},captured),"capture previous clipboard");auto previous=captured;
    require(!w.capture({{0,3},{0,3}},captured)&&captured==previous,"failed partial-result capture preserves previous clipboard");
    require(!w.paste(captured,{{0,0},{0,0}},{0,3})&&w.records()==before,"paste cannot replace a calculated child without its owner");
    require(w.capture({{0,2},{0,3}},captured)&&captured.size()==1,"copying an owned result range retains its formula only");
    require(w.paste(captured,{{0,2},{0,3}},{2,2})&&w.display({2,3})=="3","complete result-range paste reconstructs calculated output");
    before=w.records();revision=w.revision();
    Area reversed{{2,2},{1,1}},outside{{0,0},{256,1}};
    for(auto area:{reversed,outside}){
        require(!w.capture(area,captured)&&!w.copy(area,{4,5})&&!w.fill_down(area)&&
            !w.paste(captured,area,{4,5})&&!w.clear(area)&&!w.set_format(area,Format::Fixed2),
            "malformed ranges are rejected before reaching Spreader");
        require(w.records()==before&&w.revision()==revision,"malformed-range rejection preserves state");
    }
    require(w.display({65535,255})=="#REF!"&&!w.numeric({65535,255}),"out-of-grid reads are bounded");
    MemoryFiles files;Storage store(files);Application app(store);require(app.start(),"clipboard UI startup");
    require(app.workbook.replace({{{0,0},Format::General,"2"},{{1,0},Format::General,"3"},
        {{0,2},Format::General,"=TRANSPOSE($A$1:$A$2)"},{{4,5},Format::General,"99"}}),"clipboard UI fixture");
    app.handle({Key::F2});app.handle({Key::F1}); // Copy A1.
    app.view.active={0,3};app.handle({Key::F1}); // Unsupported child-only copy.
    require(std::string(app.status).find("formula cell")!=std::string::npos,"unsupported copy explains how to include the owner");
    app.view.active={4,5};app.handle({Key::F2});
    require(app.workbook.display({4,5})=="2"&&app.workbook.display({0,3})=="3","UI failed copy retains the previous clipboard and result");
    for(bool c_heap:{false,true}){
        bool succeeded=false;unsigned failures=0;
        for(long n=0;n<300;++n){
            Workbook source;require(source.demo(),"capture allocation fixture");
            std::vector<Record> clipboard={{{0,0},Format::General,"previous"}};auto saved=clipboard;
            if(c_heap)c_fail_after=n;else fail_after=n;
            bool ok=source.capture({{0,0},{5,3}},clipboard);fail_after=c_fail_after=-1;
            if(ok){succeeded=true;break;}
            ++failures;require(clipboard==saved,"capture allocation failure preserves previous clipboard");
            require(source.display({5,3})=="18.50","capture allocation failure preserves worksheet");
        }
        require(succeeded&&failures>0,"capture fault sweep reaches success after injected failures");
    }
    std::puts("PASS clipboard atomicity, partial result-range guards, malformed bounds and capture allocation failures");
}
static void extended_function_failures(){
    unsigned failures=0;
    for(auto formula:{"=UPPER(\"a moderately long string for an allocation\")","=ADDRESS(12,3)",
        "=SUMIF(B2:B4,\">2\",D2:D4)","=VLOOKUP(3,B2:D4,3,FALSE)","=INDIRECT(\"B2\")",
        "=SQRT(SUM(B2:B4))+SIN(PI()/4)","=TRANSPOSE(B2:B4)","=DATE(2024,2,29)"}){
        const std::string input(formula); // Allocate caller-owned input before injection.
        for(bool c_heap:{false,true}){
            bool succeeded=false;
            for(long n=0;n<2000;++n){
                Workbook w;require(w.demo(),"extended allocation fixture");auto before=w.records();auto revision=w.revision();
                if(c_heap)c_fail_after=n;else fail_after=n;
                bool ok=w.set({10,4},input);fail_after=c_fail_after=-1;
                if(ok){succeeded=true;break;}
                ++failures;
                require(w.records()==before&&w.revision()==revision&&w.display({5,3})=="18.50","extended function allocation failure preserves worksheet");
                require(w.set({10,5},"7"),"worksheet usable after extended function failure");
            }
            require(succeeded,"extended function allocation sweep reaches success");
        }
    }
    std::printf("PASS %u extended-function C++/C allocation failure points\n",failures);
}
static Event named_key(const std::string& name){
    if(name.size()==2&&name[0]=='F'&&name[1]>='1'&&name[1]<='6')return {Key(int(Key::F1)+name[1]-'1')};
    if(name.size()==1&&name[0]>='0'&&name[0]<='9')return {Key::Digit,name[0]};
    static const std::pair<const char*,Key> names[]={{"UP",Key::Up},{"DOWN",Key::Down},{"LEFT",Key::Left},{"RIGHT",Key::Right},{"ENTER",Key::Enter},{"BSP",Key::Backspace},{"EXIT",Key::Exit},{"SHIFT",Key::Shift},{"+",Key::Add},{"-",Key::Subtract},{"*",Key::Multiply},{"/",Key::Divide},{".",Key::Dot}};
    for(auto [text,key]:names)if(name==text)return {key};
    return {};
}
static int repl(const std::string& root){
    HostFiles files(root);Storage storage(files);Application app(storage);Renderer renderer;app.start();
    std::string command;std::cout<<"READY\n"<<std::flush;
    while(std::getline(std::cin,command)){
        if(command=="quit")break;
        if(command.starts_with("key "))app.handle(named_key(command.substr(4)));
        else if(command.starts_with("text "))for(char c:command.substr(5))app.handle({Key::Character,c});
        else if(command.starts_with("frame ")){renderer.draw(app);picture(renderer,command.substr(6));}
        else if(command.starts_with("evaluate ")){
            Workbook candidate;candidate.replace({{{0,0},Format::General,"1"},{{1,0},Format::General,"2"},{{2,0},Format::General,"3"},{{0,1},Format::General,"10"},{{1,1},Format::General,"20"},{{2,1},Format::General,"30"}});
            if(candidate.set({9,4},command.substr(9)))std::cout<<"VALUE\t"<<candidate.display({9,4})<<'\n';
            else std::cout<<"REJECT\t"<<candidate.error()<<'\n';
        }
        else if(command.starts_with("value ")){Cell c;if(parse_address(command.substr(6),c))std::cout<<app.workbook.display(c)<<'\n';}
        else if(command=="save")app.save();
        std::cout<<"OK\n"<<std::flush;
    }
    return 0;
}
// Regressions for the 29 November refactor review findings.
static std::vector<uint8_t> crafted_generation(uint32_t n,const std::string& input){
    std::vector<uint8_t> b{'S','4','7','W',1,0,0,0};
    auto u16=[&](uint16_t v){b.push_back(uint8_t(v));b.push_back(uint8_t(v>>8));};
    u16(uint16_t(n));u16(uint16_t(n>>16));u16(1);u16(0);b.push_back(0);u16(0);b.push_back(0);
    u16(0);b.push_back(0);b.push_back(0);u16(uint16_t(input.size()));b.insert(b.end(),input.begin(),input.end());
    auto crc=crc32(b.data(),b.size());u16(uint16_t(crc));u16(uint16_t(crc>>16));return b;
}
static std::vector<uint8_t> crafted_head(uint32_t n){
    std::vector<uint8_t> b{'S','4','7','H',uint8_t(n),uint8_t(n>>8),uint8_t(n>>16),uint8_t(n>>24)};
    auto crc=crc32(b.data(),b.size());for(int i=0;i<4;++i)b.push_back(uint8_t(crc>>(8*i)));return b;
}
static void review_fix_regressions(){
    // Both a parenthesized constant and an argument-taking function must insert
    // atomically, including when the cursor is in the middle of an existing draft.
    for(auto category:{FunctionCategory::Statistics,FunctionCategory::Scientific})for(bool middle:{false,true}){
        MemoryFiles files;Storage store(files);Application app(store);
        const auto& fn=category_function(category,0); // SUM / PI
        app.editor="=1234567890+";
        while(app.editor.size()+std::strlen(fn.name)<app.editor.capacity())app.editor+='0';
        const std::string before=app.editor;
        app.edit_cursor=middle?3:app.editor.size();const auto cursor=app.edit_cursor;
        const std::string token=std::string(fn.name)+(category==FunctionCategory::Scientific?"()":"(");
        std::string expected=before;expected.insert(cursor,token);
        app.mode=Mode::Functions;app.function_category=int(category);app.function_index=0;
        fail_after=0;app.handle({Key::Enter});fail_after=-1;
        require(app.mode==Mode::Functions&&app.editor==before&&app.edit_cursor==cursor,
                "failed function insertion preserves the entire draft, cursor and picker");
        app.handle({Key::Enter});
        require(app.mode==Mode::Editor&&app.editor==expected&&app.edit_cursor==cursor+token.size(),
                "retry inserts one complete function token");
    }
    // The latest generation passes CRC and record checks but its calculated
    // range exceeds the engine limit. Protect the older head even when a new
    // header write fails partway through, including Save before any Open.
    for(bool open_first:{false,true}){
        MemoryFiles files;Storage store(files);Workbook w;ViewState view;
        require(w.set({0,0},"7")&&store.save(w,view),"save recovery baseline");
        const auto good_head=files.data["HEAD1.S47"];
        files.data["B0000002.S47"]=crafted_generation(2,"=B1:Z20");
        files.data["HEAD0.S47"]=crafted_head(2);
        Storage reader(files);
        if(open_first){
            require(reader.load(w,view)==LoadResult::Loaded&&w.display({0,0})=="7",
                    "engine-invalid newest generation falls back to a loadable save");
            require(std::string(reader.error())=="Recovered previous valid save","engine fallback reports recovery");
        }
        files.fail_write_after=1;files.partial=true;
        require(!reader.save(w,view)&&files.data["HEAD1.S47"]==good_head,
                "partial header write preserves the engine-valid prior head");
        files.fail_write_after=-1;
        Workbook restored;ViewState restored_view;
        require(reader.load(restored,restored_view)==LoadResult::Loaded&&restored.display({0,0})=="7",
                "prior workbook remains loadable after partial save following engine rejection");
        require(reader.save(w,view)&&files.data["HEAD1.S47"]==good_head,"successful retry also preserves the valid prior head");
        require(reader.load(restored,restored_view)==LoadResult::Loaded&&std::string(reader.error()).empty(),
                "replacement generation loads without recovery");
    }
    // Sweep Load through decoding and engine reconstruction. Memory pressure
    // must retain the current document/history/viewport and stop before reading
    // the older generation, rather than treating an allocation failure as corruption.
    MemoryFiles fixture;Storage initial(fixture);Workbook source;ViewState view;
    require(source.set({0,0},"7")&&initial.save(source,view),"allocation recovery older fixture");
    require(source.set({0,0},"=SUM(1,2)")&&initial.save(source,view),"allocation recovery latest fixture");
    bool loaded=false,failed_in_engine=false;
    for(long point=0;point<512&&!loaded;++point){
        MemoryFiles files;files.data=fixture.data;Storage reader(files);Workbook current;
        require(current.set({4,4},"keep")&&current.set({4,4},"current"),"load allocation current document fixture");
        const auto before=current.records();const auto revision=current.revision(),history=current.undo_count();
        ViewState current_view{{4,4},2,1};
        fail_after=point;const auto result=reader.load(current,current_view);fail_after=-1;
        loaded=result==LoadResult::Loaded;
        if(!loaded){
            require(result==LoadResult::Failed&&std::strstr(reader.error(),"Memory full"),"load allocation failure stays explicit");
            require(current.records()==before&&current.revision()==revision&&current.undo_count()==history&&
                    current_view.active==Cell{4,4}&&current_view.top==2&&current_view.left==1,
                    "load allocation failure preserves document, history and viewport");
            require(files.full_reads<=1,"allocation failure never tries an older saved generation");
            if(current.memory_failure())failed_in_engine=true;
        }else require(current.display({0,0})=="3"&&!current.memory_failure(),"load succeeds with the latest generation after allocation sweep");
    }
    require(loaded&&failed_in_engine,"load allocation sweep reaches engine failures and success");
    // Save now rebuilds prior generations. Inject one transient failure at each
    // allocation before the first write, so an incorrectly ignored validation
    // failure could proceed and overwrite a good head. Every failure must abort.
    bool saved=false;
    for(long point=0;point<512&&!saved;++point){
        MemoryFiles files;files.data=fixture.data;Storage saver(files);
        files.stop_faults_on_write=true;
        allocation_failed=false;fail_once=true;fail_after=point;
        saved=saver.save(source,view);fail_after=-1;fail_once=false;
        if(!saved)require(std::strstr(saver.error(),"Memory full")&&files.writes==0&&files.data==fixture.data,
                         "prior-save validation allocation failure aborts without writes");
        else require(!allocation_failed,"transient validation allocation failure is never ignored");
    }
    require(saved,"save allocation sweep reaches successful prior-generation rebuilds");
    // Adapter errors are transient: each subsequent read clears the diagnostic.
    // The operation/code must be copied at the failing read, in either head slot
    // or either generation, and no writes should follow any such read failure.
    for(const char* name:{"HEAD0.S47","HEAD1.S47","B0000002.S47","B0000001.S47"}){
        MemoryFiles files;files.data=fixture.data;files.read_error_name=name;Storage saver(files);
        require(!saver.save(source,view)&&std::strstr(saver.error(),"File open failed (code 1)"),
                "save retains the original adapter error across later successful reads");
        require(files.writes==0&&files.data==fixture.data,"save read failure preserves all prior files");
    }
    std::puts("PASS follow-up fixes: atomic function insertion, engine-aware recovery/head protection, load/save allocation sweeps and read error codes");
}
static void review_regressions(){
    {   // A confirmation keeps its own question and cannot be bypassed by other keys.
        MemoryFiles files;Storage store(files);Application app(store);require(app.start(),"confirm fixture");
        app.handle({Key::F5});app.handle({Key::F4});app.handle({Key::F5});app.handle({Key::F3});
        require(app.mode==Mode::Confirm,"NEW asks before discarding the unsaved demo");
        const std::string question=app.prompt();
        require(app.handle({Key::Unmapped})&&app.mode==Mode::Confirm&&question==app.prompt(),"unmapped key leaves the question");
        app.handle({Key::Setup});require(!app.take_setup_request()&&app.mode==Mode::Confirm,"SETUP cannot open behind a question");
        require(!app.prepare_setup(),"SETUP refuses while a question is open");
        require(app.save()&&question==app.prompt(),"a save message does not replace the question");
        app.handle({Key::F6});require(app.mode==Mode::Worksheet&&app.workbook.display({5,3})=="18.50","cancel keeps the demo");
    }
    {   // SHIFT followed by a key without an action still redraws, so the SHIFT label goes away.
        MemoryFiles files;Storage store(files);Application app(store);require(app.start(),"shift fixture");
        require(app.handle({Key::Shift})&&app.shifted,"SHIFT latches");
        require(app.handle({Key::Digit,'1'})&&!app.shifted,"consumed SHIFT requests a redraw");
        require(!app.handle({Key::Digit,'1'}),"an unshifted key without an action needs no redraw");
    }
    {   // GO TO offers only text entry; cancel and success leave the same menu.
        MemoryFiles files;Storage store(files);Application app(store);require(app.start(),"goto fixture");
        app.handle({Key::F6});app.handle({Key::F1});require(app.mode==Mode::GoTo,"GO TO opens");
        auto keys=app.softkeys();require(keys[0]=="ABC"&&keys[1].empty()&&keys[2].empty()&&keys[3].empty()&&keys[4].empty(),"GO TO shows no dead REF/FUNC keys");
        app.handle({Key::F4});app.handle({Key::F5});require(app.editor.empty(),"GO TO does not insert parentheses");
        app.handle({Key::Exit});require(app.mode==Mode::Worksheet&&app.menu==Menu::Worksheet,"GO TO cancel returns to the worksheet menu");
    }
    {   // REF insertion that would exceed the input limit keeps the picker open and the draft unchanged.
        MemoryFiles files;Storage store(files);Application app(store);require(app.start(),"ref fixture");
        app.handle({Key::F3});for(unsigned i=1;i<MaxInput-1;++i)app.handle({Key::Digit,'1'});
        require(app.editor.size()==MaxInput-1,"draft filled to one short of the limit");
        app.handle({Key::F2});app.handle({Key::Enter});
        require(app.mode==Mode::Reference&&app.editor.size()==MaxInput-1,"overflowing reference keeps REF and the draft");
        app.handle({Key::Exit});require(app.mode==Mode::Editor&&std::string(app.status)=="ENTER commits; EXIT cancels","leaving REF restores the editor hint");
        app.handle({Key::Exit});
    }
    {   // The formula bar names the edited cell in FUNC after REF moved the cursor.
        MemoryFiles files;Storage store(files);Application app(store);require(app.start(),"formula bar fixture");
        app.handle({Key::F3});app.handle({Key::F2});app.handle({Key::Down});app.handle({Key::Down});app.handle({Key::Enter});
        app.handle({Key::F3});require(app.mode==Mode::Functions&&app.formula_cell()==Cell{0,0},"FUNC shows the cell being edited");
        app.handle({Key::Exit});app.handle({Key::Exit});
    }
    {   // Range FORMAT cycles every selected cell and keeps the selection; editing ends it.
        MemoryFiles files;Storage store(files);Application app(store);require(app.start(),"selection fixture");
        app.handle({Key::F5});app.handle({Key::F4});app.view.active={1,1};
        app.handle({Key::F2});app.handle({Key::Down});app.handle({Key::Down});require(app.selecting,"range selection started");
        require(std::string(app.softkeys()[3])=="FORMAT","Range F4 is FORMAT");
        app.handle({Key::F4});
        require(app.selecting&&app.workbook.format({1,1})==Format::Fixed2&&app.workbook.format({2,1})==Format::Fixed2&&
                app.workbook.format({3,1})==Format::Fixed2&&app.workbook.display({3,1})=="2.00","Range FORMAT applies to the whole selection");
        app.handle({Key::F4});require(app.workbook.format({2,1})==Format::Scientific&&app.workbook.display({2,1})=="4.00000e+00","repeated FORMAT keeps cycling the range");
        require(app.workbook.format({1,0})==Format::General,"cells outside the selection keep their format");
        require(app.workbook.undo()&&app.workbook.format({2,1})==Format::Fixed2,"range format is one undo step");
        app.handle({Key::Enter});require(app.mode==Mode::Editor&&!app.selecting,"editing ends the selection");
        app.handle({Key::Exit});
    }
    {   // Fixed2/Scientific text rounds the shortest decimal half away from zero (spreadsheet style)
        // and keeps the printf layout; expected strings are written out by hand.
        const std::pair<const char*,const char*> fixed[]={{"18.5","18.50"},{"2.675","2.68"},{"0.125","0.13"},{"1.005","1.01"},
            {"0.995","1.00"},{"9.995","10.00"},{"0","0.00"},{"-0.001","0.00"},{"-0.005","-0.01"},{"0.006","0.01"},{"0.0049","0.00"},
            {"-123.456","-123.46"},{"1E21","1000000000000000000000.00"},{"1.5E-7","0.00"},{"99.999","100.00"},{"1234567.891","1234567.89"}};
        for(auto [shortest,expected]:fixed)require(format_fixed2(shortest)==expected,"Fixed2 text");
        const std::pair<const char*,const char*> scientific[]={{"12345.678","1.23457e+04"},{"0","0.00000e+00"},{"0.000123","1.23000e-04"},
            {"9.999995","1.00000e+01"},{"-2.5E-7","-2.50000e-07"},{"1E300","1.00000e+300"},{"1.2345678901234568E23","1.23457e+23"},{"5","5.00000e+00"}};
        for(auto [shortest,expected]:scientific)require(format_scientific(shortest)==expected,"Scientific text");
        Workbook w;require(w.set({0,0},"2.675")&&w.set_format({{0,0},{0,0}},Format::Fixed2)&&w.display({0,0})=="2.68","display uses the shortest decimal");
    }
    {   // ASCII-only case tables: every letter maps both ways; other ASCII is unchanged.
        Workbook w;
        require(w.set({0,0},"=UPPER(\"abc xyz 09 !~\")")&&w.display({0,0})=="ABC XYZ 09 !~","UPPER maps ASCII letters only");
        require(w.set({0,1},"=LOWER(\"ABC XYZ 09 !~\")")&&w.display({0,1})=="abc xyz 09 !~","LOWER maps ASCII letters only");
        require(w.set({1,0},"Apple")&&w.set({2,0},"apple")&&w.set({1,1},"1")&&w.set({2,1},"2")&&
                w.set({0,2},"=SUMIF(A2:A3,\"APPLE\",B2:B3)")&&w.display({0,2})=="3","criteria compare letters case-insensitively");
    }
    {   // Typed constants follow Spreader's text-to-number rule; long literals keep 17 digits.
        Workbook w;
        require(w.set({0,0}," 5 ")&&w.numeric({0,0})&&w.display({0,0})=="5","surrounding spaces around a number are accepted");
        require(w.set({0,1},"0x10")&&!w.numeric({0,1})&&w.display({0,1})=="0x10","hexadecimal text stays text");
        require(w.set({0,2},"inf")&&!w.numeric({0,2}),"inf stays text");
        require(w.set({0,3},"0.12345678901234567891")&&w.numeric({0,3}),"long typed constant is a number");
        auto near=[&](Cell c,double expected){
            auto text=w.display(c);double value=std::strtod(text.c_str(),nullptr);
            return w.numeric(c)&&std::fabs(value-expected)<=1e-15*std::fabs(expected);
        };
        require(w.set({1,0},"=0.12345678901234567891*2")&&near({1,0},0.24691357802469135782),"long literal formula calculates");
        require(w.set({1,1},"=123456789012345678901234")&&near({1,1},1.23456789012345678901234e23),"long integer literal scales");
        require(w.set({1,2},"=-0.000000000000000000001234567890123456789")&&near({1,2},-1.234567890123456789e-21),"long fraction literal keeps its exponent");
        require(w.set({1,3},"=1E300*1")&&w.display({1,3})=="1E300","exponent literal is accepted by the pre-screen");
    }
    {   // Load and save use the same record rules: a CRC-valid but unacceptable save is skipped,
        // and the next Save keeps the head of the generation that actually loads.
        MemoryFiles files;Storage store(files);Workbook w;ViewState view;require(w.demo(),"validity fixture");
        require(store.save(w,view)&&files.data.count("HEAD1.S47"),"first generation");
        const auto good_head=files.data["HEAD1.S47"];
        files.data["B0000002.S47"]=crafted_generation(2,"=NOPE(1)");files.data["HEAD0.S47"]=crafted_head(2);
        Workbook restored;ViewState restored_view;Storage reader(files);
        require(reader.load(restored,restored_view)==LoadResult::Loaded&&restored.display({5,3})=="18.50","unacceptable newest save falls back");
        require(std::string(reader.error())=="Recovered previous valid save","fallback is reported");
        require(reader.save(restored,restored_view)&&files.data["HEAD1.S47"]==good_head,"Save keeps the head of the loadable generation");
        require(reader.load(restored,restored_view)==LoadResult::Loaded&&restored.display({5,3})=="18.50","new generation loads");
    }
    {   // An oversized head is invalid content: Save repairs it instead of aborting forever.
        MemoryFiles files;Storage store(files);Workbook w;ViewState view;require(w.demo(),"oversize fixture");
        require(store.save(w,view),"first generation");files.data["HEAD0.S47"].assign(100,'x');
        Storage again(files);require(again.save(w,view),"Save proceeds past an oversized head");
        Workbook restored;ViewState restored_view;require(again.load(restored,restored_view)==LoadResult::Loaded,"repaired heads load");
    }
    {   // Probing for a free generation reads no file contents, and a retry after a failed
        // header write resumes after the number it already used.
        MemoryFiles files;Storage store(files);Workbook w;ViewState view;require(w.demo(),"probe fixture");
        require(store.save(w,view),"first generation");files.full_reads=0;
        require(store.save(w,view)&&files.full_reads==2,"steady-state Save reads one prior generation and its verification copy");
        files.fail_write_after=1;require(!store.save(w,view)&&files.data.count("B0000003.S47"),"header write failure leaves an orphan generation");
        files.fail_write_after=-1;files.full_reads=0;
        require(store.save(w,view)&&files.data.count("B0000004.S47")&&files.full_reads==3,"retry uses the next number without re-reading the orphan");
    }
    {   // Reading needs no write access.
        MemoryFiles files;Storage store(files);Workbook w;ViewState view;require(w.demo(),"read-only fixture");
        require(store.save(w,view),"saved before writes are refused");files.read_only=true;
        Workbook restored;ViewState restored_view;Storage reader(files);
        require(reader.load(restored,restored_view)==LoadResult::Loaded&&!reader.save(restored,restored_view),"Open works and Save reports refusal");
    }
    std::puts("PASS refactor review regressions: confirm prompt, SHIFT redraw, GO TO keys, REF limit, formula bar, range FORMAT, number text, ASCII case, number entry, storage validity/probe/read-only");
}
unsigned dmcp5_tests();
int main(int argc,char** argv){
    std::set_terminate([](){fail_after=-1;c_fail_after=-1;void* frames[64];int n=backtrace(frames,64);backtrace_symbols_fd(frames,n,2);std::_Exit(2);});
    std::setvbuf(stdout,nullptr,_IOLBF,0);
    if(argc>=2&&std::string(argv[1])=="--repl")return repl(argc>=3?argv[2]:"build/host/SHEETS47");
    auto start=std::chrono::steady_clock::now();formulas();function_catalog();edits();capacity();history();history_allocation_failures();auto failures=allocation_failures();auto c_failures=c_allocation_failures();storage();application();history_application();function_menus();function_spills();spill_transforms();clipboard_safety();extended_function_failures();review_regressions();review_fix_regressions();checks+=dmcp5_tests();
    double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    std::ofstream report(output("validation.json"));
    report<<"{\n  \"checks\": "<<checks<<",\n  \"allocation_failure_points\": "<<failures<<",\n  \"c_allocation_failure_points\": "<<c_failures<<",\n  \"host_test_ms\": "<<ms<<",\n  \"host_cpp_peak_live_bytes\": "<<peak_bytes<<",\n  \"note\": \"Host only; peak-byte instrumentation excludes direct libc allocations and target heap/stack. C fault injection wraps project malloc/realloc calls, not hidden calls inside precompiled shared libraries.\"\n}\n";
    std::printf("PASS %u checks in %.2f ms; host C++ peak live bytes %zu (not target measurements)\n",checks,ms,peak_bytes);
}
