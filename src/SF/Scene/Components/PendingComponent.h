#pragma once
#include <functional>

namespace SF {

struct PendingComponent
{
    std::move_only_function<bool()> AddComponentCondition;
    std::move_only_function<void()> AddComponentFunction;
};

} // namespace SF
