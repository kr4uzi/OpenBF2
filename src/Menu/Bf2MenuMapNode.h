/* RECON: partial */ #line 1 "Menu/Bf2MenuMapNode.h"
 
#ifndef MENU_BF2MENUMAPNODE_H
#define MENU_BF2MENUMAPNODE_H
#include "Bf2TransformNode.h"
#include "../Game/IEventListener.h"
#include "../Game/GameLogic/SquadManager/ISquadInfo.h"
#include "../External/BFMeme/Quad.h"
#include <bitset>
#include <list>
#include <map>
#include <string>
#include <vector>
#if !DEDICATED
namespace dice { namespace hfe {
class HudInformationLayer;
struct SquadOrder;
namespace hud { class BF2HudManager; class HudKitSelection; class HudCommander; class HudVehicleInformation; class Bf2HudBuilder; struct HudConsoleAccess; }
namespace world { class IControlPoint; class IObject; class IPlayer; }
namespace geom { class IMemeTexture; }
}
 
namespace meme { class Bf2MenuMapNode; }
namespace hfe { namespace hud {
void dispatchHudMapApplyVehicleZoom(::dice::meme::Bf2MenuMapNode*);
} }
namespace meme {
 
struct MapIconRecord
{
    hfe::Vec2 position;        
    Color color;               
    hfe::Vec2 size;            
    float rotation;            
    TextureHandle texture;     
    bool clampToVisibleMap;    
    uint8_t padding[3];   

     
     
     
     
    MapIconRecord()
        : position/* RECON: unverified */ {0.0f, 0.0f}, color{1.0f, 1.0f, 1.0f, 1.0f},
          size{0.0f, 0.0f}, texture(0) /* RECON: unverified */ {}
     
    MapIconRecord(const MapIconRecord& other)
        : position(other.position), color(other.color), size(other.size),
          rotation(other.rotation), texture(other.texture),
          clampToVisibleMap(other.clampToVisibleMap) /* RECON: unverified */ {}
};
#if defined(_M_IX86)

#endif
 
struct MapLineRecord
{
    int kind;                     
    int networkIdA;               
    int networkIdB;               
    int squad;                    
    bool field10;                 
    bool valid;                   
                                  
    uint8_t padding[2];
    hfe::Vec2 a;                  
    hfe::Vec2 b;                  
    MapIconRecord line;           
};
#if defined(_M_IX86)

#endif
struct MapTimedMarker
{
    TextureHandle texture;       
    int networkId;               
    hfe::Vec2 size;              
    int kind;                    
    float remaining;             
    float field18;               
    float initialDuration;       
    float field20;               
    float field24;               
    bool negativeDuration;       
    uint8_t padding[3];     
    hfe::Vec2 position;          

    MapTimedMarker() : size/* RECON: unverified */ {0.0f, 0.0f}, position{0.0f, 0.0f} {}
};
#if defined(_M_IX86)

#endif
struct MapField09ec { uint32_t words[2]; };      
struct MapVehicleDrop {
    bool active;
    TextureHandle texture;
    int id;
    hfe::Vec3 position;      
};

class Bf2MenuMapNode : public Bf2TransformNode, public hfe::IEventListener {
public:
     
     
     
     
    Bf2MenuMapNode(System* system, const char* name, int unused0, int unused1, int unused2, int unused3);
    Bf2MenuMapNode(const Bf2MenuMapNode&) ;       
    ~Bf2MenuMapNode() ;
    TypeDescriptor* getType() ;
    unsigned int getObjectSize() ;
    bool updateSelf(System*, const NodeState*, const Rect*, float) ;
    void paintSelf(System*, const NodeState*, const Rect*, const Rect*, RenderContext*) ;
    bool onEvent1(System*, const Rect*, const NodeState*, int, int, int) ;
    void handleEvent(hfe::EventCategory,unsigned int,hfe::EventNode*,void*) ;
    static TypeDescriptor* getClassType();

    void resetSatelliteReload();
    void resetUAVReload();
     
     
    void addVehicleRadar(hfe::world::IObject* object);
     
