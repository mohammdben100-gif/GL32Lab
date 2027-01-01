from pathlib import Path
import os,shutil,subprocess as sp,sys,hashlib
root=Path(__file__).resolve().parent
os.chdir(root/'lab')
sys.path.insert(0,str(root/'lab'))
import build,abcgen
for arch in ['x86','x64']:
 if set(sys.argv).intersection({'x86','x64'}) and arch not in sys.argv:continue
 dbg='debug' in sys.argv
 b=Path('build')/(('debug-' if dbg else '')+arch)
 if 'branch95' in sys.argv:
    assert not dbg and 'stream' not in sys.argv and 'staged' in sys.argv
    b=Path('build')/('branch95-'+arch)
    b.mkdir(exist_ok=True,parents=True)
    shutil.copyfile(b.parent/(('proxy112-' if 'use112' in sys.argv else 'clean-')+arch)/'proxy.o',b/'proxy.o')
 if 'proxy112' in sys.argv:
    assert not dbg and 'staged' in sys.argv and 'dx' not in sys.argv
    b=Path('build')/('proxy112-'+arch)
    b.mkdir(exist_ok=True,parents=True)
    shutil.copyfile(b.parent/('clean-'+arch)/'dx.o',b/'dx.o')
 if 'rebuild' in sys.argv:
    b=Path('build')/('clean-'+b.name)
    assert (b/'dx.o').is_file() and all((b/'dx.o').stat().st_mtime_ns>src.stat().st_mtime_ns for src in Path('.').glob('dx*.*'))
 if 'stream' in sys.argv:
    b=Path('build')/('clean-'+b.name)
    assert (b/'proxy.o').exists()
 if 'warp68' in sys.argv:
    assert not dbg and 'stream' not in sys.argv and 'fresh' not in sys.argv
    b=Path('build')/('warp-'+arch)
    b.mkdir(exist_ok=True,parents=True)
    shutil.copyfile(b.parent/('clean-'+arch)/'proxy.o',b/'proxy.o')
    dst=root/'test'/'warp'/arch/'samples';dst.mkdir(exist_ok=True,parents=True)
    for f in (root/'test'/'bin'/arch/'samples').glob('*.exe'):
        shutil.copyfile(f,dst/f.name)
 if 'fresh' in sys.argv:
    b=Path('build')/('clean-'+b.name)
    assert not b.exists(), b
 if 'pool5' in sys.argv:
    o=b/'dx.o'
    b=Path('build')/('rc5-'+('debug-' if dbg else '')+arch)
    b.mkdir(exist_ok=True,parents=True)
    shutil.copyfile(o,b/'dx.o')
 b.mkdir(exist_ok=True,parents=True)
 env=os.environ.copy()
 kit=Path(os.getenv('DEV_'+arch.upper(),root.parent/arch/'w64devkit'/'bin')).resolve()
 env['PATH']=str(kit)+';'+env['PATH']
 flags=[kit/'g++.exe','-std=c++17','-O1','-static','-s','-Wall','-Wextra','-D_WIN32_WINNT=0x0601','-I'+str(b),'-march='+('i686' if arch=='x86' else 'x86-64'),'-Wl,--no-insert-timestamp']
 if 'validate68' in sys.argv:flags+=['-DGL32_VERIFY_UPLOAD']
 if 'warp68' in sys.argv:flags+=['-DGL32_WARP_TEST68']
 if 'trial68' in sys.argv:flags+=['-O0','-w']
 if 'timing138' in sys.argv:
    assert 'staged' in sys.argv and 'branch95' in sys.argv and 'trial68' not in sys.argv
    flags+=['-DGL32_TIMING138','-w']
 if dbg:flags.remove('-s');flags+=['-Og','-g1','-D_DEBUG','-D_GLIBCXX_ASSERTIONS']
 def run(*a):
    print(arch,a[-1],flush=True)
    sp.run(flags+list(a),env=env,check=True)
 def install(f,subs=['local']):
    for sub in subs:
        if 'warp68' in sys.argv and sub!='samples':continue
        dest=root/'test'/('warp' if 'warp68' in sys.argv else 'debug' if dbg else 'bin')/arch/sub;dest.mkdir(exist_ok=True,parents=True)
        shutil.copyfile(f,dest/f.name)
        if sub in ('samples','gpu'):
            (dest/'GL32-D3D11.enable').touch()
            if sub=='samples':(dest/'GL32-SSAA4.enable').touch()
 names=build.generate(arch,b)
 abcgen.generate(b)
 if 'qualify90' in sys.argv:
    run('../qualify90.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'qualify90.exe')
    install(b/'qualify90.exe',['local','samples'])
 if 'query91' in sys.argv:
    run('../query91.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'query91.exe')
    install(b/'query91.exe',['local','samples'])
 if 'volume93' in sys.argv:
    run('../volume93.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'volume93.exe')
    install(b/'volume93.exe',['local','samples'])
 if 'stress94' in sys.argv:
    run('../stress94.cpp','-lopengl32','-lgdi32','-luser32','-lpsapi','-o',b/'stress94.exe')
    install(b/'stress94.exe',['local','samples'])
 if 'helper95' in sys.argv:
    run('../helper95.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'helper95.exe')
    install(b/'helper95.exe',['local','samples'])
 if 'profile96' in sys.argv:
    run('../profile96.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'profile96.exe')
    install(b/'profile96.exe',['local','samples'])
 if 'depth97' in sys.argv:
    run('../depth97.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'depth97.exe')
    install(b/'depth97.exe',['local','samples'])
 if 'input98' in sys.argv:
    run('../input98.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'input98.exe')
    install(b/'input98.exe',['local','samples'])
 if 'probe98' in sys.argv:
    run('../probe98.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'probe98.exe')
    install(b/'probe98.exe',['local','samples'])
 if 'coord100' in sys.argv:
    run('../coord100.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'coord100.exe')
    install(b/'coord100.exe',['local','samples'])
 if 'stage101' in sys.argv:
    run('../stage101.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'stage101.exe')
    install(b/'stage101.exe',['local','samples'])
 if 'deriv103' in sys.argv:
    run('../deriv103.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'deriv103.exe')
    install(b/'deriv103.exe',['local','samples'])
 if 'write104' in sys.argv:
    run('../write104.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'write104.exe')
    install(b/'write104.exe',['local','samples'])
 if 'range104' in sys.argv:
    run('../range104.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'range104.exe')
    install(b/'range104.exe',['local','samples'])
 if 'clamp105' in sys.argv:
    run('../clamp105.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'clamp105.exe')
    install(b/'clamp105.exe',['local','samples'])
 if 'wait106' in sys.argv:
    run('../wait106.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'wait106.exe')
    install(b/'wait106.exe',['local','samples'])
 if 'surface107' in sys.argv:
    run('../surface107.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'surface107.exe')
    install(b/'surface107.exe',['local','samples'])
 if 'array108' in sys.argv:
    run('../array108.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'array108.exe')
    install(b/'array108.exe',['local','samples'])
 if 'cube108' in sys.argv:
    run('../cube108.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'cube108.exe')
    install(b/'cube108.exe',['local','samples'])
 if 'flat109' in sys.argv:
    run('../flat109.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'flat109.exe')
    install(b/'flat109.exe',['local','samples'])
 if 'interval110' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../interval110.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'interval110.exe')
    install(b/'interval110.exe',['local','samples'])
 if 'lookup112' in sys.argv:
    run('../lookup112.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'lookup112.exe')
    install(b/'lookup112.exe',['local','samples'])
 if 'scalar113' in sys.argv:
    run('../scalar113.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'scalar113.exe')
    install(b/'scalar113.exe',['local','samples'])
 if 'scalar115' in sys.argv:
    run('../scalar115.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'scalar115.exe')
    install(b/'scalar115.exe',['local','samples'])
 if 'pack116' in sys.argv:
    run('../pack116.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'pack116.exe')
    install(b/'pack116.exe',['local','samples'])
 if 'feedback117' in sys.argv:
    run('../feedback117.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'feedback117.exe')
    install(b/'feedback117.exe',['local','samples'])
 if 'drawable118' in sys.argv:
    run('../drawable118.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'drawable118.exe')
    install(b/'drawable118.exe',['local','samples'])
 if 'outputs119' in sys.argv:
    run('../outputs119.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'outputs119.exe')
    install(b/'outputs119.exe',['local','samples'])
 if 'mrt121' in sys.argv:
    run('../mrt121.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'mrt121.exe')
    install(b/'mrt121.exe',['local','samples'])
 if 'window123' in sys.argv:
    run('../window123.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'window123.exe')
    install(b/'window123.exe',['local','samples'])
 if 'flags125' in sys.argv:
    run('../flags125.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'flags125.exe')
    install(b/'flags125.exe',['local','samples'])
 if 'sdl129' in sys.argv:
    run('../sdl129.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'sdl129.exe')
    install(b/'sdl129.exe',['local','samples'])
 if 'frag126' in sys.argv:
    run('../frag126.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'frag126.exe')
    install(b/'frag126.exe',['local','samples'])
 if 'objects130' in sys.argv:
    run('../objects130.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'objects130.exe')
    install(b/'objects130.exe',['local','samples'])
 if 'ubo131' in sys.argv:
    run('../ubo131.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'ubo131.exe')
    install(b/'ubo131.exe',['local','samples'])
 if 'color132' in sys.argv:
    run('../color132.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'color132.exe')
    install(b/'color132.exe',['local','samples'])
 if 'stream133' in sys.argv:
    run('../stream133.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'stream133.exe')
    install(b/'stream133.exe',['local','samples'])
 if 'consume134' in sys.argv:
    run('../consume134.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'consume134.exe')
    install(b/'consume134.exe',['local','samples'])
 if 'offset136' in sys.argv:
    run('../offset136.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'offset136.exe')
    install(b/'offset136.exe',['local','samples'])
 if 'measure137' in sys.argv:
    run('../measure137.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'measure137.exe')
    install(b/'measure137.exe',['local','samples'])
 if 'clock138' in sys.argv:
    run('../clock138.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'clock138.exe')
    install(b/'clock138.exe',['local','samples'])
 if 'offset139' in sys.argv:
    run('../offset139.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'offset139.exe')
    install(b/'offset139.exe',['local','samples'])
 if 'unpack140' in sys.argv:
    run('../unpack140.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'unpack140.exe')
    install(b/'unpack140.exe',['local','samples'])
 if 'pixel141' in sys.argv:
    run('../pixel141.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'pixel141.exe')
    install(b/'pixel141.exe',['local','samples'])
 if 'arithmetic143' in sys.argv:
    run('../arithmetic143.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'arithmetic143.exe')
    install(b/'arithmetic143.exe',['local','samples'])
 if 'matrix144' in sys.argv:
    run('../matrix144.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'matrix144.exe')
    install(b/'matrix144.exe',['local','samples'])
 if 'buffer146' in sys.argv:
    run('../buffer146.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'buffer146.exe')
    install(b/'buffer146.exe',['local','samples'])
 if 'bind150' in sys.argv:
    run('../bind150.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'bind150.exe')
    install(b/'bind150.exe',['local','samples'])
 if 'handoff148' in sys.argv:
    run('../handoff148.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'handoff148.exe')
    install(b/'handoff148.exe',['local','samples'])
 if 'views147' in sys.argv:
    run('../views147.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'views147.exe')
    install(b/'views147.exe',['local','samples'])
 if 'point89' in sys.argv:
    run('../point89.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'point89.exe')
    install(b/'point89.exe',['local','samples'])
 if 'point88' in sys.argv:
    run('../point88.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'point88.exe')
    install(b/'point88.exe',['local','samples'])
 if 'point81' in sys.argv:
    run('../point81.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'point81.exe')
    install(b/'point81.exe',['local','samples'])
 if 'mixed82' in sys.argv:
    run('../mixed82.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'mixed82.exe')
    install(b/'mixed82.exe',['local','samples'])
 if 'wgl83' in sys.argv:
    run('../wgl83.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'wgl83.exe')
    install(b/'wgl83.exe',['local','samples'])
 if 'map163' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../map163.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'map163.exe')
    install(b/'map163.exe',['local','samples'])
 if 'coverage177' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../coverage177.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'coverage177.exe')
    install(b/'coverage177.exe',['local','samples'])
 if 'raster176' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../raster176.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'raster176.exe')
    install(b/'raster176.exe',['local','samples'])
 if 'query175' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../query175.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'query175.exe')
    install(b/'query175.exe',['local','samples'])
 if 'edge174' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../edge174.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'edge174.exe')
    install(b/'edge174.exe',['local','samples'])
 if 'params173' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../params173.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'params173.exe')
    install(b/'params173.exe',['local','samples'])
 if 'measure172' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../measure172.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'measure172.exe')
    install(b/'measure172.exe',['local','samples'])
 if 'targets171' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../targets171.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'targets171.exe')
    install(b/'targets171.exe',['local','samples'])
 if 'objects170' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../objects170.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'objects170.exe')
    install(b/'objects170.exe',['local','samples'])
 if 'uniforms169' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../uniforms169.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'uniforms169.exe')
    install(b/'uniforms169.exe',['local','samples'])
 if 'packed168' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../packed168.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'packed168.exe')
    install(b/'packed168.exe',['local','samples'])
 if 'fetch167' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../fetch167.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'fetch167.exe')
    install(b/'fetch167.exe',['local','samples'])
 if 'diag167' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../diag167.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'diag167.exe')
    install(b/'diag167.exe',['local','samples'])
 if 'slots167' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../slots167.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'slots167.exe')
    install(b/'slots167.exe',['local','samples'])
 if 'value166' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../value166.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'value166.exe')
    install(b/'value166.exe',['local','samples'])
 if 'attrib165' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../attrib165.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'attrib165.exe')
    install(b/'attrib165.exe',['local','samples'])
 if 'topology164' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../topology164.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'topology164.exe')
    install(b/'topology164.exe',['local','samples'])
 if 'indices163' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../indices163.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'indices163.exe')
    install(b/'indices163.exe',['local','samples'])
 if 'depth162' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../depth162.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'depth162.exe')
    install(b/'depth162.exe',['local','samples'])
 if 'cube161' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../cube161.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'cube161.exe')
    install(b/'cube161.exe',['local','samples'])
 if 'mip160' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../mip160.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'mip160.exe')
    install(b/'mip160.exe',['local','samples'])
 if 'read159' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../read159.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'read159.exe')
    install(b/'read159.exe',['local','samples'])
 if 'rgtc158' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../rgtc158.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'rgtc158.exe')
    install(b/'rgtc158.exe',['local','samples'])
 if 'blend157' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../blend157.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'blend157.exe')
    install(b/'blend157.exe',['local','samples'])
 if 'column156' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../column156.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'column156.exe')
    install(b/'column156.exe',['local','samples'])
 if 'param155' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../param155.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'param155.exe')
    install(b/'param155.exe',['local','samples'])
 if 'proxy153' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../proxy153.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'proxy153.exe')
    install(b/'proxy153.exe',['local','samples'])
 if 'mscolor152' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../mscolor152.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'mscolor152.exe')
    install(b/'mscolor152.exe',['local','samples'])
 if 'present151' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../present151.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'present151.exe')
    install(b/'present151.exe',['local','samples'])
 if 'glfw84' in sys.argv:
    run('-I'+str(root.parent/'testglfw6/glfw-3.4/include'),'../glfw84.cpp',root.parent/'lab6/build'/arch/'win32lib/win32glfw.a','-lshell32','-lopengl32','-lgdi32','-luser32','-o',b/'glfw84.exe')
    install(b/'glfw84.exe',['local','samples'])
 if 'sampler85' in sys.argv:
    run('../sampler85.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'sampler85.exe')
    install(b/'sampler85.exe',['local','samples'])
 if 'integer86' in sys.argv:
    run('../integer86.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'integer86.exe')
    install(b/'integer86.exe',['local','samples'])
 if 'limits87' in sys.argv:
    run('../limits87.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'limits87.exe')
    install(b/'limits87.exe',['local','samples'])
 if 'legacy80' in sys.argv:
    run('../legacy80.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'legacy80.exe')
    install(b/'legacy80.exe',['local','samples'])
 if 'geometry79' in sys.argv:
    run('../geometry79.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'geometry79.exe')
    install(b/'geometry79.exe',['local','samples'])
 if 'wgl78' in sys.argv:
    run('../wgl78.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'wgl78.exe')
    install(b/'wgl78.exe',['local','samples'])
 if 'aggregate77' in sys.argv:
    run('../aggregate77.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'aggregate77.exe')
    install(b/'aggregate77.exe',['local','samples'])
 if 'mip76' in sys.argv:
    run('../mip76.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'mip76.exe')
    install(b/'mip76.exe',['local','samples'])
 if 'planes75' in sys.argv:
    run('../planes75.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'planes75.exe')
    install(b/'planes75.exe',['local','samples'])
 if 'interp73' in sys.argv:
    run('../interp73.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'interp73.exe')
    install(b/'interp73.exe',['local','samples'])
 if 'overload73' in sys.argv:
    run('../overload73.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'overload73.exe')
    install(b/'overload73.exe',['local','samples'])
 for test in ('shadow72','shape71','image70','clear70','original68','window69','uniform68','resource68','sync68','clip68','capture68','ds68','msblit67','surface67','share67','expression67','tf67','gs67','integers67','rgba67','out67','volume67','indexed67','shader67','stages67','sample67'):
    if test in sys.argv:
        run(test+'.cpp','-lopengl32','-lgdi32','-luser32','-o',b/(test+'.exe'))
        install(b/(test+'.exe'),['local','samples'])
 if 'emit66' in sys.argv:
    run('emit66.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'emit66.exe')
    install(b/'emit66.exe',['samples'])
 if 'deep66' in sys.argv:
    run('deep66.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'deep66.exe')
    install(b/'deep66.exe',['samples'])
 if 'axis66' in sys.argv:
    run('axis66.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'axis66.exe')
    install(b/'axis66.exe',['samples'])
 if 'position66' in sys.argv:
    run('position66.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'position66.exe')
    install(b/'position66.exe',['samples'])
 if 'driver66' in sys.argv:
    run('driver66.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'driver66.exe')
    install(b/'driver66.exe',['samples'])
 if 'maps' in sys.argv:
    run('map65.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'map65.exe')
    install(b/'map65.exe',['native','local','samples'])
 for stem in ['bounds66','context65','unit65','trial65','ms65','format65','typed65','offscreen65']:
    if stem in sys.argv:
        run(stem+'.cpp','-lopengl32','-lgdi32','-luser32','-o',b/(stem+'.exe'))
        install(b/(stem+'.exe'),['local','samples'])
        if 'before' in sys.argv:
            for mode in ['local','samples']:shutil.copy(b/(stem+'.exe'),root/'baseline'/arch/mode/(stem+'.exe'))
 if 'repeat' in sys.argv:
    run('repeat65.cpp','-lopengl32','-lgdi32','-luser32','-lpsapi','-o',b/'repeat65.exe')
    install(b/'repeat65.exe',['local','samples'])
 if 'stress' in sys.argv:
    run('stress65.cpp','-lopengl32','-lgdi32','-luser32','-lpsapi','-o',b/'stress65.exe')
    install(b/'stress65.exe',['local','samples'])
 if 'extended' in sys.argv:
    for stem in ['probe4','probe5']:
        run(stem+'.cpp','-lopengl32','-lgdi32','-luser32','-o',b/(stem+'.exe'))
        install(b/(stem+'.exe'),['samples'])
 if 'inventory' in sys.argv:
    for stem in ['probe3','feature62','common','intel62','probe_latency']:
        if stem!='probe3' and 'inventoryonly' in sys.argv:continue
        run(stem+'.cpp','-lopengl32','-lgdi32','-luser32','-o',b/(stem+'.exe'))
        install(b/(stem+'.exe'),['local','samples'])
 if 'limits' in sys.argv:
    run('limits63.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'limits63.exe')
    install(b/'limits63.exe',['gpu','samples'])
 if '63' in sys.argv:
    run('feature63.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'feature63.exe')
    install(b/'feature63.exe',['samples'])
 if 'dx' in sys.argv:run('-c','dx.cpp','-o',b/'dx.o')
 if 'probe' in sys.argv:
    run('feature62.cpp','-lopengl32','-lgdi32','-luser32','-o',b/'feature62.exe')
    install(b/'feature62.exe',['gpu','samples','local'])
 for stem in ['check','common','sdlcheck','fencebench','intel62','native64']:
    if stem in sys.argv:
        run(stem+'.cpp','-lopengl32','-lgdi32','-luser32','-o',b/(stem+'.exe'))
        install(b/(stem+'.exe'),['local','native'] if stem=='check' else ['local','samples'] if stem=='native64' else ['local'])
 if {'dll','link'}.intersection(sys.argv):
    if 'dll' in sys.argv:run('-O0' if 'fast' in sys.argv else '-Og' if dbg else '-O2','-c','proxy.cpp','-o',b/'proxy.o')
    f=b/'opengl32.dll'
    run('-shared',b/'proxy.o',b/'dx.o',b/'forward.S',b/'proxy.def','-ld3d11','-ld3dcompiler_47','-ldxgi','-lgdi32','-luser32','-o',f)
    assert build.read(f)==names
    print('exports',len(names),hashlib.sha256(f.read_bytes()).hexdigest())
    if 'preflight' in sys.argv:
        dest=root/'runs'/'preflight'/arch
        dest.mkdir(exist_ok=True,parents=True)
        shutil.copyfile(f,dest/f.name)
        shutil.copyfile(root/'test/bin'/arch/'local/repeat65.exe',dest/'repeat65.exe')
        with (dest/'repeat.log').open('wb') as stream:sp.run([dest/'repeat65.exe'],cwd=dest,stdout=stream,stderr=sp.STDOUT,timeout=90,check=True)
    elif 'staged' not in sys.argv:install(f,['local','gpu','samples','modern'])
    if 'exercise' in sys.argv:
        with (root/(arch+'-trial.log')).open('wb') as log:
            sp.run([sys.executable,'-X','utf8','cases63.py','trial-'+arch,arch],cwd=root,stdout=log,stderr=sp.STDOUT)
