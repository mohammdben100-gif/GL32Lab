// Offline differential check of the same uniform layout methods compiled into dx.cpp.
// Compute the expected offsets in 32-bit slots, without using GPU packing helpers.
#include "dx_context.hpp"
#include "glsl.hpp"
#include "dx_layout67.hpp"
using namespace gpu;
struct Shape67 {string type;int scalars,cols,rows;};
int main(){
    vector<Shape67> cases;
    for(string t:{"float","int","uint","bool"})cases.push_back({t,1,0,0});
    for(string t:{"vec","ivec","uvec","bvec"})for(int n=2;n<=4;n++)cases.push_back({t+std::to_string(n),n,0,0});
    for(int c=2;c<=4;c++)for(int r=2;r<=4;r++)
        cases.push_back({"mat"+std::to_string(c)+(r==c?"":"x"+std::to_string(r)),0,c,r});
    int count=0,errors=0;
    auto chk=[&](bool ok,const string& n){
        ++count;if(!ok&&++errors<10)printf("FAIL at %d %s\n",count,n.c_str());
    };
    for(auto& t:cases)for(bool row:{true,false})for(int n:{0,1,3})for(int lead:{1,2,3,4}){
        Layout67 l;
        Input field{t.type,"value",-1,n};field.row=row;
        Input pad{lead==1?"float":"vec"+std::to_string(lead),"head"};
        Input tail{"uint","tail"};
        auto& list=l.types["Packet"]={pad,field,tail};
        int words=t.scalars?t.scalars:(row?t.rows:t.cols)*4;
        int start=lead;
        int boundary=n||!t.scalars||words>2?4:words;
        while(start%boundary)++start;
        int width=n?n*(words<4?4:words):words;
        int end=start+width;
        int step=end+1;while(step%4)++step;
        Block5 b;
        b.roots={Input{"float","x"},Input{"Packet","p",-1,3},Input{"uint","y"}};
        b.roots[1].row=row;
        int size=0;
        if(!l.place(b.roots,size,row)){chk(false,"rejected "+t.type);continue;}
        chk(size==4*(4+step*3+1),"size "+t.type);
        chk(b.roots[1].span==4*step,"stride "+t.type);
        Layout67::reflect(b,b.roots,"",0);
        if(b.fields.size()!=11){chk(false,"field count");continue;}
        for(int j=0;j<3;j++){
            auto& value=b.fields[2+j*3];auto& last=b.fields[3+j*3];
            chk(value.name=="p["+std::to_string(j)+"].value","name");
            chk(value.slot==4*(4+step*j+start),"offset "+t.type);
            chk(value.row==(!t.scalars&&row),"order "+t.type);
            chk(value.span==4*(n&&words<4?4:words),"span "+t.type);
            chk(last.slot==4*(4+step*j+end),"tail "+t.type);
        }
    }
    for(int n:{4096,4097,2147483647}){
        Layout67 l;vector<Input> v={Input{"vec4","a",-1,n}};int end=0;
        chk(l.place(v,end,false)==(n==4096),"maximum block size");
    }
    for(string t:{"sampler2D","samplerBuffer","unknown"}){
        Layout67 l;vector<Input> v={Input{t,"bad"}};int end=0;
        chk(!l.place(v,end,false),"invalid field "+t);
    }
    printf("types=%u shapes=%u checks=%d errors=%d\n",unsigned(cases.size()),unsigned(cases.size())*24u,count,errors);
    return errors?1:0;
}
