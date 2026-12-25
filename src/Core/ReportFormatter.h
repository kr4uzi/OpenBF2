/* RECON: partial */ #line 1 "Core/ReportFormatter.h"
 
 
 
 
#ifndef CORE_REPORTFORMATTER_H
#define CORE_REPORTFORMATTER_H

#include "StringUtil.h"
#include <sstream>
#include <string>

namespace dice { namespace hfe {

 
struct ReportTimerInfo
{
    const char* name;                     
    int id;                               
    unsigned int pageFaults;               
    double timePerTick;                    
    double callsPerTick;                   
    double timePerFrame;                   
    double callsPerFrame;                  
    double timePerCall;                    
    double minTime;                        
    double maxTime;                        
    double guardTime;                      
    double localPercent;                   
    double globalPercent;                  
    double allocationCalls;                
    double allocatedMemory;                
    double allocationCallIncrease;         
    double allocatedMemoryIncrease;        
};

 
struct ReportThreadInfo
{
    const char* name;                      
    int id;                                
    float userTime;                        
    float userTimeMin;                     
    float userTimeMax;                     
    float kernelTime;                      
    float kernelTimeMin;                   
    float kernelTimeMax;                   
};

 
class ReportFormatter
{
public:
    virtual ~ReportFormatter() {}  
    virtual void beginReport() = 0;
    virtual void endReport() = 0;
    virtual void beginNode(const ReportTimerInfo&) = 0;
    virtual void reportCounterSummary(const char*, int, double) = 0;
    virtual void endNode() = 0;
    virtual void infoNode(const std::string&, double) = 0;
    virtual void infoNode(const std::string&, const std::string&) = 0;
    virtual void beginHeader(const std::string&, const std::string&) = 0;
    virtual void endHeader() = 0;
    virtual void beginThreads() = 0;
    virtual void reportThread(const ReportThreadInfo&) = 0;
    virtual void endThreads() = 0;
    virtual std::string getReport() const = 0;
};

class PlainReportFormatter : public ReportFormatter
{
public:
    PlainReportFormatter() /* RECON: unverified */ { m_depth = 0; }
     
    virtual ~PlainReportFormatter() {}  

     
    virtual void beginReport() /* RECON: different 33:66545 */ { m_report.str(std::string("")); }
    virtual void endReport() {}

     
    virtual void beginNode(const ReportTimerInfo& info)
    /* RECON: different 33:43090 */ {
        std::string indent;
        for (int i = 0; i < m_depth; ++i)
            indent.append("| ");
        {
        const std::string row = formatString(
            "%-35s PF:%u {%3.4f ms/tick %3.2f c/tick} {%3.4f ms/f %3.2f c/f} %3.7f ms/call [%3.4f, %3.4f] guardTime %.1f ms %3.2f%% (%3.2f%%) MEM/f alloc %3.1f (%3.1f), calls %3.1f (%3.1f) ",
            info.name, info.pageFaults, info.timePerTick, info.callsPerTick,
            info.timePerFrame, info.callsPerFrame, info.timePerCall, info.minTime,
            info.maxTime, info.guardTime, info.localPercent, info.globalPercent,
            info.allocatedMemory, info.allocatedMemoryIncrease,
            info.allocationCalls, info.allocationCallIncrease);
        const std::string id = formatString("%-3d ", info.id);
        m_report << id << indent << row << std::endl;
        }
        ++m_depth;
    }

     
    virtual void reportCounterSummary(const char* name, int id, double percent)
    {
        std::string indent;
        for (int i = 0; i < m_depth - 1; ++i)
            indent.append("| ");
        const std::string row = formatString("%-35s                %3.2f%% (sum)\n", name, percent);
        const std::string number = formatString("%-3d ", id);
        m_report << number << indent << row << std::endl;
    }

    virtual void endNode() { --m_depth; }  

     
    virtual void infoNode(const std::string& name, double value)
    {
        std::stringstream text;
        text << value;
        infoNode(name, text.str());
    }

     
    virtual void infoNode(const std::string& name, const std::string& value)  
    {
        m_report << name;
        if (!value.empty())
            m_report << ": " << value;
        m_report << std::endl;
    }

     
    virtual void beginHeader(const std::string& name, const std::string& value)  
    {
        m_report << std::endl << name;
        if (!value.empty())
            m_report << ": " << value;
        m_report << std::endl;
    }
    virtual void endHeader() {}  
    virtual void beginThreads() {}  