    void removeVehicleRadar(hfe::world::IObject* object);
    int cycleZoom();
    void prepareOrder(int type);
    void clearOrder();                                   
     
    void setExpanded(bool expanded);
     
    bool isExpandedMap() /* RECON: unverified */ { return m_expandedMap; }         
     
    void setCenterLimits(float top);
    void setCurrentZoomCenter(hfe::Vec2 center);
    bool isOverheadZoomActive();
     
    int getCloseToControlPointTeam() const /* RECON: unverified */ { return m_fielda70; }  
private:
    friend class hfe::HudInformationLayer;
    friend class hfe::hud::BF2HudManager;
    friend struct hfe::hud::HudConsoleAccess;    
    friend class hfe::hud::HudKitSelection;
    friend class hfe::hud::HudCommander;
    friend class hfe::hud::HudVehicleInformation;  
    friend struct Bf2MenuMapNodeFixture;
    friend void ::dice::hfe::hud::dispatchHudMapApplyVehicleZoom(::dice::meme::Bf2MenuMapNode*);
     
    friend void dispatchMapSetSelectionWord(Bf2MenuMapNode*, int, unsigned int);
    friend class Bf2MiniMenuMapNode;
    void setMinimapTexture(std::string);
     
     
     
     
    void setMapStatic(bool isStatic);

public:
     
     
     
     
     
     
    bool setMiniPosForHud(float x, float y);               
    bool setMiniSizeForHud(float x, float y);              
    bool setMaxiPosForHud(float x, float y);               
    bool setMaxiSizeForHud(float x, float y);              
    bool setCommanderPosForHud(float x, float y);          
    bool setCommanderSizeForHud(float x, float y);         
    bool setZoomIconsForHud(bool enabled);                 
    void setControlPointFontForHud(std::string font);       
    void setControlPointFontColorForHud(float red, float green,
                                        float blue, float alpha);  
     
     
    bool mapRecenterForCommander(float x, float y);

     
    void setPaintKitForHud(int kit);                       
    void setPaintAllKitsForHud();                          
    void setPaintVehicleForHud(int type);                  
    void setPaintAllVehiclesForHud();                      
    void toggleShowKitsForHud();                           
private:
    void setTeamFlagTexture(std::string, int team);
    void setControlPointTexture(std::string, int team);
    void setControlPointBaseTexture(std::string, int team);
    void releaseMinimapTexture();
    void setAirstrikeMarker(hfe::Vec3, float duration);
    void setUAVMarker(hfe::Vec3, float duration);
     
     
    void setSuppliesMarker(hfe::Vec3, float duration);
     
     
     
     
    void setField70c(float value);                         
    void setField718(float value, bool alsoField700);
    void setField704(float value);
    void clearVehicleDrops();
     
     
    void addVehicleDrop(int id, hfe::Vec3 position);
    void removeTimedMarker(int networkId);
     
    hfe::Vec2 getPointerMapPosition(System*);
     
     
    hfe::Vec2 mapPointerToMapCoordinates(hfe::Vec2 pointer, hfe::Vec2 scale);
    bool pickSpawnGroup(float scale, hfe::Vec2 position, float maxDistance);
     
    bool pickSquadRequest(float scale, hfe::Vec2 position, float maxDistance);
     
     
    unsigned short pickEnemyVehicle(float scale, hfe::Vec2 position, float maxDistance);
     
     
    int pickPlayer(float scale, float x, float y, float maxDistance);
    void setPlayerPosition(hfe::Vec2, float heading);
     
     
     
    void setPlayerHeading(float heading);
     
    void updateBlinkPulse(float delta);
    void updateTimedMarkers(float delta);
    void updateSatelliteScan(float delta);
    void updateUav(float delta);
    void retireStaleVehicleDrops();
     
     
    float zoomExponentTarget();                            
    int applyZoom(int level, bool remember);               
    hfe::Vec2 getZoomScale(bool selectedLevel);            
    hfe::Vec2 getMapCenterOffset();                        
    void updateCommanderZoom();
    bool snapOrderToControlPoint(float scale, hfe::Vec2 position, float distance);
    bool updateOrder(hfe::SquadOrder*& order, int type, float scale,
                     hfe::Vec2 position, unsigned short target);
     
