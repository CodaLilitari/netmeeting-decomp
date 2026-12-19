#pragma once

#include <algorithm>
#include <cmath>

// 3.01 nmwhiteb.chm, conf_wb_move.htm and conf_wb_eraser.htm.
// Object picking is reconstructed. Only the outline of an unfilled shape
// should intercept a click. All coordinates are in the scrolled document.
namespace nm::wb {

struct Bounds {
    int left, top, right, bottom;
    bool Covers(const Bounds &other) const {
        return left<=other.left && top<=other.top && right>=other.right && bottom>=other.bottom;
    }
    bool Contains(int x, int y, int pad=0) const {
        return x>=left-pad && x<=right+pad && y>=top-pad && y<=bottom+pad;
    }
};

template<class Point>
Bounds Box(Point a, Point b) {
    return {int((std::min)(a.x,b.x)),int((std::min)(a.y,b.y)),
            int((std::max)(a.x,b.x)),int((std::max)(a.y,b.y))};
}

template<class Point>
bool HitSegment(Point a, Point b, Point p, int tolerance) {
    double dx = b.x-a.x, dy = b.y-a.y;
    double length2 = dx*dx + dy*dy;
    double t = length2 ? ((p.x-a.x)*dx+(p.y-a.y)*dy)/length2 : 0;
    t = std::clamp(t,0.0,1.0);
    double x = p.x-a.x-t*dx, y = p.y-a.y-t*dy;
    return x*x+y*y <= tolerance*tolerance;
}

inline bool HitBox(Bounds box, int x, int y, bool ellipse, bool filled, int tolerance) {
    if (!box.Contains(x,y,tolerance)) return false;
    if (!ellipse) return filled || !box.Contains(x,y,-tolerance-1);
    double rx = (box.right-box.left)*0.5, ry = (box.bottom-box.top)*0.5;
    auto inside = [&](int pad) {
        if (rx+pad<=0 || ry+pad<=0) return false;
        double nx = (x-box.left-rx)/(rx+pad), ny = (y-box.top-ry)/(ry+pad);
        return nx*nx+ny*ny <= 1.0;
    };
    return inside(tolerance) && (filled || !inside(-tolerance));
}

} // namespace nm::wb
