/* RECON: partial 33:2868 */ #line 1 "Game/Persistence/HTTPRequest.cpp"
 
 
#include "HTTPRequest.h"
#include "../../Core/Debug.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#if defined(_WIN32)
#include <windows.h>
#endif
#include "../../External/GameSpy/ghttp/ghttp.h"
namespace dice { namespace hfe {

 
std::string getErrorString(GHTTPResult result)
/* RECON: unverified 33:2869 */ {
    switch (result) {
    case GHTTPOutOfMemory: return "<A memory allocation failed>";
    case GHTTPBufferOverflow: return "<The user-supplied buffer was too small to hold the file>";
    case GHTTPParseURLFailed: return "<There was an error parsing the URL>";
    case GHTTPHostLookupFailed: return "<Failed looking up the hostname>";
    case GHTTPSocketFailed: return "<Failed to create/initialize/read/write a socket>";
    case GHTTPConnectFailed: return "<Failed connecting to the http server>";
    case GHTTPBadResponse: return "<Error understanding a response from the server>";
    case GHTTPRequestRejected: return "<The request has been rejected by the server>";
    case GHTTPUnauthorized: return "<Not authorized to get the file>";
    case GHTTPForbidden: return "<The server has refused to send the file>";
    case GHTTPFileNotFound: return "<Failed to find the file on the server>";
    case GHTTPServerError: return "<The server has encountered an internal error>";
    case GHTTPFileWriteFailed: return "<An error occured writing to the local file (for ghttpSaveFile[Ex])>";
    case GHTTPFileReadFailed: return "<There was an error reading from a local file (for posting files from disk)>";
    case GHTTPFileIncomplete: return "<Download started but was interrupted.  Only reported if file size is known>";
    case GHTTPFileToBig: return "<The file is to big to be downloaded (size exceeds range of interal data types)>";
    default: return "<Unknown error>";
    }
}
 
 
void cbProgressCallback(GHTTPRequest, GHTTPState, const char*, GHTTPByteCount,
                        GHTTPByteCount received, GHTTPByteCount total, void* data)
{
    if (HTTPRequest* request = static_cast<HTTPRequest*>(data))
        request->onProgress(static_cast<float>(received) / static_cast<float>(total));
}
GHTTPBool cbPostCallback(GHTTPRequest, GHTTPResult result, char* body, GHTTPByteCount, void* data)
/* RECON: different 33:28306 */ {
    if (HTTPRequest* request = static_cast<HTTPRequest*>(data)) {
        if (result == GHTTPSuccess) {
            std::string text("");
            if (body) text = body;
            request->onPostComplete(text);
        }
        else request->onPostFailure(getErrorString(result));
    }
    return GHTTPTrue;
}
GHTTPBool cbGetCallback(GHTTPRequest, GHTTPResult result, char* body, GHTTPByteCount, void* data)
/* RECON: unverified 33:2870 */ {
    if (HTTPRequest* request = static_cast<HTTPRequest*>(data)) {
        if (result != GHTTPSuccess) request->onGetFailure(getErrorString(result));
        else {
            std::string text;
            if (body) text = body;
            request->onGetComplete(text);
        }
    }
    return GHTTPTrue;
}
GHTTPBool cbGetFileCallback(GHTTPRequest, GHTTPResult result, char*, GHTTPByteCount, void* data)
/* RECON: unverified 33:2871 */ {
    if (HTTPRequest* request = static_cast<HTTPRequest*>(data)) {
        if (result != GHTTPSuccess) request->onGetFailure(getErrorString(result));
        else request->onGetFileComplete();
    }
    return GHTTPTrue;
}
static int stub_5(int*) /* RECON: stub 33:2871 */ { int a[40]; a[0] = 0; a[1] = 0; stub_5(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_5(a); } return x+y+z; } HTTPRequest::HTTPRequest()
    : m_getPending(false), m_postPending(false), m_ghttpHandleA(-1), m_postData(0),
      m_ghttpHandleB(-1), m_revision(1)
{ ghttpStartup(); }
 
HTTPRequest::~HTTPRequest()
{
    if (m_ghttpHandleB >= 0) ghttpCancelRequest(m_ghttpHandleB);
    if (m_postData) m_postData = 0;
    if (m_ghttpHandleA >= 0) ghttpCancelRequest(m_ghttpHandleA);
    ghttpCleanup();
}
void HTTPRequest::setProxy(const std::string& proxy) { ghttpSetProxy(proxy.c_str()); }
bool HTTPRequest::isUpdating() { return m_postPending || m_getPending; }
void HTTPRequest::update()
{
    if (m_ghttpHandleB != -1) ghttpRequestThink(m_ghttpHandleB);
    if (m_ghttpHandleA != -1) ghttpRequestThink(m_ghttpHandleA);
}
bool HTTPRequest::cancel()
{
    m_revision = 1;
    if (m_ghttpHandleB >= 0) {
        ghttpCancelRequest(m_ghttpHandleB);
        m_ghttpHandleB = -1;
    }
    if (m_postData) m_postData = 0;
     
    if (m_ghttpHandleA < 0) return false;
    ghttpCancelRequest(m_ghttpHandleA);
    m_ghttpHandleA = -1;
    m_getPending = false;
    return true;
}
bool HTTPRequest::post(const std::string& url, const std::string& body, bool asynchronous)
{
    if (m_postPending) return false;
    m_postData = ghttpNewPost();
    if (!m_postData) return false;
    m_postPending = true;
    if (ghttpPostAddStringA(static_cast<GHTTPPost>(m_postData), "BF2.HTTPRequest.Post", body.c_str()) != GHTTPTrue) {
        m_postData = 0; m_postPending = false; return false;
    }
    m_ghttpHandleB = ghttpPostA(url.c_str(), static_cast<GHTTPPost>(m_postData),
        asynchronous ? GHTTPFalse : GHTTPTrue, cbPostCallback, this);
    if (m_ghttpHandleB < 0) { m_postData = 0; m_postPending = false; return false; }
    if (!m_postPending) {
        ghttpCancelRequest(m_ghttpHandleB);
        m_ghttpHandleB = -1;
        if (m_postData) m_postData = 0;
    }
    return true;
}
bool HTTPRequest::get(const std::string& url, bool asynchronous)
/* RECON: different 33:59620 */ {
    if (m_getPending) return false;
    m_getPending = true;
    m_revision = 1;
    m_ghttpHandleA = ghttpGetA(url.c_str(), asynchronous ? GHTTPFalse : GHTTPTrue, cbGetCallback, this);
    if (m_ghttpHandleA < 0) { m_getPending = false; return false; }
    if (!m_getPending) { ghttpCancelRequest(m_ghttpHandleA); m_ghttpHandleA = -1; }
    return true;
}
bool HTTPRequest::getFile(const std::string& url, const std::string& file, bool asynchronous)
/* RECON: different 33:12930 */ {
    char buffer[320];
    if (m_getPending) return false;
    m_getPending = true;
    m_revision = 1;
    m_ghttpHandleA = ghttpSaveExA(url.c_str(), file.c_str(), "", 0, GHTTPFalse,
        asynchronous ? GHTTPFalse : GHTTPTrue, cbProgressCallback, cbGetFileCallback, this);
    if (m_ghttpHandleA < 0) { m_getPending = false; return false; }
    if (!m_getPending) { ghttpCancelRequest(m_ghttpHandleA); m_ghttpHandleA = -1; }
    return true;
}
void HTTPRequest::onGetComplete(const std::string&) { ++m_revision; m_getPending = false; }
void HTTPRequest::onGetFailure(const std::string&) { ++m_revision; m_getPending = false; }
void HTTPRequest::onPostComplete(const std::string&) { m_postData = 0; m_postPending = false; }
 
void HTTPRequest::onPostFailure(const std::string&) { m_postData = 0; m_postPending = false; }
 
void HTTPRequest::onGetFileComplete() { ++m_revision; m_getPending = false; }
void HTTPRequest::onProgress(float) {}  
int HTTPRequest::getRevision() { return m_revision; }
bool HTTPRequest::validateUrlNotSpoofed(std::string host) const
{
     
     
     
     
#if defined(_WIN32)
    char path[260] = {};
    GetSystemDirectoryA(path, 260);
    std::strcat(path, "\\drivers\\etc\\hosts");
    FILE* file = std::fopen(path, "r");
    if (file) {
        bool invalid = false;
        char line[256];
        while (std::fgets(line, 256, file))
            if (line[0] != '#') {
                const std::string text(line);
                if (text.find(host) != std::string::npos && text.find("212.77.171.") == std::string::npos)
                    invalid = true;
            }
        std::fclose(file);
        if (invalid)
            Debug(DEBUGTYPE_7, "Game/Persistence/HTTPRequest.cpp", 445, __FILE__)
                << "The request is invalid due to an invalid GameSpy URL.";
    }
#endif
    return true;
}
std::string HTTPRequest::getGameSpyUrl() const
/* RECON: different 33:13173 */ {
     
     
     
     
     
     
     
     
     
    return "http://BF2Web.gamespy.com/ASP/";
}
} }
