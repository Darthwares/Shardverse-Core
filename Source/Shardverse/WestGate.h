#pragma once
#include <cmath>

namespace Gate {
// Centimetres from the market. Three ropes of five fishing floats.
inline constexpr double Rows[]={-1730.,-2150.,-2570.};
inline constexpr double Span=306.;
inline constexpr double LanternHeight=48.;
inline constexpr double Cord(double y){ return 408.+.00082*y*y; }
inline constexpr double Hanger(int slot){ return slot==0?52.:slot%2?32.:44.; }
inline constexpr double Center(int slot){ return Cord(slot*102.)-Hanger(slot)-LanternHeight*.5; }
inline constexpr bool Lost(int row,int slot){return row==2 && slot==0;}
inline bool Inside(double x,double y){ return x>=-2880 && x<=-1510 && std::abs(y)<=345; }
}
