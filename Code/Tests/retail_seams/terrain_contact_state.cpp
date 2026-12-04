// [TEMP] [CHOSEN, not recovered] Real terrain TU and caller-supplied grid answers.
#include "../../BF2/Physics/Heightmap.cpp"
#include "terrain_contact_state.h"
namespace retail_seam {
void TerrainContactFixture::setQueryState(int x,int z,const dice::hfe::Vec3& scale,
                                        const dice::hfe::Vec3& inverse,bool phong)
{
    m_posX=x; m_posZ=z; m_scale=scale; m_invScale=inverse;
    m_usePhongNormalInterpolation=phong;
}
int TerrainContactFixture::getHeightFromGrid(int x,int z) const
{ return sample ? sample(context,x,z) : Heightmap::getHeightFromGrid(x,z); }
void TerrainContactFixture::setRaySlopes(float dzdx,float dxdz,float dydx,float dydz,
                                       bool zeroX,bool zeroZ)
{
    m_rayDzOverDx=dzdx; m_rayDxOverDz=dxdz;
    m_rayDyOverDx=dydx; m_rayDyOverDz=dydz;
    m_rayZeroDeltaX=zeroX; m_rayZeroDeltaZ=zeroZ;
}
unsigned char TerrainContactFixture::getMaterialFromGrid(int x,int z) const
{ return material ? material(context,x,z) : Heightmap::getMaterialFromGrid(x,z); }
}
