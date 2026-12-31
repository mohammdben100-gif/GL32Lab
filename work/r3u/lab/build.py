"""Build in the source directory with w64devkit and 64-bit Python."""
import os,sys,subprocess as sp,shutil,struct,hashlib
from pathlib import Path
from exports import read
base=Path(__file__).resolve().parent
os.chdir(base)
hooks={'wglMakeCurrent':8,'wglDeleteContext':4,'wglGetProcAddress':4,'wglShareLists':8,'glGetIntegerv':8,'glGetError':0}
hooks.update({'glEnable': 4, 'glDisable': 4, 'glIsEnabled': 4, 'glDrawArrays': 12, 'glDrawElements': 16, 'glViewport': 16, 'glScissor': 16, 'glReadPixels': 28, 'glBindTexture': 8, 'glDeleteTextures': 8, 'glGetTexLevelParameteriv': 16, 'glColorMask': 16, 'glTexImage2D': 36})
hooks.update(glClear=4,glTexParameteri=12,glGetTexImage=20)
hooks.update(glStencilFunc=12,glStencilMask=4)
hooks.update(glIsTexture=4,wglGetCurrentDC=0,wglSwapBuffers=4)
hooks.update(glPixelMapuiv=12,glGetPixelMapuiv=8)
def generate(arch,out):
    import csv
    with open('intel-gap.csv',encoding='utf-8-sig',newline='') as f:
        new=[r['command'] for r in csv.DictReader(f)]
    assert len(new)==115 and all(n.isidentifier() for n in new)
    (out/'gap.inc').write_text(',\n'.join('"'+n+'"' for n in new)+'\n',encoding='ascii')
    import re
    old={k:int(n) for k,n in csv.reader(open('legacy.csv'))}
    with open('abc.csv',encoding='utf-8-sig',newline='') as src:
        legacy=sorted(r['command'] for r in csv.DictReader(src) if r['group']=='C')
    assert len(set(legacy))==len(legacy)==350
    (out/'compat_names.inc').write_text(''.join('"'+n+'",\n' for n in legacy),encoding='ascii')
    traits=['template<> inline constexpr bool compatibilityOnly<d'+n[2:]+'> = true;' for n in legacy]
    (out/'removed.inc').write_text('\n'.join(traits+['static const char* const removed[]={']+['"'+n+'",' for n in legacy]+['};'])+'\n',encoding='ascii')
    fns=sorted(set(re.findall(r'APIENTRY\s+d([A-Z]\w*)\s*\(', '\n'.join(p.read_text(encoding='utf8') for p in Path('.').glob('dx_*.hpp')))))
    fill=['static uintptr_t APIENTRY unavailable'+str(i)+'('+','.join('DWORD' for j in range(i))+'){fail();return 0;}' for i in sorted(set(old.values()))]
    fill+=['static Entry dispatch[]={']+['{"gl'+n+'",(PROC)d'+n+'},' for n in fns]+['};','static const Entry blocked[]={']+['{"'+n+'",(PROC)unavailable'+str(i)+'},' for n,i in old.items()]+['};']
    (out/'watch127.inc').write_text(''.join(f'(PROC)Watch127<{i},d{n}>::call,\n' for i,n in enumerate(fns)),encoding='ascii')
    (out/'routes.inc').write_text(re.sub(r'\(PROC\)(d[A-Z]\w*)}',r'(PROC)Checked<\1>::call}', '\n'.join(fill))+'\n',encoding='ascii')
    (out/'fetch.inc').write_text('\n'.join('GET('+n+')' for n in fns if 'gl'+n not in old)+'\n',encoding='ascii')
    (out/'get.inc').write_text('\n'.join('GET('+n+',PFNGL'+n.upper()+'PROC)' for n in fns if 'gl'+n not in old)+'\n',encoding='ascii')
    (out/'typed.inc').write_text('\n'.join('static_assert(std::is_same_v<decltype(&d'+n+'),PFNGL'+n.upper()+'PROC>,"'+n+'");' for n in fns if 'gl'+n not in old)+'\n',encoding='ascii')
    # Freeze the ABI from the four existing project builds. The generator
    # has no dependency on the host's current OpenGL installation.
    names={key:int(index) for key,index in (row.split() for row in Path(__file__).with_name('exports70.txt').read_text('ascii').splitlines())}
    assert len(names)==368 and set(names.values())==set(range(1,369))
    dual=sorted(n for n in names if n.startswith('gl') and n not in ('glDebugEntry','glGetError','glGetIntegerv'))
    assert len(dual)==334
    (out/'dual82.inc').write_text(''.join('DUAL82('+n+')\n' for n in dual),encoding='ascii')
    if not set(hooks)<=names.keys() or len(names)!=368:raise RuntimeError('Unexpected Windows export table')
    is64=arch=='x64'
    defs=['LIBRARY opengl32','EXPORTS']
    sym=['.text']
    entries=[]
    for i,(name,ordinal) in enumerate(names.items()):
        entries.append('"'+name+'"')
        target='pass_'+str(i)
        if name in hooks:
            target='hook_'+name+('' if is64 else '@'+str(hooks[name]))
        else:
            label=target if is64 else '_'+target
            sym+=['.balign 16','.globl '+label,label+':']
            if is64:
                sym += [f'movq glSlots+{i*8}(%rip),%rax','testq %rax,%rax','jnz 1f','movl $'+str(i)+',%r10d','jmp setup64','1: jmp *%rax']
            else:
                sym += [f'movl _glSlots+{i*4},%eax','testl %eax,%eax','jnz 1f','pushl $'+str(i),'call _warm','addl $4,%esp','1: jmp *%eax']
        defs.append(f' {name}={target} @{ordinal}')
    if is64:
        sym+=['.seh_proc setup64','setup64:','subq $136,%rsp','.seh_stackalloc 136','.seh_endprologue']
        regs=['rcx','rdx','r8','r9']
        sym += [f'movq %{r},{32+i*8}(%rsp)' for i,r in enumerate(regs)]
        sym += [f'movdqu %xmm{i},{64+16*i}(%rsp)' for i in range(4)]
        sym += ['movl %r10d,%ecx','call warm']
        sym += [f'movq {32+i*8}(%rsp),%{r}' for i,r in enumerate(regs)]
        sym += [f'movdqu {64+16*i}(%rsp),%xmm{i}' for i in range(4)]
        sym += ['addq $136,%rsp','jmp *%rax','.seh_endproc']
    for name,lines in [('forward.S',sym),('proxy.def',defs),('symbols.inc',['static const char* const names[] = {',',\n'.join(entries),'};']+['constexpr int id_'+s+'='+str(list(names).index(s))+';' for s in names])]:
        (out/name).write_text('\n'.join(lines)+'\n',encoding='ascii')
    return names
