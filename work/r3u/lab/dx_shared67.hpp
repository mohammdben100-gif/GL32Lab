// Included inside namespace gpu once Context has been defined.
// Keep deleted storage while a different context or container still binds it.
// The name allocator is monotone and never recycles a pending name.
static bool holdsTexture67(const Context& k,U id){
 if(k.rb==id)return true;
 for(auto& v:k.texture)if(v.second==id)return true;
 for(auto& bank:k.units)for(auto& v:bank)if(v.second==id)return true;
 for(auto& v:k.fb)if(v.first&&v.second.uses(id))return true;
 return false;
}
static bool holdsBuffer67(const Context& k,U id){
 for(auto& v:k.binding)if(v.second==id)return true;
 for(auto& t:k.compat.clientStack)if((t.mask&GL_CLIENT_PIXEL_STORE_BIT)&&(t.packName==id||t.unpackName==id))return true;
 for(auto& v:k.arrays){
    if(v.second.element==id)return true;
    for(auto& a:v.second.a)if(a.buffer==id)return true;
 }
 for(auto& v:k.ubo)if(v.id==id)return true;
 for(auto& v:k.so)if(v.id==id)return true;
 return false;
}
void DeviceGroup67::collect(){
 for(auto it=deletedTextures.begin();it!=deletedTextures.end();){
    U n=*it;
    if(std::any_of(members.begin(),members.end(),[&](Context* k){return holdsTexture67(*k,n);})){++it;continue;}
    textures.erase(n);it=deletedTextures.erase(it);
 }
 for(auto it=deletedBuffers.begin();it!=deletedBuffers.end();){
    U n=*it;
    if(std::any_of(members.begin(),members.end(),[&](Context* k){return holdsBuffer67(*k,n);})||
       std::any_of(textures.begin(),textures.end(),[&](const auto& x){return x.second.buf==n;})){++it;continue;}
    buffers.erase(n);it=deletedBuffers.erase(it);
 }
 for(auto it=programs.begin();it!=programs.end();){
    if(!it->second.deleted||std::any_of(members.begin(),members.end(),[&](Context* k){return k->program==it->first;})){++it;continue;}
    it=programs.erase(it);
 }
 for(auto it=shaders.begin();it!=shaders.end();){
    bool held=!it->second.deleted;
    if(!held)for(auto& p:programs)for(auto& s:p.second.stages)if(s.second==it->first)held=true;
    if(held)++it;else it=shaders.erase(it);
 }
}