    void applyFilterSet(const std::bitset<43>* set);
     
    virtual void handleHudEvent(unsigned int id, hfe::EventNode* node, void* data);
     
     
     
     
     
    virtual void setHudMode(int mode);                     
     
    void applyPlayerRoleFilters(hfe::world::IPlayer* player);
    void resetMapFilterBits();
     
    virtual void recenterOnPlayer();
    virtual void setViewCenter(hfe::Vec2 position);        
    virtual void updateViewBounds();                       
    virtual void setZoom(int level, bool remember);        
     
     
     
     
    virtual bool isMapFilterEnabled(unsigned int type);
    virtual bool shouldScaleMapIcon(unsigned int type);
    virtual bool shouldUseSecondaryIconTexture();          
     
     
    virtual void setSquadRequestType(int squad, int type);          
     
     
    virtual int getSquadRequestType(int squad);                     
     
     
    virtual TextureHandle getSupportRequestTexture(int eventId);
     
    virtual TextureHandle getSquadNumberIcon(int squad);
     
    virtual bool addOrderIcons(hfe::SquadOrder* order, int squad, int leaderNetworkId,
                               int kind, const Rect* bounds);
     
     
    virtual void styleOrderIcons(int kind, MapLineRecord* line, MapIconRecord* marker,
                                 bool active);
     
    virtual void update(float delta);                      
    virtual TextureHandle timedMarkerTexture(unsigned int id);  
    virtual hfe::Vec2 timedMarkerSize(unsigned int id);     
    virtual bool populateNetworkIcon(int id, MapIconRecord* icon,
                                     bool asPlayer);        
    virtual void colorMapIcon(hfe::world::IPlayer* player,
                              MapIconRecord* icon, int type,
                              bool compareTeam);            
    virtual TextureHandle getSmallSquadIcon(int squadId);   
    virtual void paintMapIcon(hfe::Vec2 position, float rotation,
                              hfe::Vec2 size, uintptr_t texture, System* system,
                              const Rect* adjusted, const Rect* bounds,
                              const Color* color, RenderContext* context);
    virtual void paintMapIcons(System* system, const Rect* adjusted,
                               const Rect* bounds, RenderContext* context);
    virtual void collectLocalPlayerIcon();                 
    virtual void populateVehicleMapIcon(hfe::world::IObject* object,
                                        MapIconRecord* icon,
                                        bool* unused,
                                        bool spotted);
    virtual void populatePlayerMapIcon(hfe::world::IPlayer* player,
                                       MapIconRecord* icon,
                                       bool* headingOut,
                                       bool* rotateOut,
                                       bool showKit,
                                       bool specialRoleIcons,
                                       bool spotted);
    virtual void populateControlPointMapIcon(MapIconRecord* icon,
                                              int team,
                                              bool useTeamTexture,
                                              std::string mapName,
                                              bool notCapturable,
                                              bool cachePresent,
                                              bool localCaptureActive);  
    virtual TextureHandle getLeaderMapIcon(int squadId, int sizeIndex);
     
    void setCommanderZoom(int level, bool remember);
     
     
     
     
     
     
     
    int& savedZoomSlot(int type);
     
     
     
     
    hfe::Vec2 mapViewExtent();
     
     
     
     
     
    void applyMenuMapAlphas();
    void clearOverheadCamera();
    void applySquadViewTail(int mode);
    void handleCoreEvent(unsigned int id, hfe::EventNode* node, void* data);

     
     
    void updateFilterActiveFlags();
    void updatePaintCenter();
    void drawMapTexture(TextureHandle texture, const Rect* adjusted, const Rect* bounds,
                        System* system, RenderContext* context);
    void drawMapTint(TextureHandle texture, const Color* color, const Rect* adjusted,
                     const Rect* bounds, System* system, RenderContext* context);
     
