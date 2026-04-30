// EntityViewerTypes.h
#pragma once
#include <string>
#include <vector>

namespace SF {



struct Field {
    std::string  key;
    std::string  type;     
    std::string  value;       // used for Readonly, Address, Enum
    float        x = 0.0f;   // used for Vec3
    float        y = 0.0f;
    float        z = 0.0f;
    bool         bool_value = false;
    bool         dirty      = false;
    std::vector<std::string> options; // used for Enum
};

struct FieldGroup {
    std::string        label;
    std::vector<Field> fields;
    bool               collapsed = false;
};

struct EntityEntry {
    uint32_t     id;
    std::string  name;
    std::string  tag;
    bool         selected = false;
};

struct ComponentEntry {
    std::string  name;
    std::string  dot_style; // e.g. "background-color: #2a9d7c;"
    bool         selected = false;
};

} // namespace SF
