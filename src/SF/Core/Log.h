#pragma once
#include <spdlog/spdlog.h> 
#include <spdlog/async.h>
#include <spdlog/sinks/stdout_color_sinks.h> 
#include <spdlog/sinks/basic_file_sink.h>
#include <cstdlib>

namespace SF {

// ---------------------------------------------------------------------------
// Log
// ---------------------------------------------------------------------------
// Thin wrapper around spdlog. Thread-safe, coloured console output.
// Call Log::Init() once at startup before any LOG calls.
// ---------------------------------------------------------------------------

namespace Log { 
    inline thread_local std::shared_ptr<spdlog::logger> ThreadLogger = nullptr;   
    inline auto FileSink = std::make_shared<spdlog::sinks::basic_file_sink_mt>("Engine/log.txt", true);

    inline void Init() {
        spdlog::init_thread_pool(8192, 1);
        auto sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        auto logger = std::make_shared<spdlog::async_logger>("engine",
            spdlog::sinks_init_list{sink, FileSink},
            spdlog::thread_pool(), spdlog::async_overflow_policy::overrun_oldest);
        logger->set_level(spdlog::level::trace);
        logger->set_pattern("[%H:%M:%S.%F] [%-7n] [%^%l%$] %v");
        spdlog::register_logger(logger);
        spdlog::set_default_logger(logger);
        ThreadLogger = logger;
    } 
    inline void Shutdown() {spdlog::shutdown();} 

    inline void SetThreadName(const std::string& name, bool suppress = false) {
        spdlog::drop(name);
        auto sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        auto logger = std::make_shared<spdlog::async_logger>(name,
            spdlog::sinks_init_list{sink, FileSink},
            spdlog::thread_pool(), spdlog::async_overflow_policy::overrun_oldest);
        logger->set_level(suppress ? spdlog::level::off : spdlog::level::trace);
        logger->set_pattern("[%H:%M:%S.%F] [%-7n] [%^%l%$] %v");
        spdlog::register_logger(logger);
        ThreadLogger = logger;
    }

    inline void SetSynchronous() {
        // Flush all pending async logs first
        spdlog::apply_all([](std::shared_ptr<spdlog::logger> l) { l->flush(); });

        // Shutdown the async thread pool
        spdlog::shutdown();

        auto sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();

        // Replace default logger with synchronous version
        auto logger = std::make_shared<spdlog::logger>("Shutdown",
            spdlog::sinks_init_list{sink, FileSink});
        logger->set_level(spdlog::level::trace);
        logger->set_pattern("[%H:%M:%S.%F] [%-7n] [%^%l%$] %v");
        spdlog::set_default_logger(logger);
        ThreadLogger = logger;
    }

