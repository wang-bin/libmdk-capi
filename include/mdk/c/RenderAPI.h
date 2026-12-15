/*
 * Copyright (c) 2019-2026 WangBin <wbsecg1 at gmail.com>
 * AI participated
 * This file is part of MDK
 * MDK SDK: https://github.com/wang-bin/mdk-sdk
 * Free for opensource softwares or non-commercial use.
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 */
#pragma once
#include "global.h"

typedef enum MDK_RenderAPI
#ifdef __cplusplus
    : uint32_t // Values carry the version and structure size in the high bits.
#endif
{
    MDK_RenderAPI_Invalid,
    MDK_RenderAPI_OpenGL = 1,
    MDK_RenderAPI_Vulkan = 2,
    MDK_RenderAPI_Metal = 3,
    MDK_RenderAPI_D3D11 = 4,
    MDK_RenderAPI_D3D12 = 5,
} MDK_RenderAPI;

/*!
  \brief mdkRenderAPI
  use concrete types in user code, for example mdkD3D11RenderAPI
 */
typedef struct mdkRenderAPI mdkRenderAPI;

struct mdkGLRenderAPI {
    enum MDK_RenderAPI type;
/*** Render Context Resources. Foreign context (provided by user) only ***/
    int fbo; // if >=0, will draw in given fbo. no need to bind in user code
    int unused;
/*
  \brief getProcAddress
  optional. can be null and then standard gl libraries will be searched.
  if not null, it's used to load gl functions
  \param name gl function name
  \param opaque user data, e.g. gl context handle
*/
    void* (*getProcAddress)(const char* name, void* opaque);
    void* (*getCurrentNativeContext)(void* opaque);
/*!
  \brief opaque
  optional. getProcAddress user data, e.g. a gl context handle.
*/
    void* opaque;

/***
  Render Context Creation Options.
  as input, they are desired values to create an internal context(ignored if context is provided by user). as output, they are result values(if context is not provided by user)
***/
    bool debug; /* default false */
    int8_t egl; /* default -1. -1: auto. 0: no, 1: yes */
/* if any one of opengl and opengles is 0, then another is treated as 1 */
    int8_t opengl; /* default -1. -1: auto. 0: no, 1: yes */
    int8_t opengles; /* default -1. -1: auto. 0: no, 1: yes */
    uint8_t profile; /* default 3. 0: no profile, 1: core profile, 2: compatibility profile */
    float version; /* default 0, ignored if < 2.0. requested version major.minor. result version may < requested version if not supported */
    int8_t depth;  /* create render target with requested channel depth. <= 0: auto, may change for sdr hdr switch. currently only supported by egl */
    int8_t reserved[31];
};

struct mdkMetalRenderAPI {
    enum MDK_RenderAPI type;
/*** Render Context Resources. Foreign context (provided by user) only ***/
// id<?> => void*: to be compatible with c++
    const void* device; // MUST set if metal is provided by user
    const void* cmdQueue; // optional. if not null, device can be null. currentQueue callback to share the same command buffer?
    const void* texture; // optional. id<MTLTexture>. if not null, device can be null. usually for offscreen rendering. render target for MTLRenderPassDescriptor if encoder is not provided by user. set once for offscreen rendering
    const void* opaque; // optional. callback opaque
    const void* (*currentRenderTarget)(const void* opaque); // optional. usually for on screen rendering. return id<MTLTexture>.
    const void* layer; // optional. CAMetalLayer only used for appling colorspace parameters for hdr/sdr videos.
/*!
  \breif currentCommand
  Get current MTLRenderCommandEncoder and MTLCommandBuffer. required if texture and currentRenderTarget are null. useful in an foreign render pass
*/
    void (*currentCommand)(const void** encoder, const void** cmdBuf, const void* opaque);

/***
  Render Context Creation Options.
  as input, they are desired values to create an internal context(ignored if context is provided by user). as output, they are result values(if context is not provided by user)
***/
    // device options: macOS only
    int device_index/*  = -1*/; // -1 will use system default device. callback with index+name?
/*!
    \brief colorFormat
    render pipeline's pixel format. required if currentCommand is used
*/
    unsigned colorFormat;
    unsigned depthStencilFormat;
};

/*!
  NOTE: include d3d11.h first to use D3D11RenderAPI
 */
