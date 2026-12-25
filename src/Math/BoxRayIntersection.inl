/* RECON: partial */ #line 1 "Math/BoxRayIntersection.inl"
 
 
    
    struct BoxRay {
        static float product(float ax,float ay,float az,float bx,float by,float bz) /* RECON: unverified */ {
            return ((((((ay)*(by)))+(((ax)*(bx)))))+(((az)*(bz))));
        }
        static float transformLane(const float* m,const Vec3& p,int lane,bool minimum) /* RECON: unverified */ {
            const float x=(((m[lane]))*((p.x)));
            const float y=(((m[4+lane]))*((p.y)));
            const float z=(((m[8+lane]))*((p.z)));
            if (minimum && lane==1) {
                const float first=((float)(x)),sum=((float)(((y)+((first)))));
                const float xyz=((z)+((sum))); ((float)(xyz));
                return (((float)(((xyz)+((m[12+lane]))))));
            }
            float sum=minimum ? ((x)+(y)) : ((y)+(x));
            sum=((sum)+(z));
            return ((sum)+((m[12+lane])));
        }
        static float distance(const Vec3& origin,const Vec3& p) /* RECON: unverified */ {
            const float x=(((p.x))-((origin.x))),y=(((p.y))-((origin.y))),z=(((p.z))-((origin.z)));
            ((float)(x)); ((float)(y)); ((float)(z));
            const float square=((((((x)*(x)))+(((y)*(y)))))+(((z)*(z))));
            const float answer=sqrtf(square);
            return ((answer)!=(answer)) ? (sqrtf(((float)(square)))) : answer;
        }
        static float along(const Vec3& origin,const Vec3& direction,const Vec3& p) /* RECON: unverified */ {
            return product((((p.x))-((origin.x))),(((p.y))-((origin.y))),
                (((p.z))-((origin.z))),(direction.x),(direction.y),(direction.z));
        }
        static float side(const Vec3& origin,const Plane3& p,bool spilled) /* RECON: unverified */ {
            if (spilled) {
                const float first=((float)((((origin.x))*((p.normal.x)))));
                const float sum=((float)((((first))+((((origin.y))*((p.normal.y)))))));
                const float xyz=(((((origin.z))*((p.normal.z))))+((sum))); ((float)(xyz));
                return (((float)(((xyz)+((p.d))))));
            }
            return ((product((p.normal.x),(p.normal.y),(p.normal.z),
                (origin.x),(origin.y),(origin.z)))+((p.d)));
        }
    };
    const float minX=BoxRay::transformLane(transform.m,m_min,0,true);
    const float minY=((float)(BoxRay::transformLane(transform.m,m_min,1,true))),minZ=((float)(BoxRay::transformLane(transform.m,m_min,2,true)));
    ((float)(minX));
    const float maxX=BoxRay::transformLane(transform.m,m_max,0,false),maxY=BoxRay::transformLane(transform.m,m_max,1,false),maxZ=BoxRay::transformLane(transform.m,m_max,2,false);
    ((float)(maxX)); ((float)(maxY)); ((float)(maxZ));
    Plane3 planes[6];
    for (int pair=0;pair<3;++pair) /* RECON: unverified */ {
        const int axis=8-pair*4;
        const Vec3 n(transform.m[axis],transform.m[axis+1],transform.m[axis+2]);
        planes[pair*2].normal=n;
        planes[pair*2].d=((float)(-BoxRay::product((n.x),(n.y),(n.z),maxX,maxY,maxZ)));
        planes[pair*2+1].normal=Vec3(-n.x,-n.y,-n.z);
        planes[pair*2+1].d=((float)(-BoxRay::product(-(n.x),-(n.y),-(n.z),minX,(minY),(minZ))));
    }
    float entry=-FLT_MAX,exit=FLT_MAX;
    Vec3 entryPoint;
    int entryPlane=-1;
    for (int i=0;i<6;i+=2) /* RECON: unverified */ {
        Vec3 positive,negative;
        if (!findIntersection(planes[i],ray,positive)) {
            if (((BoxRay::side(ray.origin,planes[i],false))>=((0))) || ((BoxRay::side(ray.origin,planes[i+1],false))>=((0)))) return false;
            continue;
        }
        const float positiveDistance=((float)(BoxRay::distance(ray.origin,positive)));
        if (!findIntersection(planes[i+1],ray,negative)) continue;
        const float negativeDistance=BoxRay::distance(ray.origin,negative);
        const float savedNegative=((float)(negativeDistance));
        const bool positiveBehind=(((0))>(BoxRay::along(ray.origin,ray.direction,positive))),negativeBehind=(((0))>(BoxRay::along(ray.origin,ray.direction,negative)));
        if (positiveBehind && negativeBehind) return false;
        const Vec3& n=planes[i].normal;
        const float orientation=BoxRay::product((n.x),(n.y),(n.z),(ray.direction.x),(ray.direction.y),(ray.direction.z));
        if ((((0))>(orientation))) {
            if (((negativeDistance)>=((positiveDistance)))) {
                if ((((positiveDistance))>((entry))) && !positiveBehind) {
                    entry=positiveDistance; entryPoint=positive; entryPlane=i;
                }
                if ((((exit))>((savedNegative))) && !negativeBehind) exit=savedNegative;
                continue;
            }
            if (!((BoxRay::side(ray.origin,planes[i],false))<((0)))) return false;
        } else {
            if ((((positiveDistance))>=(negativeDistance))) {
                if (((negativeDistance)>((entry))) && !negativeBehind) {
                    entry=((float)(negativeDistance)); entryPoint=negative; entryPlane=i+1;
                }
                if ((((exit))>((positiveDistance))) && !positiveBehind) exit=positiveDistance;
                continue;
            }
            if (!((BoxRay::side(ray.origin,planes[i+1],true))<((0)))) return false;
        }
    }
    if (!(((entry))>((-FLT_MAX))) || !(((exit))>((entry)))) return false;
    position=entryPoint;
    if (normal) *normal=planes[entryPlane].normal;
    return true;
