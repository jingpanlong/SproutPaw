import ctypes as c,re
from ctypes import c_void_p as P, c_char_p as S, c_int as I, byref
l=c.CDLL('libLLVM-19.so')
def f(name,returns,*args):
 a=getattr(l,'LLVM'+name); a.argtypes=args; a.restype=returns;return a
for x in ['TargetInfo','Target','TargetMC','AsmParser','AsmPrinter']: f('InitializeX86'+x,None)()
triple=b'x86_64-pc-windows-msvc'
def assemble(data,dest):
 mod=f('ModuleCreateWithName',P,S)(b'main')
 f('SetTarget',None,P,S)(mod,triple)
 f('SetModuleInlineAsm2',None,P,S,c.c_size_t)(mod,data,len(data))
 target=P(); err=S()
 if f('GetTargetFromTriple',I,S,P,P)(triple,byref(target),byref(err)):raise RuntimeError(err.value)
 tm=f('CreateTargetMachine',P,P,S,S,S,I,I,I)(target,triple,b'generic',b'',2,0,0)
 if f('TargetMachineEmitToFile',I,P,P,S,I,P)(tm,mod,dest.encode(),1,byref(err)): raise RuntimeError(err.value)
 f('DisposeModule',None,P)(mod)
 f('DisposeTargetMachine',None,P)(tm)
from pathlib import Path
import struct,subprocess
def call(*args):
    subprocess.run(args,check=True)
def convert(txt):
    # Re-assemble GCC's Microsoft-ABI output via LLVM MC in COFF mode.
    # Describe the register saves to Windows' x64 unwinder.
    bss=['.bss']
    out=[]
    body=[]
    def procedure(fn,body):
        instr=[fn+':']
        last=0
        saved=set()
        # Only a register save with a matching restore is part of the unwind
        # record. Later aligned stores of local vectors use the same mnemonic.
        restores={m.groups() for line in body if (m:=re.fullmatch(
            r'movaps\s+(\d+)\(%rsp\), (%xmm(?:[6-9]|1[0-5]))',line.strip()))}
        for item in body[1:]:
            instr.append(item)
            s=item.strip()
            m=re.fullmatch(r'pushq\s+(%\w+)',s)
            n=re.fullmatch(r'subq\s+\$(\d+), %rsp',s)
            x=re.fullmatch(r'movaps\s+(%xmm(?:[6-9]|1[0-5])), (\d+)\(%rsp\)',s)
            if m:instr.append('.seh_pushreg '+m[1])
            elif n:instr.append('.seh_stackalloc '+n[1])
            elif x and x[1] not in saved and (x[2],x[1]) in restores:
                saved.add(x[1])
                instr.append('.seh_savexmm '+x[1]+', '+x[2])
            else:continue
            last=len(instr)
        if last:
            assert last<60, (fn,last)
            instr.insert(last,'.seh_endprologue')
            return ['.seh_proc '+fn]+instr+['.seh_endproc']
        return instr
    fn=None
    for raw in txt.replace('@PLT','').splitlines():
        line=raw.strip()
        if line.startswith('.type'):
            if '@function' in line:fn=line.split()[1].rstrip(',');body=[]
            continue
        if line.startswith('.size'):
            if fn:out.extend(procedure(fn,body))
            fn=None
            continue
        if fn:
            body.append(raw)
            continue
        if line.startswith(('.local','.file','.section\t.note')):continue
        if line.startswith('.comm'):
            key,size,align=line.split()[1].split(',')
            bss.extend(['.balign '+align,key+':','.zero '+size])
        elif line.startswith('.section') and '.data.rel.ro' in line:out.append('.section .rdata,"dr"')
        elif line.startswith('.section') and '.rodata' in line:out.append('.section .rdata,"dr"')
        else:out.append(raw)
    return '\n'.join(out+bss)+'\n'
