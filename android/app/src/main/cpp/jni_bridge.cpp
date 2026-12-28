#include <jni.h>
#include <android/native_window_jni.h>
#include <vulkan/vulkan.h>

#include <string>
#include <vector>

namespace {
VkInstance g_instance = VK_NULL_HANDLE;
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

    const VkResult result = vkCreateInstance(&create_info, nullptr, &g_instance);
    if (result != VK_SUCCESS) {
        ANativeWindow_release(g_window);
        g_window = nullptr;
        return env->NewStringUTF("Vulkan instance creation failed");
    }

    std::uint32_t count = 0;
    const VkResult enumerate_result = vkEnumeratePhysicalDevices(g_instance, &count, nullptr);
    if (enumerate_result != VK_SUCCESS || count == 0) {
        vkDestroyInstance(g_instance, nullptr);
        g_instance = VK_NULL_HANDLE;
        ANativeWindow_release(g_window);
        g_window = nullptr;
        return env->NewStringUTF("Vulkan initialized, but no physical device was found");
    }

    return env->NewStringUTF("Vulkan ready — device enumeration successful");
}

extern "C" JNIEXPORT void JNICALL
Java_com_pqg_game_MainActivity_nativeStop(JNIEnv*, jobject) {
    if (g_instance != VK_NULL_HANDLE) {
        vkDestroyInstance(g_instance, nullptr);
        g_instance = VK_NULL_HANDLE;
    }
    if (g_window != nullptr) {
        ANativeWindow_release(g_window);
        g_window = nullptr;
    }
}