def build(arch):
    bindir=Path(os.getenv('DEV_'+arch.upper(),base.parent.parent/arch/'w64devkit'/'bin')).resolve()
    env=os.environ.copy()
    env['PATH']=str(bindir)+os.pathsep+env['PATH']
    def run(args):
        print(arch,args[0],args[-1],flush=True)
        sp.run([str(bindir/(args[0]+'.exe'))]+args[1:],env=env,check=True)
    out=Path('build')/arch
    for sub in ['native','local','modern','d3d','gpu','samples']:(out/sub).mkdir(parents=True,exist_ok=True)
    names=generate(arch,out)
    import abcgen
    abcgen.generate(out)
    flags=['g++','-std=c++17','-O2','-static','-s','-Wall','-Wextra','-Wno-cast-function-type','-Wno-misleading-indentation','-D_WIN32_WINNT=0x0601','-I'+str(out),'-march='+('x86-64' if arch=='x64' else 'i686'),'-Wl,--no-insert-timestamp']
    dll=out/'local'/'opengl32.dll'
    if 'apponly' in sys.argv or 'full' in sys.argv:
        run(flags+['-O1','probe_app.cpp','-lopengl32','-lgdi32','-luser32','-o',str(out/'gpu'/'probe_app.exe')])
        shutil.copyfile(out/'gpu'/'probe_app.exe',out/'samples'/'probe_app.exe')
        if 'apponly' in sys.argv:return
    if 'refonly' in sys.argv or 'full' in sys.argv:
        run(flags+['-O1','probe_ref5.cpp','-lopengl32','-lgdi32','-luser32','-o',str(out/'native'/'probe_ref5.exe')])
        for sub in ['gpu','samples','local']:shutil.copyfile(out/'native'/'probe_ref5.exe',out/sub/'probe_ref5.exe')
        if 'refonly' in sys.argv:return
    if 'v5only' in sys.argv or 'full' in sys.argv:
        run(flags+['-O1','probe5.cpp','-lopengl32','-lgdi32','-luser32','-o',str(out/'gpu'/'probe5.exe')])
        shutil.copyfile(out/'gpu'/'probe5.exe',out/'samples'/'probe5.exe')
        if 'v5only' in sys.argv:return
    if 'capsonly' in sys.argv or 'full' in sys.argv:
        run(flags+['caps.cpp','-ld3d11','-o',str(out/'d3d'/'caps.exe')])
        (out/'d3d'/'caps.log').write_bytes(sp.check_output([str(out/'d3d'/'caps.exe')]))
        if 'capsonly' in sys.argv:return
    if 'v4only' in sys.argv or not set(sys.argv).intersection({'dllonly','gpuonly','probeonly','checkonly','nativeextra'}):
        run(flags+['-O1','probe4.cpp','-lopengl32','-lgdi32','-luser32','-o',str(out/'gpu'/'probe4.exe')])
        shutil.copyfile(out/'gpu'/'probe4.exe',out/'samples'/'probe4.exe')
        if 'v4only' in sys.argv:return
    if 'nativeextra' in sys.argv or not set(sys.argv).intersection({'dllonly','gpuonly','probeonly','checkonly'}):
        run(flags+['-O1','probeC.cpp','-lopengl32','-lgdi32','-luser32','-o',str(out/'native'/'probeC.exe')])
        for mode in ['local','gpu','samples']:shutil.copyfile(out/'native'/'probeC.exe',out/mode/'probeC.exe')
        if 'nativeextra' in sys.argv:return
    if 'probeonly' in sys.argv:
        run(flags+['-O1','probe3.cpp','-lopengl32','-lgdi32','-luser32','-o',str(out/'gpu'/'probe3.exe')])
        for sub in ['native','local','samples']:shutil.copyfile(out/'gpu'/'probe3.exe',out/sub/'probe3.exe')
        return
    if 'testonly' not in sys.argv:
        obj=out/'proxy.o'
        inputs=[Path('proxy.cpp'),*Path('.').glob('*.hpp'),*Path('.').glob('*.h'),Path('build.py')]
        if not obj.exists() or 'full' in sys.argv or any(x.stat().st_mtime>obj.stat().st_mtime for x in inputs):
            run(flags+['-c','proxy.cpp','-o',str(obj)])
        run(flags+['-O1','-shared',str(out/'proxy.o'),'dx.cpp',str(out/'forward.S'),str(out/'proxy.def'),'-ld3d11','-ld3dcompiler_47','-ldxgi','-lgdi32','-luser32','-o',str(dll)])
        if read(dll)!=names:raise RuntimeError('Exports differ')
        print('Verified all names and ordinals:',len(names),hashlib.sha256(dll.read_bytes()).hexdigest(),flush=True)
    shutil.copyfile(dll,out/'modern'/dll.name)
    shutil.copyfile(dll,out/'gpu'/dll.name)
    (out/'gpu'/'GL32-D3D11.enable').write_text('D3D11 hardware only, one backend per process.\n')
    shutil.copyfile(dll,out/'samples'/dll.name)
    shutil.copyfile(out/'gpu'/'GL32-D3D11.enable',out/'samples'/'GL32-D3D11.enable')
    (out/'samples'/'GL32-SSAA4.enable').write_text('Optional GPU sample grid 1/2/4/8 for selected FBOs. No hardware MSAA.\n')
    for sub in ['samples','gpu']:
        for f in Path('.').glob('case150.*'):shutil.copyfile(f,out/sub/f.name)
    if 'dllonly' in sys.argv:return
    if Path('check.cpp').exists():
        libs=['-lopengl32','-lgdi32','-luser32']
        for stem in ['common','sdlcheck','fencebench','intel62','feature62','feature63','limits63']:
            run(flags+['-O1',stem+'.cpp']+libs+['-o',str(out/'local'/(stem+'.exe'))])
        for sub in ['gpu','samples']:shutil.copyfile(out/'local'/'feature62.exe',out/sub/'feature62.exe')
        shutil.copyfile(out/'local'/'feature63.exe',out/'samples'/'feature63.exe')
        for sub in ['gpu','samples']:shutil.copyfile(out/'local'/'limits63.exe',out/sub/'limits63.exe')
        if not (out/'manifest.o').exists():run(['windres','win10.rc','-O','coff','-o',str(out/'manifest.o')])
        if Path('probe3.cpp').exists() and 'checkonly' not in sys.argv:
            run(flags+['-O1','probe3.cpp']+libs+['-o',str(out/'gpu'/'probe3.exe')])
            for sub in ['native','local','samples']:shutil.copyfile(out/'gpu'/'probe3.exe',out/sub/'probe3.exe')
        if Path('probe2.cpp').exists() and 'checkonly' not in sys.argv:
            run(flags+['probe2.cpp',str(out/'manifest.o')]+libs+['-o',str(out/'gpu'/'probe2.exe')])
            shutil.copyfile(out/'gpu'/'probe2.exe',out/'samples'/'probe2.exe')
        if 'gpuonly' in sys.argv:return
        run(flags+['check.cpp','-c','-o',str(out/'check.o')])
        run(flags+[str(out/'check.o')]+libs+['-o',str(out/'native'/'check.exe')])
        shutil.copyfile(out/'native'/'check.exe',out/'local'/'check.exe')
        run(['windres','win10.rc','-O','coff','-o',str(out/'manifest.o')])
        run(flags+[str(out/'check.o'),str(out/'manifest.o')]+libs+['-o',str(out/'modern'/'check.exe')])
        for sub in ['native','local','modern']:
            for f in Path('.').glob('case*.*'):shutil.copyfile(f,out/sub/f.name)
        if Path('d3d.cpp').exists() and ('testonly' not in sys.argv or not (out/'d3d'/'check-d3d.exe').exists()):
            run(flags+['d3d.cpp',str(out/'manifest.o'),'-ld3d11','-ld3dcompiler_47','-o',str(out/'d3d'/'check-d3d.exe')])
if __name__=='__main__':
    if struct.calcsize('P')!=8:raise SystemExit('Build with 64-bit Python')
    for arch in ('x64','x86'):
        if not {'x64','x86'}.intersection(sys.argv) or arch in sys.argv:build(arch)