#if defined(D3D11_SDK_VERSION)
struct mdkD3D11RenderAPI {
    enum MDK_RenderAPI type;
/*** Render Context Resources. Foreign context (provided by user) only ***/
/*
  context and rtv can be set by user if user can provide. then rendering becomes foreign context mode.
  if rtv is not null, no need to set context
  \sa Player.setRenderAPI()
 */
    ID3D11DeviceContext* context;
    // rtv or texture. usually user can provide a texture from gui easly, no d3d code to create a view
    ID3D11DeviceChild* rtv; // optional. the render target(view). ID3D11RenderTargetView or ID3D11Texture2D. can be null if context is not null. if not null, no need to set context
    void* reserved[2];

/***
  Render Context Creation Options.
  as input, they are desired values to create an internal context(ignored if context is provided by user). as output, they are result values(if context is not provided by user)
***/
    bool debug;
    int buffers; /* UWP must >= 2. */
    int adapter; /* adapter index */
    float feature_level; /* 0 is the highest */
    const char* vendor; /* since v0.17.0 */
};
#endif

/*!
  NOTE: include d3d12.h first to use D3D12RenderAPI
 */
#if defined(__d3d12_h__)// D3D12_SDK_VERSION: not defined in 19041
struct mdkD3D12RenderAPI {
    enum MDK_RenderAPI type;
/*** Render Context Resources. Foreign context (provided by user) only ***/
    ID3D12CommandQueue* cmdQueue; // optional. will create an internal queue if null.
    ID3D12Resource* rt; // optional. the render target
    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle; // optional
/*!
    \brief colorFormat
    render pipeline's format. required if currentCommandList is used and rt is null
*/
    DXGI_FORMAT colorFormat;
    DXGI_FORMAT depthStencilFormat;

    const void* opaque; // optional. callback opaque
    ID3D12Resource* (*currentRenderTarget)(const void* opaque, UINT* index, UINT* count, D3D12_RESOURCE_STATES* state); // optional. usually for on screen rendering.
    ID3D12GraphicsCommandList* (*currentCommandList)(const void* opaque); // optional. will use an internal command list if null. if not null, can be used by on screen rendering
    void* reserved2[1];
/***
  Render Context Creation Options.
  as input, they are desired values to create an internal context(ignored if context is provided by user). as output, they are result values(if context is not provided by user)
***/
    bool debug;
    int buffers; /* must >= 2. */
    int adapter; /* adapter index */
    float feature_level; /* 0 is the highest */
    const char* vendor; /* gpu vendor name */
};
#endif

