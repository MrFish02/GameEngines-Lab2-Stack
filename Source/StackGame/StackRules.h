#pragma once
#include <algorithm>
#include <cmath>
// One-dimensional intersection, shared by both horizontal axes.
struct StackCut {
 double center, width, wasteCenter, wasteWidth; bool perfect, miss;
};
inline StackCut Cut(double previous,double moving,double width,double tolerance=7.35) {
 const double d=moving-previous;
 if(std::abs(d)<=tolerance && width-std::abs(d)>5.25) return {previous,width,0,0,true,false};
 const double a=std::max(previous-width/2,moving-width/2), b=std::min(previous+width/2,moving+width/2);
 if(b<=a || b-a<=5.25) return {moving,0,moving,width,false,true};
 const double cut=width-(b-a), edge=d>0?moving+width/2:moving-width/2;
 return {(a+b)/2,b-a,edge-(d>0?1:-1)*cut/2,cut,false,false};
}