    void updateSupplyLine(System* system);
    void drawSupplyLine(const Rect* adjusted, const Rect* bounds,
                        System* system, RenderContext* context);
    void loadSupplyLineTextures(System* system);
    void advanceSupplyLineGroup();
    bool updateCombatAreaTexture(bool measureOnly);
    void drawCombatAreaTexture(TextureHandle texture, const Rect* adjusted,
                               const Rect* bounds, System* system,
                               RenderContext* context);
    void drawMapBorder(const Rect* adjusted, const Rect* bounds,
                       System* system, RenderContext* context);
    void clearMapIcons();
    void collectSupplyLineIcons(const Rect* bounds);
    float getZoomExponent(int level);
    void addMapIcon(unsigned int type, MapIconRecord& icon);
     
     
     
     
    void makeWorldSupplyLineRecord(MapIconRecord& output, const Rect* bounds,
                                   const hfe::Vec3& source,
                                   const hfe::Vec3& target);
    void projectWorldPosition(hfe::Vec3 position, MapIconRecord* output);
    void projectWorldPosition(hfe::Vec3 position, hfe::Vec2* output);
    void screenCoordinatesToMap(const hfe::Vec2& input,
                                hfe::Vec2& output);
    void mapCoordinatesToScreen(hfe::Vec2& output, const hfe::Vec2& input);
    bool containsRadarPlayer(int playerId);
    bool separateLabelPosition(hfe::Vec2* position, const std::vector<hfe::Vec2>& occupied,
                               float horizontalDistance, float verticalDistance);
    void clampProjectedPosition(hfe::Vec2 unused,
                                MapIconRecord* icon);
    void projectObject(hfe::world::IObject* object,
                       MapIconRecord* icon, bool heading);
    unsigned int remapMapIconType(unsigned int type, TextureHandle texture,
                                  bool timed, float* rotation);
    void addTimedMarker(int networkId, hfe::Vec2 position,
                        MapIconRecord icon, float duration,
                        float field20, float field24,
                        float field18, int kind);
    bool resolveTimedMarker(int networkId, hfe::world::IPlayer* player,
                            MapIconRecord* icon, bool* rotate,
                            bool* secondary, int* type);
    void updateSatelliteTarget(hfe::world::IObject* object,
                               int networkId, TextureHandle texture);
    void updateUavTarget(hfe::world::IObject* object,
                         int networkId, TextureHandle texture);
     
     
    void addUavObject(hfe::world::IObject* object);
     
    void removeUavObject(unsigned int networkId);
    void collectIconFamily783F90();
    void collectControlPointIcons(bool supplyLine);
     
    void collectSquadOrderIcons(const Rect* bounds);
    void collectCommanderOrderIcons(const Rect* bounds);
    void collectRequestIcons(const Rect* bounds);
     
    int getSquadLeaderNetworkId(int squad);                
    hfe::Vec2 networkIdToMap(int networkId, float scale);  
    void completeLineRecord(float scale, MapLineRecord* line);
    void collectIconFamily783440();
     
    void collectSquadRequestIcons();
    void addSquadRequestIcon(unsigned int type, hfe::world::IPlayer* player,
                             const MapIconRecord* icon);
    void collectIconFamily77E500();
     
     
    void collectSpawnGroupIcons();
    void collectIconFamily7820E0();
    void collectIconFamily77FC30();
    void collectAirstrikeIcon();                          
    void collectSuppliesIcon();                           
    void collectVehicleDropIcon(const MapVehicleDrop*);   
    void drawSatellite(System*, const Rect*, RenderContext*);
    void drawMapShadow(TextureHandle texture, const Rect*, System*, RenderContext*);
    void drawMapFrame(TextureHandle texture, const Rect*, System*, RenderContext*);
    void drawControlPointLabels(System*, const NodeState*, const Rect*,
                                const Rect*, RenderContext*);
    hfe::geom::IMemeTexture* combatAreaTexture() const;

     
    int m_squadRequestTypes[10];                           
    uint32_t m_field068;                              
    bool m_field06c;                                      
    uint8_t m_field06d[3];                            
    uint32_t m_field070[3];                           
    bool m_field07c, m_field07d, m_field07e, m_field07f;   
    bool m_playerTeamPresent[2];                          
    uint8_t m_field082[2];                           
    float m_worldToMapScale;                              
    float m_field088;                                     
     