    virtual void reportThread(const ReportThreadInfo& info)  
    {
        m_report << formatString(
            "%-25s %2x: userTime/f = %5.2fms [%5.2f, %5.2f], kernelTime/f = %5.2fms  [%5.2f, %5.2f]",
            info.name, static_cast<unsigned int>(info.id), static_cast<double>(info.userTime),
            static_cast<double>(info.userTimeMin), static_cast<double>(info.userTimeMax),
            static_cast<double>(info.kernelTime), static_cast<double>(info.kernelTimeMin),
            static_cast<double>(info.kernelTimeMax)) << std::endl;
    }
    virtual void endThreads() {}  
    virtual std::string getReport() const { return m_report.str(); }  

private:
    std::stringstream m_report;  
    int m_depth;                 
};

 
class XmlReportFormatter : public ReportFormatter
{
public:
     
    virtual ~XmlReportFormatter() {}  
    virtual void beginReport()  
    /* RECON: different 33:68389 */ {
        m_report.str(std::string(""));
        m_report << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>" << std::endl
            << "<Root schema=\"BF2Profiler 1.0\">" << std::endl
            << "<Columns>" << std::endl
            << "<Column name=\"Counter\" attribute=\"name\" align=\"Left\"/>" << std::endl
            << "<Column name=\"Id\" attribute=\"id\" align=\"Right\"/>" << std::endl
            << "<Column name=\"PageFaults\" attribute=\"pageFaults\" align=\"Right\"/>" << std::endl
            << "<Column name=\"Time per Tick (ms)\" attribute=\"timePerTick\" align=\"Right\"/>" << std::endl
            << "<Column name=\"Calls per Tick\" attribute=\"callsPerTick\" align=\"Right\"/>" << std::endl
            << "<Column name=\"Time per Frame\" attribute=\"timePerFrame\" align=\"Right\"/>" << std::endl
            << "<Column name=\"Calls per Frame\" attribute=\"callsPerFrame\" align=\"Right\"/>" << std::endl
            << "<Column name=\"Average time per Call\" attribute=\"timePerCall\" align=\"Right\"/>" << std::endl
            << "<Column name=\"Min Time\" attribute=\"minTime\" align=\"Right\"/>" << std::endl
            << "<Column name=\"Max Time\" attribute=\"maxTime\" align=\"Right\"/>" << std::endl
            << "<Column name=\"Guard Time\" attribute=\"guardTime\" align=\"Right\"/>" << std::endl
            << "<Column name=\"Alloc Memory\" attribute=\"allocatedMemory\" align=\"Right\"/>" << std::endl
            << "<Column name=\"Alloc Memory Increase\" attribute=\"allocatedMemoryIncrease\" align=\"Right\"/>" << std::endl
            << "<Column name=\"Alloc Calls\" attribute=\"allocationCalls\" align=\"Right\"/>" << std::endl
            << "<Column name=\"Alloc Call Inc\" attribute=\"allocationCallIncrease\" align=\"Right\"/>" << std::endl
            << "<Column name=\"Local Percent\" attribute=\"localPercent\" align=\"Right\"/>" << std::endl
            << "<Column name=\"Global Percent\" attribute=\"globalPercent\" align=\"Right\"/>" << std::endl
            << "</Columns>" << std::endl << "<Nodes>" << std::endl;
    }
    virtual void endReport()  
    {
        m_report << "</Nodes>" << std::endl << "</Root>" << std::endl;
    }
    virtual void beginNode(const ReportTimerInfo& info)  
    {
        m_report << formatString(
            "<Node name=\"%s\" id=\"%d\" pageFaults=\"%d\" timePerTick=\"%3.4lf\" callsPerTick=\"%3.2lf\" timePerFrame=\"%3.4lf\" callsPerFrame=\"%3.2lf\" timePerCall=\"%3.4lf\" minTime=\"%3.4lf\" maxTime=\"%3.4lf\" guardTime=\"%3.4lf\" allocatedMemory=\"%3.1lf\" allocatedMemoryIncrease=\"%3.1lf\" allocationCalls=\"%3.1lf\" allocationCallIncrease=\"%3.1lf\" localPercent=\"%3.2lf\" globalPercent=\"%3.2lf\" >",
            info.name, info.id, static_cast<int>(info.pageFaults), info.timePerTick,
            info.callsPerTick, info.timePerFrame, info.callsPerFrame, info.timePerCall,
            info.minTime, info.maxTime, info.guardTime, info.allocatedMemory,
            info.allocatedMemoryIncrease, info.allocationCalls, info.allocationCallIncrease,
            info.localPercent, info.globalPercent) << std::endl;
    }
    virtual void reportCounterSummary(const char* name, int id, double percent)  
    {
        m_report << formatString(
            "<Node name=\"%s summary\" id=\"%d\" pageFaults=\"\" timePerTick=\"\" callsPerTick=\"\" timePerFrame=\"\" callsPerFrame=\"\" timePerCall=\"\" minTime=\"\" maxTime=\"\" guardTime=\"\" allocatedMemory=\"\" allocatedMemoryIncrease=\"\" allocationCalls=\"\" allocationCallIncrease=\"\" localPercent=\"%3.2lf\" globalPercent=\"\" />",
            name, id, percent) << std::endl;
    }
    virtual void endNode() { m_report << "</Node>" << std::endl; }  
    virtual void infoNode(const std::string& name, double value)  
    {
        beginHeader(name, formatString("%3.4lf", value));
        endHeader();
    }
    virtual void infoNode(const std::string& name, const std::string& value)  
    {
        beginHeader(name, value);
        endHeader();
    }
    virtual void beginHeader(const std::string& name, const std::string& value)  
    {
        std::string escaped(value);
        replaceAll(&escaped, "&", "&amp;");
        replaceAll(&escaped, "<", "&lt;");
        replaceAll(&escaped, ">", "&gt;");
        replaceAll(&escaped, "'", "&apos;");
        replaceAll(&escaped, "\"", "&quot;");
        m_report << formatString(
            "<Node name=\"%s\" id=\"%s\" pageFaults=\"\" timePerTick=\"\" callsPerTick=\"\" timePerFrame=\"\" callsPerFrame=\"\" timePerCall=\"\" minTime=\"\" maxTime=\"\" guardTime=\"\" allocatedMemory=\"\" allocatedMemoryIncrease=\"\" allocationCalls=\"\" allocationCallIncrease=\"\" localPercent=\"\" globalPercent=\"\" >",
            name.c_str(), escaped.c_str()) << std::endl;
    }
    virtual void endHeader() { endNode(); }  
    virtual void beginThreads()  
    {
        m_report << "<Node name=\"\" id=\"Thread Id\" pageFaults=\"\" timePerTick=\"User Time\" callsPerTick=\"User Time Min\" timePerFrame=\"User Time Max\" callsPerFrame=\"Kernel Time\" timePerCall=\"Kernel Time Min\" minTime=\"Kernel Time Max\" maxTime=\"\" guardTime=\"\" allocatedMemory=\"\" allocatedMemoryIncrease=\"\" allocationCalls=\"\" allocationCallIncrease=\"\" localPercent=\"\" globalPercent=\"\"> " << std::endl;
    }
    virtual void reportThread(const ReportThreadInfo& info)  
    {
        m_report << formatString(
            "<Node name=\"%s\" id=\"%d\" pageFaults=\"\" timePerTick=\"%3.4f\" callsPerTick=\"%3.4f\" timePerFrame=\"%3.4f\" callsPerFrame=\"%3.4f\" timePerCall=\"%3.4f\" minTime=\"%3.4f\" maxTime=\"\" guardTime=\"\" allocatedMemory=\"\" allocatedMemoryIncrease=\"\" allocationCalls=\"\" allocationCallIncrease=\"\" localPercent=\"\" globalPercent=\"\" />",
            info.name, info.id, static_cast<double>(info.userTime),
            static_cast<double>(info.userTimeMin), static_cast<double>(info.userTimeMax),
            static_cast<double>(info.kernelTime), static_cast<double>(info.kernelTimeMin),
            static_cast<double>(info.kernelTimeMax)) << std::endl;
    }
    virtual void endThreads() { endNode(); }  
    virtual std::string getReport() const { return m_report.str(); }  

private:
    std::stringstream m_report;  
};

} }
#endif
