#pragma once
#include <string> 

namespace SF {

struct UIWindowData {
    int x = 0;
    int y = 0;
    int w = 600;
    int h = 400;
    int z = 0;

    int drag_offset_x = 0;
    int drag_offset_y = 0; 

    std::string title = "";

};   



} // namespace SF