    uint32_t m_field08c[4];                           
    bool m_field09c, m_field09d;                           
    uint8_t m_field09e[2];                            
    uint32_t m_field0a0[2];                           
    std::vector<MapIconRecord> m_icons[43];                
    System* m_system;                                     
    uint32_t m_field35c;                              
    hfe::SquadOrder* m_order;                             
    bool m_field364;                                      
    uint8_t m_field365[3];
    int m_orderPointCount;
    bool m_field36c;                                      
    bool m_mapFilterActive[32];                            
    bool m_showKitsOnMap;                                  
    uint8_t m_field38e[2];                            
    std::bitset<43> m_filterStates[6];                     
     
     
    std::bitset<39> m_field3c0;                            
    std::bitset<43> m_filterSets[7][6];                     
    hfe::Vec2 m_iconScales[43];                            
    float m_field670;                                     
    int m_field674;                                       
    int m_field678;                                       
    float m_field67c, m_field680;                          
    bool m_field684;                                      
    uint8_t m_field685[7];                            
    bool m_field68c, m_field68d, m_expandedMap;             
    uint8_t m_field68f;                               
    bool m_field690;                                      
    bool m_commanderMode, m_squadMode;                     
    uint8_t m_field693;                               
    float m_field694, m_currentZoomExponent;
    int m_field69c[10];                                   
    int m_savedZoom, m_savedCommanderZoom, m_savedSquadZoom;  
    int m_zoomLevel;                                      
    int m_zoomDisplay;                                    
    float m_zoomExponents[3][3];                          
    float m_field6fc;                                     
    float m_field700, m_field704;                          
    float m_field708[4];                                  
    float m_field718;                                     
     
    uint32_t m_field71c[2];                           
    float m_wobbleTime;                                    
    uint32_t m_field728;                              
    float m_field72c, m_field730, m_field734;              
    float m_controlPointSnapDistance;                     
     
     
     
     
    bool m_mapStatic;                                      
    uint8_t m_field73d[3];                            
     
     
    hfe::Vec2 m_miniViewOffset;                            
    hfe::Vec2 m_field748;                                  
    hfe::Vec2 m_field750;                                  
    float m_field758;                                     
     
    float m_field75c;                                      
    float m_delayedMapAngle;                              
     
    float m_field764[2];                                   
    float m_field76c;                                     
     
    float m_field770;                                      
    bool m_field774, m_field775, m_field776, m_field777;   
    hfe::Vec2 m_field778;                                 
    hfe::Vec2 m_field780;                                 
    hfe::Vec2 m_field788;                                 
    hfe::Vec2 m_field790;                                 
    hfe::Vec2 m_field798;                                 
    hfe::Vec2 m_field7a0;                                 
    hfe::Vec2 m_field7a8;                                 
    hfe::Vec2 m_field7b0;                                 
     
     
    hfe::Vec2 m_textureSize;                               
    hfe::Vec2 m_field7c0;                                  
    hfe::Vec2 m_centers[3];                                
    hfe::Vec2 m_commanderPosition;                         
    hfe::Vec2 m_field7e8;                                  
    hfe::Vec2 m_viewCenter;                                
    bool m_overheadZoomActive;                            
    bool m_field7f9;                                      
    uint8_t m_field7fa[2];                            
    TextureHandle m_field7fc[10];                          
     
    TextureHandle m_squadNumberIcons[10];                  
    TextureHandle m_field84c[20];                          
    TextureHandle m_field89c;                             
    TextureHandle m_field8a0;                             
    TextureHandle m_defaultMinimapTexture;                
    TextureHandle m_field8a8[23];                         
    TextureHandle m_controlPointTextures[3];              
    TextureHandle m_controlPointBaseTextures[3];          
    TextureHandle m_teamFlagTextures[3];                  
    TextureHandle m_field928[4];                          
    TextureHandle m_minimapTexture;                       
    TextureHandle m_field93c[26];                         
    int m_spawnGroup;                                     
    TextureHandle m_field9a8[13];                         
    bool m_field9dc;                                      
    uint8_t m_field9dd[3];
    uint32_t m_field9e0[3];                           
    std::list<MapField09ec> m_field9ec;                     
    std::vector<MapTimedMarker> m_timedMarkers;            
     
