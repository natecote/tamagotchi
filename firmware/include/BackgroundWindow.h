#pragma once
#include <algorithm>
namespace forest {
constexpr int BG_CACHE_W=640;
inline int backgroundOrigin(int camera,int width) {
 return std::max(0,std::min(width-BG_CACHE_W,(camera/320)*320));
}
}