    inline void Flush() {
        if (ThreadLogger) ThreadLogger->flush();
    }

}

// ---------------------------------------------------------------------------
// Logging macros — drop-in replacements for the old LOG macro
// ---------------------------------------------------------------------------

//  #ifdef NDEBUG
//      #define LOG(msg)       ((void)0)
//      #define LOG_WARN(msg)  ((void)0)
//      #define LOG_ERROR(msg) ((void)0)
//  #else
      #define LOG(...)       if(Log::ThreadLogger) Log::ThreadLogger->info(__VA_ARGS__)
      #define LOG_WARN(...)  if(Log::ThreadLogger) Log::ThreadLogger->warn(__VA_ARGS__)
      #define LOG_ERROR(...) if(Log::ThreadLogger) Log::ThreadLogger->error(__VA_ARGS__)
//  #endif

// ---------------------------------------------------------------------------
// Debug halt — platform specific
// ---------------------------------------------------------------------------

#if defined(_MSC_VER)
    #define DEBUG_HALT() __debugbreak()
#elif defined(__GNUC__) || defined(__clang__)
    #define DEBUG_HALT() __builtin_trap()
#else
    #define DEBUG_HALT() std::abort()
#endif

// ---------------------------------------------------------------------------
// ASSERT
// ---------------------------------------------------------------------------

#ifdef NDEBUG
    #define ASSERT(condition, msg) ((void)(condition))
#else
    #define ASSERT(condition, msg) \
        do { \
            if (!(condition)) { \
                spdlog::critical("ASSERT FAILED: {} ({}:{})", (msg), __FILE__, __LINE__); \
                DEBUG_HALT(); \
            } \
        } while (0)
#endif

// ---------------------------------------------------------------------------
// Vulkan error checking — only compiled if Vulkan headers are present
// ---------------------------------------------------------------------------

#if defined(VULKAN_H_) || defined(VOLK_H_) || defined(VULKAN_CORE_H_) || defined(VK_VERSION_1_0)

inline const char* GetVkResultString(VkResult result) {
    switch (result) {
        case VK_SUCCESS:                        return "VK_SUCCESS";
        case VK_NOT_READY:                      return "VK_NOT_READY";
        case VK_TIMEOUT:                        return "VK_TIMEOUT";
        case VK_EVENT_SET:                      return "VK_EVENT_SET";
        case VK_EVENT_RESET:                    return "VK_EVENT_RESET";
        case VK_INCOMPLETE:                     return "VK_INCOMPLETE";
        case VK_ERROR_OUT_OF_HOST_MEMORY:       return "VK_ERROR_OUT_OF_HOST_MEMORY";
        case VK_ERROR_OUT_OF_DEVICE_MEMORY:     return "VK_ERROR_OUT_OF_DEVICE_MEMORY";
        case VK_ERROR_INITIALIZATION_FAILED:    return "VK_ERROR_INITIALIZATION_FAILED";
        case VK_ERROR_DEVICE_LOST:              return "VK_ERROR_DEVICE_LOST";
        case VK_ERROR_MEMORY_MAP_FAILED:        return "VK_ERROR_MEMORY_MAP_FAILED";
        case VK_ERROR_LAYER_NOT_PRESENT:        return "VK_ERROR_LAYER_NOT_PRESENT";
        case VK_ERROR_EXTENSION_NOT_PRESENT:    return "VK_ERROR_EXTENSION_NOT_PRESENT";
        case VK_ERROR_FEATURE_NOT_PRESENT:      return "VK_ERROR_FEATURE_NOT_PRESENT";
        case VK_ERROR_INCOMPATIBLE_DRIVER:      return "VK_ERROR_INCOMPATIBLE_DRIVER";
        case VK_ERROR_TOO_MANY_OBJECTS:         return "VK_ERROR_TOO_MANY_OBJECTS";
        case VK_ERROR_FORMAT_NOT_SUPPORTED:     return "VK_ERROR_FORMAT_NOT_SUPPORTED";
        case VK_ERROR_SURFACE_LOST_KHR:         return "VK_ERROR_SURFACE_LOST_KHR";
        case VK_ERROR_NATIVE_WINDOW_IN_USE_KHR: return "VK_ERROR_NATIVE_WINDOW_IN_USE_KHR";
        case VK_SUBOPTIMAL_KHR:                 return "VK_SUBOPTIMAL_KHR";
        case VK_ERROR_OUT_OF_DATE_KHR:          return "VK_ERROR_OUT_OF_DATE_KHR";
        default:                                return "UNKNOWN_VK_ERROR";
    }
}

#ifdef NDEBUG
    #define VK_CHECK(x) ((void)(x))
    #define VK_OK(x)    ((x) == VK_SUCCESS)
#else
    #define VK_CHECK(x) \
        do { \
            VkResult err = (x); \
            if (err != VK_SUCCESS) { \
                spdlog::critical("VULKAN ERROR: {} ({}) at {}:{}", \
                    GetVkResultString(err), (int)err, __FILE__, __LINE__); \
                DEBUG_HALT(); \
            } \
        } while (0)

    inline bool VkOkCheck(VkResult err, const char* file, int line) {
        if (err != VK_SUCCESS) {
            spdlog::error("VULKAN ERROR: {} ({}) at {}:{}", \
                GetVkResultString(err), (int)err, file, line);
            DEBUG_HALT();
        }
        return err == VK_SUCCESS;
    }
    #define VK_OK(x) VkOkCheck((x), __FILE__, __LINE__)
#endif

#endif // Vulkan detection

} // namespace SF
