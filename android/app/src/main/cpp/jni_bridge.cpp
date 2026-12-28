#include <jni.h>
#include <android/native_window_jni.h>
#define VK_USE_PLATFORM_ANDROID_KHR
#include <vulkan/vulkan.h>

#include "pqg_shaders.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

namespace {
constexpr float kPi = 3.1415926535f;
struct Mat4 { float v[16]{}; };
struct PushConstants { Mat4 mvp; float tint[4]; };
static_assert(sizeof(PushConstants)==80);
Mat4 identity() {
    Mat4 m{}; m.v[0]=m.v[5]=m.v[10]=m.v[15]=1.0f; return m;
}
Mat4 multiply(const Mat4& a, const Mat4& b) {
    Mat4 r{};
    for (int c=0;c<4;++c) for (int row=0;row<4;++row)
        for (int k=0;k<4;++k) r.v[c*4+row] += a.v[k*4+row]*b.v[c*4+k];
    return r;
}
Mat4 translate(float x,float y,float z) {
    Mat4 m=identity(); m.v[12]=x; m.v[13]=y; m.v[14]=z; return m;
}
Mat4 scale(float x,float y,float z) {
    Mat4 m=identity(); m.v[0]=x; m.v[5]=y; m.v[10]=z; return m;
}
Mat4 rotateX(float a) {
    Mat4 m=identity(); const float c=std::cos(a),s=std::sin(a);
    m.v[5]=c; m.v[9]=-s; m.v[6]=s; m.v[10]=c; return m;
}
Mat4 rotateY(float a) {
    Mat4 m=identity(); const float c=std::cos(a),s=std::sin(a);
    m.v[0]=c; m.v[8]=s; m.v[2]=-s; m.v[10]=c; return m;
}
Mat4 perspective(float aspect) {
    const float f=1.0f/std::tan(55.0f*kPi/360.0f);
    Mat4 m{}; m.v[0]=f/aspect; m.v[5]=-f;
    m.v[10]=100.0f/(0.1f-100.0f); m.v[11]=-1.0f;
    m.v[14]=(100.0f*0.1f)/(0.1f-100.0f); return m;
}
Mat4 lookAt() {
    // Camera at (3.4, 2.5, 5.2), looking at the origin.
    const float eye[3]={3.4f,2.5f,5.2f}, target[3]={0.0f,0.0f,0.0f};
    float f[3]={target[0]-eye[0],target[1]-eye[1],target[2]-eye[2]};
    float fl=std::sqrt(f[0]*f[0]+f[1]*f[1]+f[2]*f[2]);
    for(float& x:f)x/=fl;
    float up[3]={0,1,0};
    float s[3]={f[1]*up[2]-f[2]*up[1],f[2]*up[0]-f[0]*up[2],f[0]*up[1]-f[1]*up[0]};
    float sl=std::sqrt(s[0]*s[0]+s[1]*s[1]+s[2]*s[2]);
    for(float& x:s)x/=sl;
    float u[3]={s[1]*f[2]-s[2]*f[1],s[2]*f[0]-s[0]*f[2],s[0]*f[1]-s[1]*f[0]};
    Mat4 m=identity();
    m.v[0]=s[0];m.v[4]=s[1];m.v[8]=s[2];
    m.v[1]=u[0];m.v[5]=u[1];m.v[9]=u[2];
    m.v[2]=-f[0];m.v[6]=-f[1];m.v[10]=-f[2];
    m.v[12]=-(s[0]*eye[0]+s[1]*eye[1]+s[2]*eye[2]);
    m.v[13]=-(u[0]*eye[0]+u[1]*eye[1]+u[2]*eye[2]);
    m.v[14]=f[0]*eye[0]+f[1]*eye[1]+f[2]*eye[2];
    return m;
}

struct Renderer {
    ANativeWindow* window=nullptr;
    VkInstance instance=VK_NULL_HANDLE;
    VkSurfaceKHR surface=VK_NULL_HANDLE;
    VkPhysicalDevice physical=VK_NULL_HANDLE;
    VkDevice device=VK_NULL_HANDLE;
    std::uint32_t queueFamily=0;
    VkQueue queue=VK_NULL_HANDLE;
    VkSwapchainKHR swapchain=VK_NULL_HANDLE;
    VkFormat colorFormat=VK_FORMAT_UNDEFINED;
    VkExtent2D extent{};
    std::vector<VkImage> images;
    std::vector<VkImageView> imageViews;
    VkRenderPass renderPass=VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout=VK_NULL_HANDLE;
    VkPipeline pipeline=VK_NULL_HANDLE;
    VkImage depthImage=VK_NULL_HANDLE;
    VkDeviceMemory depthMemory=VK_NULL_HANDLE;
    VkImageView depthView=VK_NULL_HANDLE;
    VkFormat depthFormat=VK_FORMAT_D32_SFLOAT;
    std::vector<VkFramebuffer> framebuffers;
    VkCommandPool commandPool=VK_NULL_HANDLE;
    VkCommandBuffer commandBuffer=VK_NULL_HANDLE;
    VkSemaphore imageAvailable=VK_NULL_HANDLE;
    VkSemaphore renderFinished=VK_NULL_HANDLE;
    VkFence inFlight=VK_NULL_HANDLE;
    std::atomic<bool> running{false};
    std::thread renderThread;
    std::string error;