def imports():
    names={}
    for line in Path('win.h').read_text().splitlines():
        d=re.fullmatch(r'/\* ([A-Z0-9]+) \*/',line)
        if d:dll=d[1];names[dll]=[]
        if line.startswith('API '):names[dll].append(re.search(r'(\w+)\(',line)[1])
    libs=[]
    for dll,syms in names.items():
        base='build/'+dll
        Path(base+'.def').write_text('LIBRARY '+dll+'.dll\nEXPORTS\n'+'\n'.join(syms)+'\n')
        # ld's --out-implib needs the exported names defined in an object.
        assemble(('.text\n'+''.join('.globl '+s+'\n'+s+':\n ret\n' for s in syms)).encode(),base+'.obj')
        call('ld','-mi386pep','--no-insert-timestamp','--dll','-e','0','--out-implib',base+'.lib','-o',base+'.tmp',base+'.def',base+'.obj')
        libs.append(base+'.lib')
    return libs
def u16(n):return struct.pack('<H',n)
def wide(s):return (s+'\0').encode('utf-16le')
def align(s):return s+b'\0'*(-len(s)%4)
def block(key,val=b'',kind=1,children=()):
    b=align(bytes(2)+u16(len(val)//(2 if kind else 1))+u16(kind)+wide(key))+val
    for child in children:b=align(b)+child
    return u16(len(b))+b[2:]
def version():
    fixed=struct.pack('<13I',0xfeef04bd,65536,262147,0,262147,0,63,0,0x40004,3,0,0,0)
    info=[block(k,wide(v)) for k,v in re.findall(r'VALUE "(\w+)", "(.+?)\\0"',Path('SproutPaw.rc').read_text())]
    return block('VS_VERSION_INFO',fixed,0,[
        block('StringFileInfo',children=[block('080404B0',children=info)]),
        block('VarFileInfo',children=[block('Translation',u16(2052)+u16(1200),0)])])
def resources():
    icon=Path('SproutPaw.ico').read_bytes()
    group=icon[:6]
    data={3:{},10:{101:Path('art.bin').read_bytes()},16:{1:version()},24:{1:Path('SproutPaw.manifest').read_bytes()}}
    for i in range(int.from_bytes(group[4:6],'little')):
        rec=icon[6+i*16:22+i*16]
        n,at=struct.unpack('<II',rec[8:])
        data[3][i+1]=icon[at:at+n]
        group+=rec[:12]+u16(i+1)
    data[14]={1:group}
    dirs=['.section .rsrc,"dr"']
    desc=[];payload=[]
    def tree(label,items):
        dirs.extend([label+':','.long 0,0,0','.short 0,'+str(len(items))])
        for k,v in sorted(items.items()):
            child=label+'_'+str(k)
            dirs.append('.long %d, %s-Rsrc%s'%(k,child,'+0x80000000' if isinstance(v,dict) else ''))
        for k,v in sorted(items.items()):
            child=label+'_'+str(k)
            if isinstance(v,dict):tree(child,v)
            else:
                path='build/'+child+'.dat'
                Path(path).write_bytes(v)
                desc.extend([child+':','.rva img'+child,'.long '+str(len(v))+',0,0'])
                payload.extend(['.balign 4','img'+child+':','.incbin "'+path+'"'])
    tree('Rsrc',{k:{n:{0:v} for n,v in items.items()} for k,items in data.items()})
    assemble(('\n'.join(dirs+desc+payload)+'\n').encode(),'build/art.obj')
if __name__=='__main__':
    Path('build').mkdir(exist_ok=True)
    flags='-mabi=ms -maccumulate-outgoing-args -fshort-wchar -ffreestanding -mno-red-zone -fno-stack-protector -fpie -fno-asynchronous-unwind-tables -fno-ident -fno-shrink-wrap -fno-shrink-wrap-separate -fno-reorder-blocks-and-partition -fno-jump-tables -fno-optimize-sibling-calls -fno-merge-constants -fno-strict-aliasing -Wall -Wextra -O2 -fno-math-errno -ffp-contract=off -fno-tree-vectorize -fno-schedule-insns2 -Wframe-larger-than=3584'
    call('gcc',*flags.split(),'-S','app.c','-o','build/app.s')
    asm=convert(Path('build/app.s').read_text())
    Path('build/app-coff.s').write_text(asm)
    assemble(asm.encode(),'build/app.obj')
    resources()
    call('ld','-mi386pep','--subsystem','windows:6.1','--dynamicbase','--nxcompat','--high-entropy-va',
         '--no-insert-timestamp','--enable-reloc-section','-e','entry','-s','-o','SproutPaw-4.3.exe',
         'build/app.obj','build/art.obj',*imports())
