// SPDX-License-Identifier: GPL-3.0-or-later
// PEANUTS: the C++ side of the ZeroFG backend (see vka_zfg.h). Written from ZeroFG's INTEGRATION.md.
// !! The member names of zerofg::Image / Capabilities / CreateInfo below follow that document; check them against
// !! include/zerofg/zerofg.h and backend_capabilities.h of the ZeroFG tag you vendor, the compiler will point at any that differ.
#include "vka_zfg.h"
#include "zerofg/zerofg.h"
#include <memory>

struct vka_zfg { std::unique_ptr<zerofg::Interpolator> z; };

static zerofg::Image wrap(VkImage img, VkImageView view, VkFormat fmt, uint32_t w, uint32_t h, VkImageUsageFlags usage, uint64_t seq) {
    zerofg::Image i{};
    i.image = img;                          // CHECK: handle
    i.view = view;                          // CHECK: view
    i.layout = VK_IMAGE_LAYOUT_GENERAL;     // CHECK: the layout it is in when the recorded work runs
    i.format = fmt; i.width = w; i.height = h; i.usage = usage;   // CHECK: format, size, usage flags
    i.sequence = seq;                       // strictly increasing real-frame id
    return i;
}

extern "C" vka_zfg *vka_zfg_create(VkInstance inst, VkPhysicalDevice pd, VkDevice dev, PFN_vkGetInstanceProcAddr gipa, uint32_t api, uint32_t contexts, int compat, const vka_zfg_caps *c) {
    zerofg::Capabilities caps{};            // what is ENABLED on the device (the replay enables everything the GPU reports, vka_dev.c)
    caps.effective_api_version = api < VK_API_VERSION_1_3 ? VK_API_VERSION_1_3 : api;
    caps.synchronization2_enabled = true;
    caps.shader_storage_image_extended_formats_enabled = true;
    if (c && !compat) {   // optional fast paths: Compat gives the same logical result without them
        caps.shader_float16_enabled = c->fp16 != 0;
        if (c->sg_size) {   // the subgroup fine pass: 64-wide subgroups with arithmetic, ballot and shuffle in compute (ZeroFG INTEGRATION.md, section 2)
            caps.subgroup_size = c->sg_size; caps.subgroup_min_size = c->sg_min; caps.subgroup_max_size = c->sg_max;
            caps.subgroup_supported_operations = c->sg_ops; caps.subgroup_supported_stages = c->sg_stages;
        }
    }
    // filter_cubic_enabled stays false: the replay does not enable VK_EXT_filter_cubic / VK_IMG_filter_cubic on its device (vka_dev.c)
    zerofg::CreateInfo info;
    info.vulkan.instance = inst; info.vulkan.physical_device = pd; info.vulkan.device = dev;
    info.vulkan.get_instance_proc_addr = gipa;
    info.mode = zerofg::Mode::kReallyZero;
    info.backend = compat ? zerofg::Backend::kCompat : zerofg::Backend::kAuto;
    info.frame_context_count = contexts;
    info.capabilities = caps;
    zerofg::Status st;
    auto z = zerofg::Interpolator::Create(info, &st);
    if (!z) return nullptr;
    auto *h = new vka_zfg;
    h->z = std::move(z);
    return h;
}

extern "C" int vka_zfg_resize(vka_zfg *h, uint32_t w, uint32_t hh, VkFormat in_fmt, VkFormat out_fmt) {
    return h && h->z->Resize(w, hh, in_fmt, out_fmt) == zerofg::Status::kSuccess ? 0 : -1;
}

extern "C" int vka_zfg_interpolate(vka_zfg *h, VkCommandBuffer cb, uint32_t ctx,
                                   VkImage a, VkImageView av, uint64_t a_seq, VkImage b, VkImageView bv, uint64_t b_seq,
                                   VkImage out, VkImageView ov, VkImageUsageFlags usage, uint32_t w, uint32_t hh, VkFormat in_fmt, VkFormat out_fmt, float phase) {
    if (!h) return -1;
    zerofg::Image pa = wrap(a, av, in_fmt, w, hh, usage, a_seq), pb = wrap(b, bv, in_fmt, w, hh, usage, b_seq), po = wrap(out, ov, out_fmt, w, hh, usage, 0);
    return h->z->Interpolate(cb, ctx, pa, pb, phase, po) == zerofg::Status::kSuccess ? 0 : -1;
}

extern "C" void vka_zfg_destroy(vka_zfg *h) { delete h; }