    bool check(VkResult r,const char* where) {
        if(r==VK_SUCCESS)return true;
        error=std::string(where)+" (VkResult "+std::to_string(static_cast<int>(r))+")";
        return false;
    }
    std::uint32_t memoryType(std::uint32_t bits,VkMemoryPropertyFlags flags) {
        VkPhysicalDeviceMemoryProperties p{};vkGetPhysicalDeviceMemoryProperties(physical,&p);
        for(std::uint32_t i=0;i<p.memoryTypeCount;++i)
            if((bits&(1u<<i))&&(p.memoryTypes[i].propertyFlags&flags)==flags)return i;
        return UINT32_MAX;
    }
    bool init() {
        VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        ai.pApplicationName="PQG";ai.applicationVersion=VK_MAKE_VERSION(0,1,0);
        ai.pEngineName="PQG Engine";ai.engineVersion=VK_MAKE_VERSION(0,1,0);ai.apiVersion=VK_API_VERSION_1_0;
        const char* ie[]={VK_KHR_SURFACE_EXTENSION_NAME,VK_KHR_ANDROID_SURFACE_EXTENSION_NAME};
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pApplicationInfo=&ai;ici.enabledExtensionCount=2;ici.ppEnabledExtensionNames=ie;
        if(!check(vkCreateInstance(&ici,nullptr,&instance),"vkCreateInstance"))return false;
        VkAndroidSurfaceCreateInfoKHR sci{VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR};
        sci.window=window;
        if(!check(vkCreateAndroidSurfaceKHR(instance,&sci,nullptr,&surface),"vkCreateAndroidSurfaceKHR"))return false;

        std::uint32_t count=0;
        if(!check(vkEnumeratePhysicalDevices(instance,&count,nullptr),"enumerate physical devices")||count==0){error="No Vulkan GPU found";return false;}
        std::vector<VkPhysicalDevice> devices(count);
        if(!check(vkEnumeratePhysicalDevices(instance,&count,devices.data()),"read physical devices"))return false;
        for(auto candidate:devices) {
            std::uint32_t qcount=0;vkGetPhysicalDeviceQueueFamilyProperties(candidate,&qcount,nullptr);
            std::vector<VkQueueFamilyProperties> qprops(qcount);vkGetPhysicalDeviceQueueFamilyProperties(candidate,&qcount,qprops.data());
            for(std::uint32_t q=0;q<qcount;++q) {
                VkBool32 present=VK_FALSE;vkGetPhysicalDeviceSurfaceSupportKHR(candidate,q,surface,&present);
                if((qprops[q].queueFlags&VK_QUEUE_GRAPHICS_BIT)&&present){physical=candidate;queueFamily=q;break;}
            }
            if(physical)break;
        }
        if(!physical){error="No graphics queue that can present to this screen";return false;}
        const float priority=1.0f;
        VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qci.queueFamilyIndex=queueFamily;qci.queueCount=1;qci.pQueuePriorities=&priority;
        const char* de[]={VK_KHR_SWAPCHAIN_EXTENSION_NAME};
        VkPhysicalDeviceFeatures features{};
        VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        dci.queueCreateInfoCount=1;dci.pQueueCreateInfos=&qci;
        dci.enabledExtensionCount=1;dci.ppEnabledExtensionNames=de;dci.pEnabledFeatures=&features;
        if(!check(vkCreateDevice(physical,&dci,nullptr,&device),"vkCreateDevice"))return false;
        vkGetDeviceQueue(device,queueFamily,0,&queue);
        return createSwapchain();
    }
    bool createSwapchain() {
        VkSurfaceCapabilitiesKHR caps{};
        if(!check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical,surface,&caps),"surface capabilities"))return false;
        std::uint32_t n=0;vkGetPhysicalDeviceSurfaceFormatsKHR(physical,surface,&n,nullptr);
        if(n==0){error="No surface formats";return false;}
        std::vector<VkSurfaceFormatKHR> formats(n);vkGetPhysicalDeviceSurfaceFormatsKHR(physical,surface,&n,formats.data());
        VkSurfaceFormatKHR chosen=formats[0];
        for(auto f:formats)if(f.format==VK_FORMAT_B8G8R8A8_UNORM||f.format==VK_FORMAT_R8G8B8A8_UNORM){chosen=f;break;}
        colorFormat=chosen.format;
        if(caps.currentExtent.width!=UINT32_MAX)extent=caps.currentExtent;
        else {
            extent.width=static_cast<std::uint32_t>(std::max(1,ANativeWindow_getWidth(window)));
            extent.height=static_cast<std::uint32_t>(std::max(1,ANativeWindow_getHeight(window)));
            extent.width=std::clamp(extent.width,caps.minImageExtent.width,caps.maxImageExtent.width);
            extent.height=std::clamp(extent.height,caps.minImageExtent.height,caps.maxImageExtent.height);
        }
        std::uint32_t imageCount=caps.minImageCount+1;
        if(caps.maxImageCount>0&&imageCount>caps.maxImageCount)imageCount=caps.maxImageCount;
        VkSwapchainCreateInfoKHR ci{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
        ci.surface=surface;ci.minImageCount=imageCount;ci.imageFormat=chosen.format;ci.imageColorSpace=chosen.colorSpace;
        ci.imageExtent=extent;ci.imageArrayLayers=1;ci.imageUsage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        ci.imageSharingMode=VK_SHARING_MODE_EXCLUSIVE;ci.preTransform=caps.currentTransform;
        ci.compositeAlpha=VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;ci.presentMode=VK_PRESENT_MODE_FIFO_KHR;ci.clipped=VK_TRUE;
        if(!check(vkCreateSwapchainKHR(device,&ci,nullptr,&swapchain),"vkCreateSwapchainKHR"))return false;
        vkGetSwapchainImagesKHR(device,swapchain,&imageCount,nullptr);images.resize(imageCount);
        vkGetSwapchainImagesKHR(device,swapchain,&imageCount,images.data());
        imageViews.resize(imageCount);
        for(std::size_t i=0;i<images.size();++i) {
            VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
            vi.image=images[i];vi.viewType=VK_IMAGE_VIEW_TYPE_2D;vi.format=colorFormat;
            vi.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
            if(!check(vkCreateImageView(device,&vi,nullptr,&imageViews[i]),"create swapchain image view"))return false;
        }
        return createRenderResources();
    }
    bool createRenderResources() {
        VkAttachmentDescription attachments[2]{};
        attachments[0].format=colorFormat;attachments[0].samples=VK_SAMPLE_COUNT_1_BIT;
        attachments[0].loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR;attachments[0].storeOp=VK_ATTACHMENT_STORE_OP_STORE;
        attachments[0].stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;attachments[0].stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
        attachments[0].initialLayout=VK_IMAGE_LAYOUT_UNDEFINED;attachments[0].finalLayout=VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        attachments[1].format=depthFormat;attachments[1].samples=VK_SAMPLE_COUNT_1_BIT;
        attachments[1].loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR;attachments[1].storeOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
        attachments[1].stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;attachments[1].stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
        attachments[1].initialLayout=VK_IMAGE_LAYOUT_UNDEFINED;attachments[1].finalLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        VkAttachmentReference colorRef{0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL},depthRef{1,VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
        VkSubpassDescription sub{};sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;
        sub.colorAttachmentCount=1;sub.pColorAttachments=&colorRef;sub.pDepthStencilAttachment=&depthRef;
        VkSubpassDependency dep{};dep.srcSubpass=VK_SUBPASS_EXTERNAL;dep.dstSubpass=0;
        dep.srcStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT|VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
        dep.dstStageMask=dep.srcStageMask;dep.dstAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        VkRenderPassCreateInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
        rp.attachmentCount=2;rp.pAttachments=attachments;rp.subpassCount=1;rp.pSubpasses=&sub;rp.dependencyCount=1;rp.pDependencies=&dep;
        if(!check(vkCreateRenderPass(device,&rp,nullptr,&renderPass),"create render pass"))return false;

        VkImageCreateInfo di{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};di.imageType=VK_IMAGE_TYPE_2D;di.format=depthFormat;
        di.extent={extent.width,extent.height,1};di.mipLevels=1;di.arrayLayers=1;di.samples=VK_SAMPLE_COUNT_1_BIT;
        di.tiling=VK_IMAGE_TILING_OPTIMAL;di.usage=VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;di.sharingMode=VK_SHARING_MODE_EXCLUSIVE;
        if(!check(vkCreateImage(device,&di,nullptr,&depthImage),"create depth image"))return false;
        VkMemoryRequirements mr{};vkGetImageMemoryRequirements(device,depthImage,&mr);
        auto mt=memoryType(mr.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        if(mt==UINT32_MAX){error="No compatible GPU memory for depth buffer";return false;}
        VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};mai.allocationSize=mr.size;mai.memoryTypeIndex=mt;
        if(!check(vkAllocateMemory(device,&mai,nullptr,&depthMemory),"allocate depth memory"))return false;
        if(!check(vkBindImageMemory(device,depthImage,depthMemory,0),"bind depth memory"))return false;
        VkImageViewCreateInfo dvi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};dvi.image=depthImage;dvi.viewType=VK_IMAGE_VIEW_TYPE_2D;
        dvi.format=depthFormat;dvi.subresourceRange={VK_IMAGE_ASPECT_DEPTH_BIT,0,1,0,1};
        if(!check(vkCreateImageView(device,&dvi,nullptr,&depthView),"create depth view"))return false;

        VkShaderModule vert=VK_NULL_HANDLE,frag=VK_NULL_HANDLE;
        VkShaderModuleCreateInfo sm{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        sm.codeSize=sizeof(pqg::shaders::pqg_vert_spv);sm.pCode=pqg::shaders::pqg_vert_spv;
        if(!check(vkCreateShaderModule(device,&sm,nullptr,&vert),"create vertex shader"))return false;
        sm.codeSize=sizeof(pqg::shaders::pqg_frag_spv);sm.pCode=pqg::shaders::pqg_frag_spv;
        if(!check(vkCreateShaderModule(device,&sm,nullptr,&frag),"create fragment shader")){vkDestroyShaderModule(device,vert,nullptr);return false;}
        VkPipelineShaderStageCreateInfo stages[2]{};
        stages[0]={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};stages[0].stage=VK_SHADER_STAGE_VERTEX_BIT;stages[0].module=vert;stages[0].pName="main";
        stages[1]={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};stages[1].stage=VK_SHADER_STAGE_FRAGMENT_BIT;stages[1].module=frag;stages[1].pName="main";
        VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};ia.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkViewport vp{0,0,static_cast<float>(extent.width),static_cast<float>(extent.height),0,1};
        VkRect2D sc{{0,0},extent};
        VkPipelineViewportStateCreateInfo vs{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};vs.viewportCount=1;vs.pViewports=&vp;vs.scissorCount=1;vs.pScissors=&sc;
        VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        rs.polygonMode=VK_POLYGON_MODE_FILL;rs.cullMode=VK_CULL_MODE_BACK_BIT;rs.frontFace=VK_FRONT_FACE_CLOCKWISE;rs.lineWidth=1.0f;
        VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};ms.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};ds.depthTestEnable=VK_TRUE;ds.depthWriteEnable=VK_TRUE;ds.depthCompareOp=VK_COMPARE_OP_LESS;
        VkPipelineColorBlendAttachmentState blend{};blend.colorWriteMask=0xF;
        VkPipelineColorBlendStateCreateInfo bs{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};bs.attachmentCount=1;bs.pAttachments=&blend;
        VkPushConstantRange pcr{VK_SHADER_STAGE_VERTEX_BIT,0,sizeof(PushConstants)};
        VkPipelineLayoutCreateInfo pl{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};pl.pushConstantRangeCount=1;pl.pPushConstantRanges=&pcr;
        bool ok=check(vkCreatePipelineLayout(device,&pl,nullptr,&pipelineLayout),"create pipeline layout");
        if(ok) {
            VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
            gp.stageCount=2;gp.pStages=stages;gp.pVertexInputState=&vi;gp.pInputAssemblyState=&ia;gp.pViewportState=&vs;
            gp.pRasterizationState=&rs;gp.pMultisampleState=&ms;gp.pDepthStencilState=&ds;gp.pColorBlendState=&bs;
            gp.layout=pipelineLayout;gp.renderPass=renderPass;gp.subpass=0;
            ok=check(vkCreateGraphicsPipelines(device,VK_NULL_HANDLE,1,&gp,nullptr,&pipeline),"create graphics pipeline");
        }
        vkDestroyShaderModule(device,vert,nullptr);vkDestroyShaderModule(device,frag,nullptr);
        if(!ok)return false;

        framebuffers.resize(imageViews.size());
        for(std::size_t i=0;i<imageViews.size();++i) {
            VkImageView views[]={imageViews[i],depthView};
            VkFramebufferCreateInfo fi{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
            fi.renderPass=renderPass;fi.attachmentCount=2;fi.pAttachments=views;fi.width=extent.width;fi.height=extent.height;fi.layers=1;
            if(!check(vkCreateFramebuffer(device,&fi,nullptr,&framebuffers[i]),"create framebuffer"))return false;
        }
        VkCommandPoolCreateInfo cp{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};cp.queueFamilyIndex=queueFamily;cp.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        if(!check(vkCreateCommandPool(device,&cp,nullptr,&commandPool),"create command pool"))return false;
        VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};ca.commandPool=commandPool;ca.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;ca.commandBufferCount=1;
        if(!check(vkAllocateCommandBuffers(device,&ca,&commandBuffer),"allocate command buffer"))return false;
        VkSemaphoreCreateInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        if(!check(vkCreateSemaphore(device,&si,nullptr,&imageAvailable),"create acquire semaphore"))return false;
        if(!check(vkCreateSemaphore(device,&si,nullptr,&renderFinished),"create render semaphore"))return false;
        VkFenceCreateInfo fci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};fci.flags=VK_FENCE_CREATE_SIGNALED_BIT;
        if(!check(vkCreateFence(device,&fci,nullptr,&inFlight),"create render fence"))return false;
        return true;
    }
    void drawFrame(float time) {
        if(vkWaitForFences(device,1,&inFlight,VK_TRUE,UINT64_MAX)!=VK_SUCCESS)return;
        std::uint32_t index=0;
        VkResult ar=vkAcquireNextImageKHR(device,swapchain,UINT64_MAX,imageAvailable,VK_NULL_HANDLE,&index);
        if(ar==VK_ERROR_OUT_OF_DATE_KHR||ar==VK_ERROR_SURFACE_LOST_KHR){running=false;return;}
        if(ar!=VK_SUCCESS&&ar!=VK_SUBOPTIMAL_KHR){running=false;return;}
        vkResetFences(device,1,&inFlight);vkResetCommandBuffer(commandBuffer,0);
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        if(vkBeginCommandBuffer(commandBuffer,&bi)!=VK_SUCCESS){running=false;return;}
        VkClearValue clears[2]{};clears[0].color={{0.48f,0.70f,0.86f,1.0f}};clears[1].depthStencil={1.0f,0};
        VkRenderPassBeginInfo ri{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        ri.renderPass=renderPass;ri.framebuffer=framebuffers[index];ri.renderArea={{0,0},extent};ri.clearValueCount=2;ri.pClearValues=clears;
        vkCmdBeginRenderPass(commandBuffer,&ri,VK_SUBPASS_CONTENTS_INLINE);
        vkCmdBindPipeline(commandBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline);
        const Mat4 pv=multiply(perspective(static_cast<float>(extent.width)/static_cast<float>(extent.height)),lookAt());
        auto drawCube=[&](const Mat4& model,const std::array<float,4>& tint) {
            PushConstants push{multiply(pv,model),{tint[0],tint[1],tint[2],tint[3]}};
            vkCmdPushConstants(commandBuffer,pipelineLayout,VK_SHADER_STAGE_VERTEX_BIT,0,sizeof(PushConstants),&push);
            vkCmdDraw(commandBuffer,36,1,0,0);
        };
        // A rotating stone sample makes depth and animation visible immediately.
        drawCube(multiply(translate(0.0f,-0.15f,0.0f),multiply(rotateY(time*0.7f),multiply(rotateX(0.35f),scale(0.72f,0.72f,0.72f)))),
                 {0.42f,0.45f,0.48f,1.0f});
        const std::array<std::array<float,2>,4> treePositions{{{{-2.1f,-2.0f}},{{2.1f,-2.0f}},{{-2.1f,2.0f}},{{2.1f,2.0f}}}};
        for(const auto& pos:treePositions) {
            drawCube(multiply(translate(pos[0],-0.03f,pos[1]),scale(0.20f,1.24f,0.20f)),
                     {0.34f,0.19f,0.09f,1.0f});
            drawCube(multiply(translate(pos[0],0.78f,pos[1]),scale(0.92f,0.92f,0.92f)),
                     {0.10f,0.36f,0.12f,1.0f});
            drawCube(multiply(translate(pos[0]-0.28f,0.62f,pos[1]+0.12f),scale(0.56f,0.60f,0.58f)),
                     {0.13f,0.42f,0.14f,1.0f});
            drawCube(multiply(translate(pos[0]+0.27f,0.62f,pos[1]-0.10f),scale(0.58f,0.58f,0.58f)),
                     {0.08f,0.31f,0.10f,1.0f});
        }
        PushConstants ground{pv,{0.18f,0.34f,0.12f,1.0f}};
        vkCmdPushConstants(commandBuffer,pipelineLayout,VK_SHADER_STAGE_VERTEX_BIT,0,sizeof(PushConstants),&ground);
        vkCmdDraw(commandBuffer,6,1,36,0);
        vkCmdEndRenderPass(commandBuffer);
        if(vkEndCommandBuffer(commandBuffer)!=VK_SUCCESS){running=false;return;}
        VkPipelineStageFlags waitStage=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};submit.waitSemaphoreCount=1;submit.pWaitSemaphores=&imageAvailable;
        submit.pWaitDstStageMask=&waitStage;submit.commandBufferCount=1;submit.pCommandBuffers=&commandBuffer;
        submit.signalSemaphoreCount=1;submit.pSignalSemaphores=&renderFinished;
        if(vkQueueSubmit(queue,1,&submit,inFlight)!=VK_SUCCESS){running=false;return;}
        VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};present.waitSemaphoreCount=1;present.pWaitSemaphores=&renderFinished;
        present.swapchainCount=1;present.pSwapchains=&swapchain;present.pImageIndices=&index;
        VkResult pr=vkQueuePresentKHR(queue,&present);
        if(pr!=VK_SUCCESS&&pr!=VK_SUBOPTIMAL_KHR){running=false;return;}\n        vkQueueWaitIdle(queue);
    }
    void loop() {
        const auto start=std::chrono::steady_clock::now();
        while(running.load()) {
            float t=std::chrono::duration<float>(std::chrono::steady_clock::now()-start).count();
            drawFrame(t);
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }
    }
    void startLoop(){running=true;renderThread=std::thread(&Renderer::loop,this);}
    void stop() {
        running=false;
        if(renderThread.joinable())renderThread.join();
        if(device)vkDeviceWaitIdle(device);
        if(device) {
            if(inFlight)vkDestroyFence(device,inFlight,nullptr);
            if(imageAvailable)vkDestroySemaphore(device,imageAvailable,nullptr);
            if(renderFinished)vkDestroySemaphore(device,renderFinished,nullptr);
            if(commandPool)vkDestroyCommandPool(device,commandPool,nullptr);
            for(auto fb:framebuffers)vkDestroyFramebuffer(device,fb,nullptr);
            if(pipeline)vkDestroyPipeline(device,pipeline,nullptr);
            if(pipelineLayout)vkDestroyPipelineLayout(device,pipelineLayout,nullptr);
            if(depthView)vkDestroyImageView(device,depthView,nullptr);
            if(depthImage)vkDestroyImage(device,depthImage,nullptr);
            if(depthMemory)vkFreeMemory(device,depthMemory,nullptr);
            if(renderPass)vkDestroyRenderPass(device,renderPass,nullptr);
            for(auto view:imageViews)vkDestroyImageView(device,view,nullptr);
            if(swapchain)vkDestroySwapchainKHR(device,swapchain,nullptr);
            vkDestroyDevice(device,nullptr);
        }
        if(instance&&surface)vkDestroySurfaceKHR(instance,surface,nullptr);
        if(instance)vkDestroyInstance(instance,nullptr);
        if(window)ANativeWindow_release(window);
    }
};
Renderer* g_renderer=nullptr;
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_pqg_game_MainActivity_nativeStart(JNIEnv* env,jobject,jobject surface) {
    if(g_renderer)return env->NewStringUTF("PQG Vulkan renderer is already running");
    auto* r=new Renderer();
    r->window=ANativeWindow_fromSurface(env,surface);
    if(!r->window){delete r;return env->NewStringUTF("ERROR: Android surface unavailable");}
    if(!r->init()) {
        std::string message="ERROR: "+r->error;
        r->stop();delete r;return env->NewStringUTF(message.c_str());
    }
    g_renderer=r;r->startLoop();
    return env->NewStringUTF("PQG 3D preview — Vulkan renderer running");
}
extern "C" JNIEXPORT void JNICALL
Java_com_pqg_game_MainActivity_nativeStop(JNIEnv*,jobject) {
    if(g_renderer){g_renderer->stop();delete g_renderer;g_renderer=nullptr;}
}
