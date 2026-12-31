#pragma once
static void oldValue(const char* n,E what,int width){
    F values[4]={};glGetFloatv(what,values);ok(n);
    for(int i=0;i<width;i++)require(fabs(values[i]-1)<.00001,n);
    if(what==GL_CURRENT_TEXTURE_COORDS)for(int i=width;i<4;i++)require(values[i]==(i==3),n);
    pass(n,"fixed-function attribute readback");
}
static void oldTexture(){
#include "legacycoords.inc"
    U id=0;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    BYTE data[]={200,40,60,255,14,224,44,255};
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,2,1,0,GL_RGBA,GL_UNSIGNED_BYTE,data);
    glEnable(GL_TEXTURE_2D);glTexEnvf(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_ADD);
    I mode=0;glGetTexEnviv(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,&mode);require(mode==GL_ADD,"env add");
    I replace=GL_REPLACE;glTexEnviv(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,&replace);F actual=0;
    glGetTexEnvfv(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,&actual);require(actual==GL_REPLACE,"env replace");
    glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);glColor4f(.5f,1,1,1);
    glBegin(GL_QUADS);
    glTexCoord2f(0,0);glVertex2f(-1,-1);glTexCoord2f(1,0);glVertex2f(1,-1);
    glTexCoord2f(1,1);glVertex2f(1,1);glTexCoord2f(0,1);glVertex2f(-1,1);glEnd();
    pixel(16,32,200,40,60);pixel(72,32,14,224,44);
    F modeF=GL_MODULATE;glTexEnvfv(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,&modeF);glTexCoord2f(.25f,.5f);glRectf(-1,-1,1,1);pixel(32,32,100,40,60);
    glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);glDisable(GL_TEXTURE_2D);glDeleteTextures(1,&id);
    glEnable(GL_COLOR_SUM);glColor4f(0,.25f,0,1);
    GL(SECONDARYCOLOR3F)("glSecondaryColor3f")(.25f,0,.5f);glRectf(-1,-1,1,1);pixel(45,45,64,64,128);
    glDisable(GL_COLOR_SUM);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.5f);
    glColor4f(1,0,0,.25f);glRectf(-1,-1,1,1);pixel(45,45,64,64,128);
    glDisable(GL_ALPHA_TEST);
    glFogi(GL_FOG_MODE,GL_LINEAR);glFogf(GL_FOG_START,0);I end=1;glFogiv(GL_FOG_END,&end);
    F blue[]={0,0,1,1};glFogfv(GL_FOG_COLOR,blue);
    glFogi(GL_FOG_COORD_SRC,GL_FOG_COORD);GL(FOGCOORDF)("glFogCoordf")(.5f);
    glEnable(GL_FOG);glColor4f(1,0,0,1);glRectf(-1,-1,1,1);pixel(40,40,128,0,128);glDisable(GL_FOG);
    ok("compatibility pipeline");
    for(auto n:{"glTexEnvf","glTexEnvfv","glTexEnvi","glTexEnviv","glGetTexEnvfv","glGetTexEnviv","glAlphaFunc","glFogf","glFogfv","glFogi","glFogiv"})pass(n,"fixed texture, alpha rejection, secondary color, 50 percent linear fog");
    puts("legacy_appearance=PASS");
}
