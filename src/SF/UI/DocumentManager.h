// DocumentManager.h
#pragma once
#include <RmlUi/Core.h>
#include <vector>
#include <string>
#include <filesystem> 

// for hot reloading
#include <map>
#include <atomic>
#include <thread>
#include "SF/Core/RingBuffer.h"
#include "SF/UI/UIWindowData.h" 
#include <optional>

namespace SF {

namespace fs = std::filesystem;

class DocumentManager;

struct DocumentSlot {
    Rml::ElementDocument*       Doc        = nullptr;
    fs::path                    Path       = {};
    std::string                 Src        = {};
    std::string                 DataModel  = {};
    bool                        FromMemory = false;
    std::optional<UIWindowData> Window;
    uint32_t                    Generation = 0;
};

struct DocumentHandle {
    DocumentManager* Manager    = nullptr;
    uint32_t         Index      = UINT32_MAX;
    uint32_t         Generation = 0;

    bool                  IsValid()    const;
    explicit operator     bool()       const;
    Rml::ElementDocument* Get()        const;
    DocumentSlot&         operator*()  const;
    DocumentSlot*         operator->() const;
};

class DocumentManager {
public:
    DocumentHandle RegisterFromFile(Rml::Context* ctx, fs::path path,  std::string dataModel = {});
    DocumentHandle RegisterFromMemory(Rml::Context* ctx, std::string src, std::string dataModel = {}); 
    DocumentHandle CreateWindowDocument(Rml::Context* ctx, const fs::path& path, UIWindowData window_data);     

    void           Unregister(DocumentHandle handle);

    UIWindowData*  GetWindowData(Rml::ElementDocument* doc);
    void           ClampAllWindows(Rml::Context* ctx);
    void           IncrementZIndex(Rml::ElementDocument* doc, UIWindowData* data);
    void           ResetZIndex();



    DocumentSlot&       GetSlot(size_t index)       { return m_Slots[index]; }
    const DocumentSlot& GetSlot(size_t index) const { return m_Slots[index]; }
    std::vector<DocumentSlot>& GetSlots()           { return m_Slots; }

 

   void StartHotReload(const std::filesystem::path& watchDirectory);
   void StopHotReload();

   void ProcessReloads(Rml::Context* ctx);


private: 
    void HotReloadLoop();
    void ApplyWindowProperties (Rml::ElementDocument* doc, const UIWindowData& data);

    uint32_t AllocSlot();

    std::vector<DocumentSlot>   m_Slots;
    std::vector<uint32_t>       m_FreeList;  

    std::unordered_map<Rml::ElementDocument*, uint32_t> m_DocToSlotIndex;
    int m_MaxZIndex = 1;

    // hot reload
    std::filesystem::path        m_WatchDirectory;
    std::atomic<bool>            m_IsRunning { false };
    std::thread                  m_Worker;  
    std::atomic<uint32_t>        m_HotReloadIntervalMs {100};
    std::map<fs::path, fs::file_time_type> m_FileTimestamps;
    RingBuffer<std::vector<fs::path>, 256> m_PathBatchQueue;
};   



} // namespace SF
