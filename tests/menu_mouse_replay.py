"""Build a harness from the exact PR functions and synthetic inputs. No game files."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
src = (root / 'port/src/menu_navigation_mouse.cpp').read_text(encoding='utf-8')
def part(start):
 i=src.index(start)
 return src[i:src.index('\n}',i)+2]+('\n' if not start.startswith('struct ') else ';\n')
out='''#include <chrono>
#include <deque>
#include <cmath>
#include <optional>
#include <mutex>
#include <unordered_map>
#include <cassert>
#include <cstdio>
#include "port/src/menu_navigation_mouse.h"
using Clock=std::chrono::steady_clock;
static std::unordered_map<unsigned,unsigned> memory;
uint32_t Load(const uint8_t*,uint32_t a){return memory[a];}
void Store(uint8_t*,uint32_t a,uint32_t b){memory[a]=b;}
float LoadFloat(const uint8_t*,uint32_t a){return memory[a];}
struct Reg {union {uint64_t u64;int64_t s64;uint32_t u32;};};
struct State {Reg r3,r4,r5,r6,r7,r8;uint32_t lr;};
#define REX_FUNC(name) void name(State& ctx,uint8_t* base)
int calls=0;
bool reject=false;
void __imp__sub_82780ED0(State&,uint8_t*) {calls++;}
void __imp__sub_82775178(State& ctx,uint8_t*) {
 calls++;
 if(reject){memory[ctx.r7.u32]=99;memory[ctx.r3.u32+32*ctx.r4.u32+0x10fac]=99;}
}
'''
out+=src[src.index('constexpr auto kVisibleFor'):src.index('constexpr uint32_t kMainMenuVtable')]
out+=src[src.index('struct Pointer {'):src.index('struct PointerUpdate {')]
for name in ['struct MenuTarget {','struct MenuMove {','struct Column {','struct Cell {','struct RosterMove {','bool ObjectAddress(','std::optional<Cell> HitPortrait(','bool CellOccupied(','std::optional<MenuTarget> HitMenuRow(','uint16_t ShortAction(','bool Wwe13RecordMenuPointer(']:
 out+=part(name)
out+='const MenuMove* g_menu_move=nullptr;\nconst RosterMove* g_roster_move=nullptr;\n'
for func in ['82780ED0','82775178']:out+=part('extern "C" REX_FUNC(sub_'+func+')')
out+=r'''
int main(){
 using A=MenuMouseAction;
 for(unsigned x=0;x<22;x++) for(unsigned y=0;y<4;y++){
   auto cell=HitPortrait({-464.+x*44+22,14.+y*54+27,A::kHover});
   assert(cell && cell->column==x && cell->row==y);
 }
 for(Pointer p: {Pointer{-465,14,A::kHover},{504,14,A::kHover},{0,230,A::kHover},{0,13,A::kHover}})assert(!HitPortrait(p));
 assert(!Wwe13RecordMenuPointer(0,0,A::kHover));
 g_pointer.context.owner=1;g_pointer.seen=Clock::now();
 for(int i=0;i<200;i++)assert(Wwe13RecordMenuPointer(i,0,A::kHover));
 assert(g_pointer.pending->x==199);
 Wwe13RecordMenuPointer(42,10,A::kConfirm);Wwe13RecordMenuPointer(100,10,A::kHover);
 assert(g_pointer.pending->x==42);
 for(int i=0;i<60;i++)Wwe13RecordMenuPointer(0,0,A::kBack);
 assert(g_pointer.buttons.size()==kMaxShortButtons);
 g_pointer.seen-=std::chrono::seconds(1);assert(!Wwe13RecordMenuPointer(0,0,A::kUp));
 Column col{100,200,300,1,2,0,1};uint32_t n=0x41000000;
 memory[200]=n;memory[n+0x1f0]=memory[n+0x1f4]=1;memory[n+0x230]=640;memory[n+0x234]=360;memory[100+0xb8]=4;
 assert(HitMenuRow(nullptr,col,{}, {0,0,A::kHover})->row==4);
 assert(!HitMenuRow(nullptr,{},col,{0,0,A::kHover}));
 assert(HitMenuRow(nullptr,{},col,{0,0,A::kConfirm})->enter_preview);
 memory[100+0xb8]=20;assert(!HitMenuRow(nullptr,col,{}, {0,0,A::kHover}));
 memory[0x30]=22;memory[0x34]=4;memory[0x38]=n;memory[n]=n+256;memory[n+256]=UINT32_MAX;
 assert(!CellOccupied(nullptr,0,{0,0}));memory[n+256]=1;assert(CellOccupied(nullptr,0,{0,0}));
 assert(!CellOccupied(nullptr,0,{22,0}));memory[0x58]=5;assert(!CellOccupied(nullptr,0,{0,0}));
 State c{};c.r3.u32=3;c.r5.u32=2;c.lr=0x827849fc;
 MenuMove target{3,4};g_menu_move=&target;sub_82780ED0(c,nullptr);assert(c.r3.s64==-1 && !calls);
 c.r3.u32=3;c.r5.u32=4;sub_82780ED0(c,nullptr);assert(calls==1);
 c.lr=0;c.r5.u32=2;sub_82780ED0(c,nullptr);assert(calls==2);
 for(unsigned player: {0u,1u}){
  RosterMove move{1000,player,{8,2}};g_roster_move=&move;
  c.r3.u32=1000;c.r4.u32=player;c.r7.u32=10;c.r8.u32=20;
  unsigned marker=1000+player*32+0x10fac;memory[marker]=3;memory[marker+4]=1;
  reject=false;sub_82775178(c,nullptr);assert(memory[10]==8 && memory[20]==2);
  memory[10]=3;memory[20]=1;reject=true;sub_82775178(c,nullptr);
  assert(memory[10]==3 && memory[20]==1 && memory[marker]==3 && memory[marker+4]==1);
 }
 puts("PASS: 88 portraits, boundaries, queue, click priority, stale pointer, menu targeting, invalid cells and both marker rollbacks");
}
'''
with tempfile.TemporaryDirectory() as folder:
    path = Path(folder) / 'replay.cpp'
    path.write_text(out, encoding='utf8')
    exe = path.with_suffix('.exe')
    subprocess.run(['c++', '-std=c++20', '-I', str(root), str(path), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
