#include "lab/window.hpp"
#include <cstdlib>
#include <cmath>
int main(int argc,char** argv){
    SetErrorMode(3);setbuf(stdout,nullptr);Window win;
    require(argc==2&&wglMakeCurrent(win.dc,win.rc),"bootstrap");
    const int k=atoi(argv[1]);require(k>=0&&k<=4,"variant");
    glViewport(0,0,96,96);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,96,0,96,-1,1);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();glPushMatrix();
    glTranslated(24,32,0);glScalef(2,3,1);
    double a[16]={};glGetDoublev(GL_MODELVIEW_MATRIX,a);
    require(a[0]==2&&a[5]==3&&a[12]==24&&a[13]==32,"affine modelview");
    glBegin(GL_QUADS);
    for(int j=0;j<4;j++){
        int x=(j==1||j==2)?20:0,y=j>=2?12:0;
        GLshort v[]={short(x),short(y),0};
        GLfloat f[]={float(x),float(y),0,1};
        GLubyte rgb[]={255,0,0,255};
        GLdouble col[]={1,0,0,1},pos[]={double(x),double(y),0};
        switch(k){
        case 0:glColor3ub(255,0,0);glVertex2i(x,y);break;
        case 1:glColor4ubv(rgb);glVertex3sv(v);break;
        case 2:glColor3dv(col);glVertex4fv(f);break;
        case 3:glColor3f(1,0,0);glVertex3dv(pos);break;
        case 4:glColor4d(1,0,0,1);glVertex2s(x,y);break;
        }
    }
    glEnd();glPopMatrix();glGetDoublev(GL_MODELVIEW_MATRIX,a);
    require(a[0]==1&&a[5]==1&&!a[12]&&!a[13]&&glGetError()==0,"stack restore");
    unsigned char rgba[96*96*4];glReadPixels(0,0,96,96,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
    require(glGetError()==0,"readback");
    int bad=0;for(int y=0;y<96;y++)for(int x=0;x<96;x++){
        auto p=rgba+4*(y*96+x);
        bool inside=x>=24&&x<64&&y>=32&&y<68;
        bad+=p[0]!=(inside?255:0)||p[1]!=0||p[2]!=0;
    }
    printf("variant=%d pixels=9216 bad=%d\n",k,bad);require(!bad,"combined transform and color");
    glPopMatrix();require(glGetError()==GL_STACK_UNDERFLOW&&glGetError()==0,"stack underflow");
    printf("PASS legacy80 %d\n",k);
}