// always declare
struct mdkVulkanRenderAPI {
    enum MDK_RenderAPI type;

#if (VK_VERSION_1_0+0)
    VkInstance instance/* = VK_NULL_HANDLE*/; // Required for external rendering.
    VkPhysicalDevice phy_device/* = VK_NULL_HANDLE*/; // Required for external rendering.
// A supplied device must enable samplerYcbcrConversion to import (Android, OHOS etc.) hardware buffers with external formats.
    VkDevice device/* = VK_NULL_HANDLE*/; // Required for external rendering.
    VkQueue graphics_queue/*/* = VK_NULL_HANDLE*/; // OPTIONAL. If null, will use gfx_queue_index. NOT required if vk is create internally
/*!
  \brief rt
  Used by offscreen rendering.
 */
    VkImage rt/* = VK_NULL_HANDLE*/; // VkImage? so can use qrhitexture.nativeTexture().object
    VkRenderPass render_pass/* = VK_NULL_HANDLE*/; // optional. If null(usually for offscreen rendering), final image layout is VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL/VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL_KHR
    void* opaque/* = nullptr*/;
/*!
  \brief renderTargetInfo
  Get render target image size
  \param format image format. MUST be set if framebuffer from beginFrame() is null
  \param finalLayout image final layout. No transition if undefined. Transition can also be in endFrame() callback if needed, then finalLayout here can be undefined.
  NOTE: assume transition is in the same graphics queue family.
  \return (render target)image count, e.g. swapchain image count.
 */
    int (*renderTargetInfo)(void* opaque, int* w, int* h, VkFormat* format, VkImageLayout* finalLayout); // return count
/*!
  \brief beginFrame
  Optional. Can be null(or not) for offscreen rendering if rt is not null.
  MUST be paired with endFrame()
  \param fb can be null, then will create internally. if not null, MUST set render_pass
  \param imgSem from present queue. can be null if fulfill any of
  // TODO: VkImage?
  1. present queue == gfx queue
  2. getCommandBuffer() is provided and submit in user code
  \return image index.
*/
    int (*beginFrame)(void* opaque, VkImageView* view/* = nullptr*/, VkFramebuffer* fb/*= nullptr*/, VkSemaphore* imgSem/* = nullptr*/)/* = nullptr*/;
    // int getNextImageView(); // not fbo, fbo is bound to render pass(can be dummy tmp). image view can also be used by compute pipeline. return index
/*!
  \brief currentCommandBuffer()
  if null, create pool internally(RTT)
 */
    VkCommandBuffer (*currentCommandBuffer)(void* opaque)/* = nullptr*/;
/*!
  \brief endFrame
  Optional. If null, frame is guaranteed to be rendered to image before executing the next command buffer in user code.
  If not null, user can wait for drawSem before using the image.
  MUST be paired with beginFrame()
  \param drawSem from gfx queue. can be null if fulfill any of
  1. present queue == gfx queue
  2. getCommandBuffer() is provided and submit in user code
  3. RTT offscreen rendering, i.e. rtv is set and beginFrame is null(user should wait for draw finish too)
 */
    void (*endFrame)(void* opaque, VkSemaphore* drawSem/* = nullptr*/)/*= nullptr*/; // can be null if offscreen. wait drawSem before present
#else
// Same layout without Vulkan headers: dispatchable handles, non-dispatchable handles (64-bit on all targets), opaque and callbacks.
    void* vk_handles[4];
    uint64_t vk_objects[2];
    void* vk_callbacks[5];
#endif // (VK_VERSION_1_0+0)
    void* reserved[2];

/*
  Set by user and used internally even if device is provided by user
 */
    int graphics_family/*  = -1*/; // MUST if graphics and transfer queue family are different
    int compute_family/*  = -1*/; // optional. it's graphics_family if not set
    int transfer_family/*  = -1*/; // optional. it's graphics_family if not set
    int present_family/*  = -1*/; // optional
/***
  Render Context Creation Options.
  as input, they are desired values to create an internal context(ignored if context is provided by user). as output, they are result values(if context is not provided by user)
***/
    bool debug/* = false*/;
    uint8_t buffers/*  = 2*/; // 2 for double-buffering
    int device_index/*  = 0*/;
// Caps the API version when MDK creates the instance (0: use the loader maximum) and reports the actual version on output.
// For a supplied instance, pass VkApplicationInfo::apiVersion from its creation. 0 is unknown and disables imports that need Vulkan 1.1+, e.g. DMA-BUF.
    uint32_t max_version/*  = 0*/;
    int gfx_queue_index/*  = 0*/; // OPTIONAL
    int transfer_queue_index/*  = -1*/; // OPTIONAL. if not set, will use gfx queue
    int compute_queue_index/*  = -1*/; // OPTIONAL. if not set, will use gfx queue

    int depth/* = 8*/;
// Enabled extensions of the supplied handles. The lists and counts are input only for setRenderAPI().
// Do not read these fields from the object returned by renderAPI().
// Use MDK_VULKAN_RENDER_API_TYPE in type to supply these fields. An empty list has count 0.
// Declared device extensions must have the features needed by MDK enabled, including samplerYcbcrConversion for native buffer import.
// Listing VK_KHR_sampler_ycbcr_conversion declares samplerYcbcrConversion, also on Vulkan 1.1+ where the feature is core but must still be enabled.
// Native buffer and DMA-BUF imports also require VK_EXT_queue_family_foreign.
// TODO: Accept enabled Vulkan features separately from extension names.
// Listing VK_EXT_metal_objects also declares that instance creation requested Metal device export
// with VK_EXPORT_METAL_OBJECT_TYPE_METAL_DEVICE_BIT_EXT in VkInstanceCreateInfo::pNext.
    uint32_t instance_extension_count;
    const char* const* instance_extensions;
    const char* const* device_extensions;
    uint32_t device_extension_count;
    uint8_t reserved_opt[32 - 2 * sizeof(const char* const*) - 2 * sizeof(uint32_t)];
};

// The extension layout marker distinguishes these fields from the original reserved bytes.
#define MDK_VULKAN_RENDER_API_TYPE ((MDK_RenderAPI)(MDK_RenderAPI_Vulkan | (3u << 29) | (sizeof(struct mdkVulkanRenderAPI) << 16)))
