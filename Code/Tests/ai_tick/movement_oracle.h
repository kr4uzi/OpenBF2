// [TEMP] [CHOSEN, not recovered] Scalar transcriptions of movement instruction sequences.
static long double movementClamp(long double value,float low,float high)
{ return low>value ? low : value>high ? high : value; }
static float movementPitch(float distance,long double altitude,float speed,float acceleration,float forward,float rotation)
{
    // ELF 002C9C5A..002C9DAC, with the shipped .data tuning values.
    volatile long double q=static_cast<long double>(distance)/50.0L;
    if (!(q<1.0L)) q=1;
    volatile long double value=altitude*static_cast<long double>(.9f);
    value=1.0L-value;value=value*35.0L;value=q*value;
    value=value-speed;value=value/10.0L;value=movementClamp(value,-1,1);
    value=value*15.0L;value=value-acceleration;value=value/6.0L;
    value=movementClamp(value,-.1f,1);value=value*-static_cast<long double>(.4f);
    value=value-forward;value=movementClamp(value,-1,1);
    value=value/static_cast<long double>(.2f);value=movementClamp(value,-1,1);
    volatile long double damping=4.0L*rotation;damping=movementClamp(damping,-1.2f,1.2f);
    value=value*-1.0L;value=value-damping;value=movementClamp(value,-1,1);
    return static_cast<float>(value);
}
static bool movementProjection(const Vec2& p,const Vec2& o,const Vec2& d,const Vec2& n,
                               float radius,float best,long double& along)
{
    // ELF 002CC1C7..002CC314. No predicate is rewritten as the inverse ordered comparison.
    volatile long double x=static_cast<long double>(p.x)-o.x,y=static_cast<long double>(p.y)-o.y;
    const float savedX=static_cast<float>(x),savedY=static_cast<float>(y);
    volatile long double square=x*x;square=square+y*y;
    volatile long double a=x*d.x;a=a+y*d.y;
    volatile long double reach=static_cast<long double>(radius)+1.0L;
    along=a;
    if (square>reach*reach) return false;
    if (std::isnan(square)) { a=static_cast<float>(a);along=a; }
    volatile long double cosine=a/planeRoot(square);
    if (static_cast<long double>(.1f)>cosine) return false;
    volatile long double side=static_cast<long double>(savedX)*n.x;
    side=side+static_cast<long double>(savedY)*n.y;
    const float copy=static_cast<float>(side);
    if (!(reach>std::fabs(copy))) return false;
    if (!(static_cast<long double>(best)>a)) return false;
    return true;
}
static void movementCases()
{
    namespace a=dice::hfe::ai::movement_tick_arithmetic;
    const a::HeliPitchTuning tuning={35,.9f,10,15,6,.2f,1};
    unsigned earlyStoreDifferences=0;
    for (int mode : {FE_TONEAREST}) {
        std::fesetround(mode);
        for (unsigned i=0;i<2048;++i) {
            const float distance=std::fabs(sample(i)/1024),altitude=sample(i+1)/65536,
                        speed=sample(i+2)/1024,acceleration=sample(i+3)/1024,
                        forward=sample(i+4)/32768,rotation=sample(i+5)/65536;
            equal("002C9DAC",a::heliPitch(distance,bf2x87::wide(altitude),speed,acceleration,forward,rotation,tuning),
                  movementPitch(distance,altitude,speed,acceleration,forward,rotation));
            // ELF 002CE374..002CE3A5: floor and interpolation are live.
            volatile long double ground=static_cast<long double>(speed)+acceleration;
            volatile long double floor=ground>rotation ? ground : rotation;
            volatile long double raised=static_cast<long double>(forward)-floor;
            raised=raised*distance;raised=raised*static_cast<long double>(.0001f);raised=raised+floor;
            equal("002CE3A5",a::raisedHeight(forward,speed,acceleration,rotation,distance),
                  raised>forward ? static_cast<float>(raised) : forward);
            // ELF 002D3633/002D3651: front numerator is binary32, denominator binary80.
            volatile long double numerator=static_cast<long double>(distance)-altitude;
            const float savedNumerator=static_cast<float>(numerator);
            volatile long double denominator=static_cast<long double>(speed)-altitude;
            volatile long double ratio=static_cast<long double>(savedNumerator)/denominator;
            equal("002D3651",a::frontRatio(distance,altitude,speed),static_cast<float>(ratio));
            volatile long double unspilled=numerator/denominator;
            if (std::isfinite(ratio)&&static_cast<float>(ratio)!=static_cast<float>(unspilled)) ++earlyStoreDifferences;
            // ELF 002D36C7..002D36FD: the saved maximum and live half coexist.
            volatile long double maximum=static_cast<long double>(speed)+9.31322574615478515625e-10L;
            const float saved=static_cast<float>(maximum);
            volatile long double half=maximum*.5L;
            volatile long double band=static_cast<long double>(saved)-half;
            volatile long double factor=1.0L-altitude;
            volatile long double limit=factor*band;limit=static_cast<long double>(saved)-limit;
            equal("002D36FD",a::tankSpeed(altitude,bf2x87::wide(maximum)),static_cast<float>(limit));
            volatile float directionX=.6f,directionY=.8f,radius=20;
            const Vec2 p={distance,altitude},o={forward,rotation},d={directionX,directionY},n={-directionY,directionX};
            bf2x87::Real actualAlong;long double expectedAlong;
            const bool actual=a::obstacleProjection(p,o,d,n,20,99999,actualAlong);
            equal("002CC314",actual,movementProjection(p,o,d,n,20,99999,expectedAlong));
            if (actual) equal("002CC325",actualAlong,expectedAlong);
            // ELF 002CC8C2..002CC9E0: back root stays live; products store separately.
            volatile long double back=static_cast<long double>(distance)+9.31322574615478515625e-10L;
            volatile long double side=(static_cast<long double>(p.y)-o.y)*n.y;
            side=side+(static_cast<long double>(p.x)-o.x)*n.x;
            const bool goBack=!(side>0) ? !(speed>21.0L || speed>back) : back>21.0L || back>speed;
            volatile long double room=goBack ? back : static_cast<long double>(speed);
            volatile long double offset=20.0L>room ? room : 20.0L;
            volatile long double signedOffset=goBack ? -offset : offset;
            const float sx=static_cast<float>(n.x*signedOffset),sy=static_cast<float>(signedOffset*n.y);
            volatile long double px=static_cast<long double>(sx)+p.x,py=static_cast<long double>(sy)+p.y;
            Vec2 position;float storedOffset;
            a::obstacleOffset(p,o,n,radius,speed,bf2x87::wide(back),position,storedOffset);
            equal("002CC9C9",position.x,static_cast<float>(px));
            equal("002CC9D4",position.y,static_cast<float>(py));
            equal("002CC9E0",storedOffset,static_cast<float>(offset));
        }
    }
    equal("002D3633 distinguishes the numerator store",earlyStoreDifferences>0,true);
}
