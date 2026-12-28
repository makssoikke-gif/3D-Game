#include <jni.h>
#include <android/native_window_jni.h>
#define VK_USE_PLATFORM_ANDROID_KHR
#include <vulkan/vulkan.h>

#include <cstdint>

namespace {
VkInstance g_instance = VK_NULL_HANDLE;
VkSurfaceKHR g_surface = VK_NULL_HANDLE;
ANativeWindow* g_window = nullptr;
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_pqg_game_MainActivity_nativeStart(JNIEnv* env, jobject, jobject surface) {
    if (g_instance != VK_NULL_HANDLE) {
        return env->NewStringUTF("Vulkan already initialized");
    }

    g_window = ANativeWindow_fromSurface(env, surface);
    if (g_window == nullptr) return env->NewStringUTF("Failed to acquire Android surface");

    VkApplicationInfo app_info{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app_info.pApplicationName = "PQG";
    app_info.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
    app_info.pEngineName = "PQG Engine";
    app_info.engineVersion = VK_MAKE_VERSION(0, 1, 0);
    app_info.apiVersion = VK_API_VERSION_1_1;

    const char* extensions[] = {
        VK_KHR_SURFACE_EXTENSION_NAME,
        VK_KHR_ANDROID_SURFACE_EXTENSION_NAME
    };
    VkInstanceCreateInfo create_info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    create_info.pApplicationInfo = &app_info;
    create_info.enabledExtensionCount = 2;
    create_info.ppEnabledExtensionNames = extensions;

    VkResult result = vkCreateInstance(&create_info, nullptr, &g_instance);
    if (result != VK_SUCCESS) {
        ANativeWindow_release(g_window);
        g_window = nullptr;
        return env->NewStringUTF("Vulkan instance creation failed");
    }

    VkAndroidSurfaceCreateInfoKHR surface_info{VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR};
    surface_info.window = g_window;
    result = vkCreateAndroidSurfaceKHR(g_instance, &surface_info, nullptr, &g_surface);
    if (result != VK_SUCCESS) {
        vkDestroyInstance(g_instance, nullptr);
        g_instance = VK_NULL_HANDLE;
        ANativeWindow_release(g_window);
        g_window = nullptr;
        return env->NewStringUTF("Vulkan Android surface creation failed");
    }

    std::uint32_t count = 0;
    result = vkEnumeratePhysicalDevices(g_instance, &count, nullptr);
    if (result != VK_SUCCESS || count == 0) {
        vkDestroySurfaceKHR(g_instance, g_surface, nullptr);
        g_surface = VK_NULL_HANDLE;
        vkDestroyInstance(g_instance, nullptr);
        g_instance = VK_NULL_HANDLE;
        ANativeWindow_release(g_window);
        g_window = nullptr;
        return env->NewStringUTF("Vulkan surface created, but no physical device was found");
    }

    return env->NewStringUTF("Vulkan Android surface ready — physical-device enumeration successful");
}

extern "C" JNIEXPORT void JNICALL
Java_com_pqg_game_MainActivity_nativeStop(JNIEnv*, jobject) {
    if (g_instance != VK_NULL_HANDLE) {
        if (g_surface != VK_NULL_HANDLE) {
            vkDestroySurfaceKHR(g_instance, g_surface, nullptr);
            g_surface = VK_NULL_HANDLE;
        }
        vkDestroyInstance(g_instance, nullptr);
        g_instance = VK_NULL_HANDLE;
    }
    if (g_window != nullptr) {
        ANativeWindow_release(g_window);
        g_window = nullptr;
    }
}
