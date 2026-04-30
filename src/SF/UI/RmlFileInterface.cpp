#include "SF/UI/RmlFileInterface.h"
#include <fstream>

namespace SF {


Rml::FileHandle RmlFileInterface::Open(const Rml::String& path) {
    std::ifstream* f = new std::ifstream( path, std::ios::binary);
    if (!f->is_open()) {
        delete f;
        return 0; // invalid handle
    }
    return reinterpret_cast<uintptr_t>(f);
}

void RmlFileInterface::Close(Rml::FileHandle file) {
    delete reinterpret_cast<std::ifstream*>(file);
}

size_t RmlFileInterface::Read(void* buffer, size_t size, Rml::FileHandle file) {
    auto* f = reinterpret_cast<std::ifstream*>(file);
    f->read(reinterpret_cast<char*>(buffer), size);
    return static_cast<size_t>(f->gcount());
}

bool RmlFileInterface::Seek(Rml::FileHandle file, long offset, int origin) {
    auto* f = reinterpret_cast<std::ifstream*>(file);
    std::ios_base::seekdir dir = std::ios::beg;
    if (origin == SEEK_CUR) dir = std::ios::cur;
    else if (origin == SEEK_END) dir = std::ios::end;
    f->seekg(offset, dir);
    return f->good();
}

size_t RmlFileInterface::Tell(Rml::FileHandle file) {
    auto* f = reinterpret_cast<std::ifstream*>(file);
    return static_cast<size_t>(f->tellg());
}


} // namespace SF
