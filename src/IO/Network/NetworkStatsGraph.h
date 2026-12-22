#line 1 "IO/Network/NetworkStatsGraph.h"
 
#ifndef IO_NETWORK_NETWORKSTATSGRAPH_H
#define IO_NETWORK_NETWORKSTATSGRAPH_H
#include "../../Core/IBase.h"
#include <string>

namespace dice { namespace hfe { namespace io {

 
 
class NetworkLineGraph : public IBase
{
public:
    virtual void setRect(const float*) = 0;                      
    virtual void setColour(unsigned int) = 0;                    
    virtual void setName(const std::string&) = 0;                
    virtual void setBounds(float, float) = 0;                    
    virtual void resetExtrema() = 0;                             
    virtual void draw() = 0;                                     
    virtual void setFlag05(unsigned char) = 0;                   
    virtual unsigned char getFlag05() const = 0;                 
    virtual void clearLegend() = 0;                              
    virtual void addLegend(const std::string&, unsigned int) = 0; 
    virtual void setLegendPosition(int, int) = 0;                
    virtual void setHistorySize(int) = 0;                        
    virtual int addSample(float) = 0;                            
    virtual void setColors(unsigned int, unsigned int, unsigned int) = 0;  
    virtual void setAutoScale(unsigned char) = 0;                
    virtual bool setRange(float, float) = 0;                     
    virtual void setEnabled(unsigned char) = 0;                  
    virtual bool setByte41(unsigned char) = 0;                   
    virtual void setDrawValue(unsigned char) = 0;                
    virtual unsigned char getDrawValue() const = 0;              
    virtual void setValuePosition(int, int) = 0;                 
    virtual void setValueSuffix(const std::string&) = 0;          
};

class NetworkBlockGraph : public IBase
{
public:
    virtual bool setRect(const float*) = 0;                      
    virtual void setColor(unsigned int) = 0;                     
    virtual void setName(const std::string&) = 0;                 
    virtual void setRange(float, float) = 0;                      
    virtual void reset() = 0;                                    
    virtual void draw() = 0;                                     
    virtual void setEnabled(unsigned char) = 0;                  
    virtual unsigned char enabled() const = 0;                   
    virtual void clearLegend() = 0;                              
    virtual void addLegend(const std::string&, unsigned int) = 0; 
    virtual void setLegendPosition(int, int) = 0;                 
    virtual void initialize(int, int) = 0;                       
    virtual void addSamples(const float*) = 0;                   
    virtual void setColors(const unsigned int*) = 0;             
};

 
class NetworkGraphRenderer : public IBase
{
public:
    virtual void addGraph(IBase*) = 0;                           
};
} } }
#endif