    float m_fielda08;                                      
    float m_fielda0c, m_fielda10;                          
    float m_fielda14;                                      
    bool m_fielda18;                                      
    uint8_t m_fielda19[3];
    uint32_t m_fielda1c, m_fielda20;                   
    float m_fielda24, m_fielda28, m_fielda2c;              
    float m_fielda30;                                      
    std::list<int> m_fielda34;                             
    std::list<std::string> m_fielda40;                     
    bool m_fielda4c;                                      
    uint8_t m_fielda4d[3];
    float m_fielda50, m_fielda54, m_fielda58, m_fielda5c;  
    float m_minCenterY, m_maxCenterY, m_minCenterX, m_maxCenterX;  
    int m_fielda70;                                       
    bool m_fielda74, m_fielda75, m_fielda76, m_fielda77;   
    uint8_t m_fielda78[3];                            
    bool m_fielda7b;                                      
    bool m_satelliteReloading, m_satelliteActive;          
    uint8_t m_fielda7e[2];
    float m_fielda80, m_fielda84, m_fielda88;              
    float m_fielda8c;                                       
    TextureHandle m_fielda90;                             
    TextureHandle m_fielda94;                             
    float m_satelliteScanX, m_satelliteScanY;               
    int m_satelliteLineSize;                              
    float m_satelliteReloadRemaining;                     
    float m_satelliteReloadFraction, m_fieldaac;           
    hfe::Vec3 m_uavPosition;                              
    float m_fieldabc, m_fieldac0, m_fieldac4;               
    float m_uavReloadRemaining;                           
    bool m_uavActive;                                     
    int m_uavRadius;                                      
    TextureHandle m_uavTexture, m_uavIcon;                
    float m_uavReloadFraction;                            
    bool m_uavReloading;                                  
    float m_uavActiveTime;                                
    bool m_uavState;                                      
    float m_fieldaec, m_fieldaf0;                          
    hfe::Vec3 m_airstrikePosition;                         
    bool m_airstrikeActive;                               
    TextureHandle m_airstrikeTexture, m_artilleryIcon;     
    float m_fieldb0c, m_fieldb10;                          
    hfe::Vec3 m_suppliesPosition;                         
    bool m_suppliesActive;                                
    TextureHandle m_suppliesTexture;                      
    float m_fieldb28;                                      
    std::list<MapVehicleDrop> m_vehicleDrops;              
    std::map<unsigned int, hfe::world::IObject*> m_uavObjects;  
    int m_fieldb44, m_fieldb48;                            
    Color m_fieldb4c;
    Rect m_fieldb5c;                                       
    bool m_fieldb70;                                      
    uint8_t m_fieldb71[3];
    hfe::Vec2 m_mapOffset, m_mapExtent;                     
    float m_fieldb84;                                     
    int m_selectedRequestSquad;                           
    int m_selectedRequestType;                            
    hfe::OrderType m_selectedRequestOrderType;              
     
    bool m_fieldb94, m_fieldb95;                           
    uint8_t m_fieldb96[2];
    uint32_t m_fieldb98;                              
    uint32_t m_fieldb9c, m_fieldba0;                   
     
    TextureHandle m_supplyLineTextures[20];                
    std::list<int> m_controlPointIds;                      
    std::list<int> m_fieldc00;                             
    uint32_t m_fieldc0c[18];                          
    std::map<unsigned int, hfe::world::IControlPoint*> m_controlPoints;  
     
    uint32_t m_fieldc60;                              
    uintptr_t m_fieldc64;                             
    Color m_fieldc68;                                     
    float m_fieldc78, m_fieldc7c;                          
};

 
 
void mapCoordinatesToWorld(hfe::Vec3& output, const hfe::Vec2& position);
 
void worldCoordinatesToMap(const hfe::Vec3& position, hfe::Vec2& output);
 
hfe::Vec3 mapCoordinatesToGround(const hfe::Vec2& coordinates, bool normalized);
 
 
void dispatchMapSetSelectionWord(Bf2MenuMapNode*, int, unsigned int);  
} }
#endif
#endif
