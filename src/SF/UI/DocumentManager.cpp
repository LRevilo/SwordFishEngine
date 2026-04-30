// DocumentManager.cpp
#include "SF/UI/DocumentManager.h"
#include <set>
#include <algorithm>

namespace SF {

bool DocumentHandle::IsValid() const {
    if (!Manager || Index == UINT32_MAX) return false;
    return Manager->GetSlot(Index).Generation == Generation;
}

DocumentHandle::operator bool()        const { return IsValid(); }  

Rml::ElementDocument* DocumentHandle::Get() const {
    if (!IsValid()) return nullptr;
    return Manager->GetSlot(Index).Doc;
}        


DocumentSlot& DocumentHandle::operator*()  const { return Manager->GetSlot(Index); }
DocumentSlot* DocumentHandle::operator->() const { return &Manager->GetSlot(Index); }

// --- internals
uint32_t DocumentManager::AllocSlot() {
    if (!m_FreeList.empty()) {
        uint32_t index = m_FreeList.back();
        m_FreeList.pop_back();
        return index;
    }
    m_Slots.emplace_back();
    return m_Slots.size() - 1;
} 

void DocumentManager::ApplyWindowProperties(Rml::ElementDocument* doc, const UIWindowData& data) {
    if (!doc) return;
    if (auto title_el = doc->GetElementById("title_text")) title_el->SetInnerRML(data.title);
    doc->SetProperty("left",    Rml::String(std::to_string(data.x) + "px"));
    doc->SetProperty("top",     Rml::String(std::to_string(data.y) + "px"));
    doc->SetProperty("width",   Rml::String(std::to_string(data.w) + "px"));
    doc->SetProperty("height",  Rml::String(std::to_string(data.h) + "px"));
    doc->SetProperty("z-index", Rml::String(std::to_string(data.z)));
}


// --- documents
DocumentHandle DocumentManager::RegisterFromFile(Rml::Context* ctx, fs::path path, std::string dataModel) {
    uint32_t index     = AllocSlot();
    DocumentSlot& slot = m_Slots[index];
    slot.Doc           = ctx->LoadDocument(path.string());
    slot.Path          = std::move(path);
    slot.DataModel     = std::move(dataModel);
    slot.FromMemory    = false;
    if (slot.Doc) {
        m_DocToSlotIndex[slot.Doc] = index;
        slot.Doc->Show();
    }
    return { this, index, slot.Generation };
}

DocumentHandle DocumentManager::RegisterFromMemory(Rml::Context* ctx, std::string src, std::string dataModel) {
    uint32_t index     = AllocSlot();
    DocumentSlot& slot = m_Slots[index];
    slot.Doc           = ctx->LoadDocumentFromMemory(src);
    slot.Src           = std::move(src);
    slot.DataModel     = std::move(dataModel);
    slot.FromMemory    = true;
    if (slot.Doc) {
        m_DocToSlotIndex[slot.Doc] = index;
        slot.Doc->Show();
    }
    return { this, index, slot.Generation };
}

void DocumentManager::Unregister(DocumentHandle handle) {
    if (!handle.IsValid()) return;
    DocumentSlot& slot = m_Slots[handle.Index];
    m_DocToSlotIndex.erase(slot.Doc);
    slot.Doc           = nullptr;
    slot.Path.clear();
    slot.Src           = {};
    slot.DataModel     = {};
    slot.FromMemory    = false;
    slot.Generation++;
    m_FreeList.push_back(handle.Index);
}



 
// --- windows management
DocumentHandle DocumentManager::CreateWindowDocument(Rml::Context* ctx, const fs::path& path, UIWindowData window_data) {
    DocumentHandle handle = RegisterFromFile(ctx, path);
    if (!handle) return {};
    DocumentSlot& slot = m_Slots[handle.Index];
    slot.Window        = window_data;
    ApplyWindowProperties(slot.Doc, window_data);
    return handle;
}

UIWindowData* DocumentManager::GetWindowData(Rml::ElementDocument* doc) {
    auto it = m_DocToSlotIndex.find(doc);
    if (it == m_DocToSlotIndex.end()) return nullptr;
    DocumentSlot& slot = m_Slots[it->second];
    return slot.Window.has_value() ? &slot.Window.value() : nullptr;
}

void DocumentManager::ClampAllWindows(Rml::Context* ctx) {
    if (!ctx) return;
    Rml::Vector2i screen = ctx->GetDimensions();  
    int min_visible   = 20;

    // TODO: fix this hardcoding
    int header_height = 27;     

    for (auto& slot : m_Slots) {
        if (!slot.Doc || !slot.Window) continue;
        UIWindowData& data = *slot.Window;
        data.y = std::max(0, std::min(data.y, screen.y - header_height));
        data.x = std::max(min_visible - data.w, std::min(data.x, screen.x - min_visible));
        slot.Doc->SetProperty("left",   Rml::String(std::to_string(data.x) + "px"));
        slot.Doc->SetProperty("top",    Rml::String(std::to_string(data.y) + "px"));
        slot.Doc->SetProperty("width",  Rml::String(std::to_string(data.w) + "px"));
        slot.Doc->SetProperty("height", Rml::String(std::to_string(data.h) + "px"));
    }
}

void DocumentManager::IncrementZIndex(Rml::ElementDocument* doc, UIWindowData* data) {
    m_MaxZIndex++;
    if (m_MaxZIndex > 2000000000) ResetZIndex();
    doc->SetProperty("z-index", Rml::String(std::to_string(m_MaxZIndex)));
    data->z = m_MaxZIndex;
    doc->PullToFront();
}

void DocumentManager::ResetZIndex() {
    std::vector<DocumentSlot*> windows;
    for (auto& slot : m_Slots) {
        if (slot.Doc && slot.Window)
            windows.push_back(&slot);
    }
    std::sort(windows.begin(), windows.end(), [](DocumentSlot* a, DocumentSlot* b) {
        return a->Window->z < b->Window->z;
    });
    for (size_t i = 0; i < windows.size(); ++i) {
        int compact_z = (int)(i + 1);
        windows[i]->Window->z = compact_z;
        windows[i]->Doc->SetProperty("z-index", Rml::String(std::to_string(compact_z)));
    }
    m_MaxZIndex = (int)windows.size();
}

// --- HOT RELOADING
void DocumentManager::StartHotReload(const std::filesystem::path& watchDirectory) {
    if (m_IsRunning) return;
    m_WatchDirectory = watchDirectory;
    m_IsRunning = true;
    m_Worker = std::thread([this]() { HotReloadLoop(); });
}

void DocumentManager::StopHotReload() {
    m_IsRunning = false;
    if (m_Worker.joinable()) m_Worker.join();
}

// Gather a batch for file paths that have change
void DocumentManager::HotReloadLoop() {
    while (m_IsRunning) {
        std::vector<std::filesystem::path> current_batch;

        if (std::filesystem::exists(m_WatchDirectory)) {
            for (auto& entry : std::filesystem::recursive_directory_iterator(m_WatchDirectory)) {
                if (!entry.is_regular_file()) continue;

                const std::filesystem::path& path = entry.path();
                auto last_write = std::filesystem::last_write_time(path);

                // Try find the path in the timestamp map
                // If found, check if timestamps are different -> push this path into the 'batch'
                // else, add the path to the map and set the value to its last write time
                auto it = m_FileTimestamps.find(path);
                if (it != m_FileTimestamps.end()) {
                    if (it->second != last_write) {
                        it->second = last_write;
                        current_batch.push_back(path);
                    }
                } else {
                    m_FileTimestamps[path] = last_write;
                }
            }
        }

        if (!current_batch.empty())
            m_PathBatchQueue.push(std::move(current_batch));

        std::this_thread::sleep_for(std::chrono::milliseconds(m_HotReloadIntervalMs.load()));
    }
}

void DocumentManager::ProcessReloads(Rml::Context* ctx) {
    if (!m_PathBatchQueue.peek()) return;

    std::set<std::filesystem::path> unique_changed_paths;
    std::vector<std::filesystem::path> batch;

    bool has_style_sheet_change = false; 
    // pop the batches of changed file paths from the ring buffer
    while (m_PathBatchQueue.pop(batch)) {
        for (auto& path : batch) {
            has_style_sheet_change |= (path.extension() == ".rcss");
            unique_changed_paths.insert(std::move(path));
        }
        batch.clear();
    }

    if (has_style_sheet_change) Rml::Factory::ClearStyleSheetCache();

    for (uint32_t i = 0; i < m_Slots.size(); ++i) {
        DocumentSlot& slot = m_Slots[i];
        if (!slot.Doc) continue;

        if (!has_style_sheet_change) {
            if (slot.FromMemory) continue;
            if (!unique_changed_paths.count(slot.Path)) continue;
        }
        m_DocToSlotIndex.erase(slot.Doc);  

        ctx->UnloadDocument(slot.Doc);
        slot.Doc = slot.FromMemory
            ? ctx->LoadDocumentFromMemory(slot.Src)
            : ctx->LoadDocument(slot.Path.string());

        if (slot.Doc) {
            m_DocToSlotIndex[slot.Doc] = i;  

            if (!slot.DataModel.empty())  { slot.Doc->SetAttribute("data-model", slot.DataModel);}
            if (slot.Window)              { ApplyWindowProperties(slot.Doc, *slot.Window);}   

            slot.Doc->Show();
        }
    }
}


} // namespace SF
