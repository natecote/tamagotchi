#pragma once
#include <stdlib.h>
namespace forest {
struct Landing {int x,y,left,top,width,height;};
constexpr Landing LANDINGS[]={{280,106,238,102,84,44},{770,113,724,109,92,37},{950,111,895,97,110,49},{1140,91,1102,88,76,58}};
inline const Landing* landingAt(int x,int y) {
 for(const auto& p:LANDINGS)if(x>=p.left-6 && x<=p.left+p.width+6 && y>=p.y-12 && y<=146)return &p;
 return nullptr;
}
}
