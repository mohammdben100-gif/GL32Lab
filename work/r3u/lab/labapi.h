#pragma once
// Private diagnostic function discovered via wglGetProcAddress("gl32LabInspectV1").
struct LabStats {
    unsigned size,serial,translates,hits,lookups,failures,vaoChanges;
    unsigned instancing,framebuffer,vao;
    wchar_t systemDLL[MAX_PATH];
    char renderer[128];
};
using Inspect=BOOL (WINAPI*)(LabStats*);
