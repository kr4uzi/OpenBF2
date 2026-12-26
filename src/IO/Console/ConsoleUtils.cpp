/* RECON: partial 33:4533 */ #line 1 "IO/Console/ConsoleUtils.cpp"
 
#include <iostream>
#include "ConsoleUtils.h"

namespace dice { namespace hfe { namespace io {

static int stub_0(int*) /* RECON: stub */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; stub_0(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_0(a); } return x+y+z; }  
float console_mathExprF(float lhs, const std::string& operation, float rhs)
{
    if (operation == "+" || operation == "add") return lhs + rhs;
    if (operation == "-" || operation == "sub") return lhs - rhs;
    if (operation == "*" || operation == "mul") return lhs * rhs;
    if (operation == "/" || operation == "div") return lhs / rhs;
    return 0.0f;
}

 
int console_mathExprI(int lhs, const std::string& operation, int rhs)
{
    if (operation == "+" || operation == "add") return lhs + rhs;
    if (operation == "-" || operation == "sub") return lhs - rhs;
    if (operation == "*" || operation == "mul") return lhs * rhs;
    if (operation == "/" || operation == "div") return lhs / rhs;
    return 0;
}

 
Vec2 console_mathExprV2(Vec2 lhs, const std::string& operation, Vec2 rhs)
/* RECON: different 33:57480 */ {
    if (operation == "+" || operation == "add")
    {
        Vec2 result(rhs.x + lhs.x, rhs.y + lhs.y);
        return result;
    }
    if (operation == "-" || operation == "sub")
    {
        Vec2 result(lhs.x - rhs.x, lhs.y - rhs.y);
        return result;
    }
    Vec2 result(0.0f, 0.0f);
    return result;
}

 
Vec3 console_mathExprV3(Vec3 lhs, const std::string& operation, Vec3 rhs)
/* RECON: different 33:42294 */ {
    if (operation == "+" || operation == "add")
    {
        Vec3 result(rhs.x + lhs.x, rhs.y + lhs.y, rhs.z + lhs.z);
        return result;
    }
    if (operation == "-" || operation == "sub")
    {
        Vec3 result(lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z);
        return result;
    }
    Vec3 result(0.0f, 0.0f, 0.0f);
    return result;
}

 
Vec4 console_mathExprV4(Vec4 lhs, const std::string& operation, Vec4 rhs)
/* RECON: different 33:59163 */ {
    if (operation == "+" || operation == "add")
    {
        Vec4 result(rhs.x + lhs.x, rhs.y + lhs.y, rhs.z + lhs.z, rhs.w + lhs.w);
        return result;
    }
    if (operation == "-" || operation == "sub")
    {
        Vec4 result(lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z, lhs.w - rhs.w);
        return result;
    }
    Vec4 result(0.0f, 0.0f, 0.0f, 0.0f);
    return result;
}

} } }
