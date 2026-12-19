#include "wb_geometry.h"

#include <cstdio>

struct Point { int x,y; };
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr,"Failed at %d: %s\n",__LINE__,#expr); return 1; } } while(false)

int main() {
    using namespace nm::wb;
    auto box = Box(Point{85,65},Point{15,35});
    CHECK(box.Contains(15,35));
    CHECK(box.Covers({25,36,70,60}));
    CHECK(!box.Covers({14,35,70,60}));
    for (bool ellipse : {true,false}) {
        CHECK(!HitBox(box,50,50,ellipse,false,3));
        CHECK(HitBox(box,50,50,ellipse,true,3));
        CHECK(HitBox(box,84,50,ellipse,false,3));
        CHECK(!HitBox(box,90,50,ellipse,true,3));
    }
    CHECK(!HitBox(box,15,35,true,true,2));
    CHECK(HitBox(box,15,35,false,false,2));
    CHECK(HitBox({20,20,22,22},21,21,true,false,3));
    Point a{4,4}, b{20,20};
    CHECK(HitSegment(a,b,Point{11,12},2));
    CHECK(!HitSegment(a,b,Point{4,20},2));
    CHECK(!HitSegment(b,a,Point{24,24},2));
    CHECK(HitSegment(a,a,Point{4,5},2));
    CHECK(!HitSegment(a,a,Point{4,11},2));
    return 0;
}
