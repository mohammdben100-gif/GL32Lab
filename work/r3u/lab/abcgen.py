import csv,re
from pathlib import Path
def generate(out):
    with open("abc.csv",newline="") as f:rows=list(csv.DictReader(f))
    assert len(rows)==len(set(r['command'] for r in rows))==666
    counts=[sum(r['group']==g for r in rows) for g in 'ABC']
    assert counts==[121,195,350]
    assert len(rows)==666 and all((row['group']=='C')==(i>=316) for i,row in enumerate(rows))
    (out/'inventory.inc').write_text(''.join('{"%s",%s},\n'%(r['command'],r['legacy']) for r in rows))
    proto=[]
    for r in rows:
        n=r['command']
        if r['group']=='A':
            t=r['prototype'].replace('APIENTRY '+n,'(APIENTRY *)').strip(';')
            proto.append('static_assert(std::is_same_v<'+t+', PFN'+n.upper()+'PROC>,"'+n+' ABI");')
    proto.append('static_assert(sizeof(GLsync)==sizeof(void*) && sizeof(GLintptr)==sizeof(void*) && sizeof(GLsizeiptr)==sizeof(void*) && sizeof(GLuint64)==8 && sizeof(GLint64)==8);')
    (out/'abi.inc').write_text('\n'.join(proto)+'\n')
    tests=[]
    for r in rows:
        n=r['command']
        m=re.fullmatch('glUniformMatrix([234])(?:x([234]))?fv',n)
        if not m:continue
        col=int(m[1]);row=int(m[2] or m[1]);t='mat'+n[15:-2]
        assert t.startswith('mat') and t[3].isdigit(),(n,t)
        tests.append(f'matrixCase("{n}","{t}",{col},{row},proc<PFN{n.upper()}PROC>("{n}"));')
    (out/'matrix.inc').write_text('\n'.join(tests)+'\n')
    types={'b':'GLbyte','s':'GLshort','d':'GLdouble','f':'GLfloat','i':'GLint','ub':'GLubyte','us':'GLushort','ui':'GLuint'}
    cases=[]
    for r in rows:
        n=r['command']
        m=re.fullmatch('glVertexAttrib([1-4])(N?)(u?[bdsif])(v?)',n)
        if not m:continue
        width=int(m[1]);t=types[m[3]]
        val='std::numeric_limits<'+t+'>::max()' if m[2] else '1'
        args='a' if m[4] else ','.join('a[%d]'%j for j in range(width))
        cases.append('{'+t+' a[4]={'+','.join([val]*4)+'};proc<PFN'+n.upper()+'PROC>("'+n+'")(5,'+args+');attrTest("'+n+'",'+str(width)+');}')
    (out/'attributes.inc').write_text('\n'.join(cases)+'\n')
    (out/'typed11.inc').write_text('\n'.join('static_assert(std::is_same_v<decltype(&d'+n[2:]+'),decltype(&::'+n+')>,"'+n+' ABI");' for n in re.findall(r'{"(gl\w+)",\(PROC\)Checked', (out/'routes.inc').read_text()) if n in {r['command'] for r in rows if r['legacy']=='1'}))
    legacy=[]
    for item in rows:
        n=item['command'];m=re.fullmatch('gl(Color|Rect|Vertex)([234]?)(u?[bdsif])(v?)',n)
        if not m:continue
        kind=m[1];t=types[m[3]];size=int(m[2] or 4)
        if kind=='Color':
            value='1' if m[3] in ('d','f') else 'std::numeric_limits<'+t+'>::max()'
            args='a' if m[4] else ','.join('a[%d]'%i for i in range(size))
            legacy.append('{glColor4f(0,0,0,0);'+t+' a[4]={'+','.join([value]*4)+'};'+n+'('+args+');legacyColor("'+n+'");}')
        elif kind=='Vertex':
            args='a' if m[4] else ','.join('a[%d]'%i for i in range(size))
            legacy.append('{glClear(GL_COLOR_BUFFER_BIT);glBegin(GL_TRIANGLES);'+t+' b[3][4]={{-1,-1,0,1},{1,-1,0,1},{0,1,0,1}};for(auto& a:b)'+n+'('+args+');glEnd();legacyPixel("'+n+'");}')
        else:
            body=t+' a[]={-1,-1}, b[]={1,1};'+n+'(a,b);' if m[4] else n+'(-1,-1,1,1);'
            legacy.append('{glClear(GL_COLOR_BUFFER_BIT);'+body+'legacyPixel("'+n+'");}')
    (out/'legacytests.inc').write_text('\n'.join(legacy)+'\n')
