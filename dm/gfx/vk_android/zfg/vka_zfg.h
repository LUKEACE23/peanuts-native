// SPDX-License-Identifier: GPL-3.0-or-later
// PEANUTS: C face of the ZeroFG frame-generation engine (https://github.com/ZeroFGLabs/ZeroFG, Apache-2.0 OR GPL-2.0-or-later).
// The engine is C++ (zerofg::Interpolator); the replay is C, so vka_framegen.c talks to it through these calls only.
// The engine records into the command buffer it is given and never submits, waits or presents (ZeroFG INTEGRATION.md).
#pragma once
#include <stdint.h>
#include <vulkan/vulkan_core.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct vka_zfg vka_zfg;
// What the device has ENABLED that ZeroFG's optional fast paths use (half-precision resolve; the 64-wide subgroup fine pass). sg_size 0: no subgroup path
typedef struct { int fp16; uint32_t sg_size, sg_min, sg_max, sg_ops, sg_stages; } vka_zfg_caps;
// api: the device's apiVersion; contexts: 1..8 (at least ngen + 2); compat: the portable backend (no optional feature, whatever caps says)
// NULL: this device cannot run ZeroFG (or creation failed): keep the normal path
vka_zfg *vka_zfg_create(VkInstance inst, VkPhysicalDevice pd, VkDevice dev, PFN_vkGetInstanceProcAddr gipa, uint32_t api, uint32_t contexts, int compat, const vka_zfg_caps *c);
int vka_zfg_resize(vka_zfg *z, uint32_t w, uint32_t h, VkFormat in_fmt, VkFormat out_fmt);   // 0 = ok. Outside the hot path
// Records the generated frame at `phase` (0..1, exclusive) between real frames a and b into out. All images are in GENERAL layout. 0 = recorded
int vka_zfg_interpolate(vka_zfg *z, VkCommandBuffer cb, uint32_t ctx,
                        VkImage a, VkImageView av, uint64_t a_seq, VkImage b, VkImageView bv, uint64_t b_seq,
                        VkImage out, VkImageView ov, VkImageUsageFlags usage, uint32_t w, uint32_t h, VkFormat in_fmt, VkFormat out_fmt, float phase);
void vka_zfg_destroy(vka_zfg *z);   // no submission that used it may still run
#ifdef __cplusplus
}
#endif
