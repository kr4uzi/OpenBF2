#line 1 "Game/Persistence/HTTPRequest.h"
 
#ifndef GAME_PERSISTENCE_HTTPREQUEST_H
#define GAME_PERSISTENCE_HTTPREQUEST_H
#include <string>
namespace dice { namespace hfe {
class HTTPRequest {
public:
    HTTPRequest();
    virtual ~HTTPRequest();
     
    virtual void onGetComplete(const std::string&);
    virtual void onGetFailure(const std::string&);
    virtual void onGetFileComplete();
    virtual void onPostComplete(const std::string&);
    virtual void onPostFailure(const std::string&);
    virtual void onProgress(float);
    bool get(const std::string& url, bool asynchronous);
    bool post(const std::string& url, const std::string& body, bool asynchronous);
    bool getFile(const std::string& url, const std::string& file, bool asynchronous);
    void update();
    bool isUpdating();
    bool cancel();
    void setProxy(const std::string& proxy);
    std::string getGameSpyUrl() const;
    bool validateUrlNotSpoofed(std::string host) const;
    int getRevision();
      bool m_getPending;
      bool m_postPending;
      int m_ghttpHandleA;
      void* m_postData;
      int m_ghttpHandleB;
      int m_revision;
};
} }
#endif
