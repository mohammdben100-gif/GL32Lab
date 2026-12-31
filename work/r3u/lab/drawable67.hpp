#pragma once
// Older ICDs cannot move a physical RC between different window surfaces.
// Keep a private translated RC tied to its original DC. Save the actual back
// buffer when switching drawables of identical format and size. The GL state
// and all named objects remain in the original rendering context.
struct Planes67 {
    GLsizei w=0,h=0;
    std::vector<GLuint> data;
};
struct Drawable67 {
    HDC home=nullptr,logical=nullptr;
    HWND origin=nullptr;
    std::unordered_map<HWND,Planes67> stores;
};
