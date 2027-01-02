/* RECON: partial */ #line 1 "Game/Objects/Game/ZiplinePositionSearch.inl"
 

static const float radius=.3f,up=1.5f;
IObject* hitObject=0;
Vec3 hitPoint(0,0,0),hitNormal(0,0,0);
int hitPart;
ObjectFlagPredicator predicator(0x100u);
const Vec3 result=fallback;
for(unsigned pass=0;pass<2;++pass)
/* RECON: unverified */ {
    Vec3 shelf=start;
    for(int shelfIndex=0;shelfIndex<=1;++shelfIndex)
    {
        const float step=((float)((((shelfIndex))*((.5f)))));
        const Vec3 shelfStep(0,step,0);
        if(objectManager->intersectLine(hitObject,hitPoint,hitNormal,hitPart,
            shelf,shelfStep,&predicator,false,false,true,true,0))break;
        shelf=Vec3(((float)((((0))+((shelf.x))))),((float)((((step))+((shelf.y))))),((float)((((0))+((shelf.z))))));
        const Vec3 floorProbe(0,((float)((((-shelfIndex))-((1))))),0);
        for(int radiusIndex=0;radiusIndex<=3;++radiusIndex)
        {
            for(int directionIndex=0;directionIndex<=23;++directionIndex)
            {
                Vec3 direction=zipline_motion_arithmetic::searchDirection(positionsToCheck[directionIndex],radiusIndex); // [CHOSEN, not recovered] same table under its recovered name
                if(objectManager->intersectLine(hitObject,hitPoint,hitNormal,hitPart,
                    shelf,direction,&predicator,false,false,true,true,0))continue;
                if(pass==0)
                {
                    const Vec3 candidate=zipline_motion_arithmetic::searchPosition(shelf,direction,false);
                    if(!objectManager->intersectLine(hitObject,hitPoint,hitNormal,hitPart,
                        candidate,floorProbe,&predicator,false,false,true,true,0) ||
                       !(((hitNormal.y))>((.5f))))continue;
                }
                const Vec3 probe=zipline_motion_arithmetic::searchPosition(shelf,direction,false);
                if(wireBoxCheckForCollision(probe,radius,up))continue;
                const Vec3 candidate=zipline_motion_arithmetic::searchPosition(shelf,direction,false);
                std::vector<IObject*> objects;
                objectManager->getObjectsFromGrid(candidate,.6f,objects,&predicator);
                bool besideLadder=false;
                for(std::vector<IObject*>::iterator it=objects.begin();it!=objects.end();++it)
                {
                    if((*it)->getTemplate()->getClassID()!=CID_LadderTemplate)continue;
                    const Vec3& ladder=(*it)->getAbsolutePosition();
                    if(zipline_motion_arithmetic::besideLadder(shelf,direction,ladder))
                    {besideLadder=true;break;}
                }
                if(!besideLadder)return zipline_motion_arithmetic::searchPosition(shelf,direction,true);
            }
        }
    }
}
return result;
