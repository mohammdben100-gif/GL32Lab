static void attribs(){
    auto verify=[](U x,U y,U z,U w){
        U expected[]={x,y,z,w},u[4];I s[4];
        GetVertexAttribIiv(1,GL_CURRENT_VERTEX_ATTRIB,s);GetVertexAttribIuiv(1,GL_CURRENT_VERTEX_ATTRIB,u);
        require(!memcmp(u,expected,16)&&!memcmp(s,expected,16),"integer attribute round-trip");
    };
    VertexAttribI1i(1,-7);verify(U(-7),U(0),U(0),U(1));
    {I a[]={-7};VertexAttribI1iv(1,a);verify(U(-7),U(0),U(0),U(1));}
    VertexAttribI1ui(1,0xf1234567u);verify(U(0xf1234567u),U(0),U(0),U(1));
    {U a[]={0xf1234567u};VertexAttribI1uiv(1,a);verify(U(0xf1234567u),U(0),U(0),U(1));}
    VertexAttribI2i(1,-7,6);verify(U(-7),U(6),U(0),U(1));
    {I a[]={-7,6};VertexAttribI2iv(1,a);verify(U(-7),U(6),U(0),U(1));}
    VertexAttribI2ui(1,0xf1234567u,4);verify(U(0xf1234567u),U(4),U(0),U(1));
    {U a[]={0xf1234567u,4};VertexAttribI2uiv(1,a);verify(U(0xf1234567u),U(4),U(0),U(1));}
    VertexAttribI3i(1,-7,6,-3);verify(U(-7),U(6),U(-3),U(1));
    {I a[]={-7,6,-3};VertexAttribI3iv(1,a);verify(U(-7),U(6),U(-3),U(1));}
    VertexAttribI3ui(1,0xf1234567u,4,9);verify(U(0xf1234567u),U(4),U(9),U(1));
    {U a[]={0xf1234567u,4,9};VertexAttribI3uiv(1,a);verify(U(0xf1234567u),U(4),U(9),U(1));}
    VertexAttribI4i(1,-7,6,-3,99);verify(U(-7),U(6),U(-3),U(99));
    {I a[]={-7,6,-3,99};VertexAttribI4iv(1,a);verify(U(-7),U(6),U(-3),U(99));}
    VertexAttribI4ui(1,0xf1234567u,4,9,99);verify(U(0xf1234567u),U(4),U(9),U(99));
    {U a[]={0xf1234567u,4,9,99};VertexAttribI4uiv(1,a);verify(U(0xf1234567u),U(4),U(9),U(99));}
    {GLbyte a[]={-7,6,-3,99};VertexAttribI4bv(1,a);verify(U(-7),U(6),U(-3),U(99));}
    {GLshort a[]={-7,6,-3,99};VertexAttribI4sv(1,a);verify(U(-7),U(6),U(-3),U(99));}
    {GLubyte a[]={213,4,9,99};VertexAttribI4ubv(1,a);verify(U(213),U(4),U(9),U(99));}
    {GLushort a[]={213,4,9,99};VertexAttribI4usv(1,a);verify(U(213),U(4),U(9),U(99));}
    ok("attribute setters");puts("integer_attribute_roundtrips=20");
}
