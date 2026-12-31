static void APIENTRY GetIntegeri_v(E name,U i,I* out){
 if(name==GL_SAMPLE_MASK_VALUE){if(i)return error(GL_INVALID_VALUE);*out=I(ex().mask);return;}
 if(name==GL_DRAW_BUFFER||name==GL_COLOR_WRITEMASK||name==GL_BLEND){
 if(i>=U(current->maxDraw))return error(GL_INVALID_VALUE);
 if(name==GL_DRAW_BUFFER){*out=get(GL_DRAW_BUFFER0+i);return;}
 if(name==GL_BLEND)*out=ex().blend[i];else for(int k=0;k<4;k++)out[k]=ex().colors[i][k];return;}
 GLint64 val=0;if(queryBuffer(name,i,&val)){if(!current->error)*out=I(val);return;}
 error(GL_INVALID_ENUM);
}
static void APIENTRY GetBooleani_v(E name,U i,B* out){
 I a[4]{};bool was=current->error;GetIntegeri_v(name,i,a);if(current->error&&!was)return;
 for(int k=0;k<(name==GL_COLOR_WRITEMASK?4:1);++k)out[k]=a[k]!=0;
}
