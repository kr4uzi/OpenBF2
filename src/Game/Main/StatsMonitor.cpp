#include <iostream>
#include "StatsMonitor.h"
#include "../../Core/StringUtil.h"
#include "../../Core/SystemInfo.h"
#include <cctype>

namespace dice { namespace hfe {
void convertToValidFilename(std::string* filename)
{
    for (std::string::size_type i = 0; i < filename->size(); ++i)
    {
        const char c = (*filename)[i];
        if (!std::isalnum(c) && c != '_' && c != '.' && c != '/' && c != '\\')
            (*filename)[i] = '_';
    }
}

std::string makeFilename(const char* prefix)
/* recon:slot_33_42802 */ {
    std::string filename(prefix);
    filename += formatString("%d", 3153) + "_";
    filename += systemInfo()->getComputerName() + "_";
    filename += systemInfo()->getDateTimeString();
    filename += ".bin";
    convertToValidFilename(&filename);
    return filename;
} /* end:slot_33_42802 */

std::string makePerfFilename(const char* prefix)
/* recon:slot_33_33099 */ {
    std::string filename(prefix);
    filename += formatString("%d", 3153) + "_";
    filename += systemInfo()->getComputerName() + "_";
    filename += systemInfo()->getDateTimeString();
    convertToValidFilename(&filename);
    return filename;
} /* end:slot_33_33099 */
} }
