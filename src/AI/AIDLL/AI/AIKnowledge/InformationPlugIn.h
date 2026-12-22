/* RECON: partial */ #line 1 "AI/AIDLL/AI/AIKnowledge/InformationPlugIn.h"
 
 
 
#ifndef AI_AIDLL_AI_AIKNOWLEDGE_INFORMATIONPLUGIN_H
#define AI_AIDLL_AI_AIKNOWLEDGE_INFORMATIONPLUGIN_H

namespace dice { namespace hfe { namespace ai {

class Information;

class InformationPlugIn
{
public:
    virtual ~InformationPlugIn() /* RECON: unverified */ {}            
    virtual int getType() = 0;                 
    virtual void setTime() = 0;                
    virtual void setTime(double time) = 0;     

protected:
     
     
    Information* m_information;
};

} } }
#endif
