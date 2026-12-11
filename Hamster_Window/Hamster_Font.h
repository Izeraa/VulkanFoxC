//	###################################################################
/*
🐹 Hamster_Font.h — Carregamento de fontes TTF para Vulkan
═══════════════════════════════════════════════════════════════════════
Single-header estilo STB.
Carrega TTF, rasteriza glifos ASCII (32..126) num atlas R8_UNORM,
cria VkImage + VkImageView + VkSampler + tabela de glifos.

CORREÇÕES APLICADAS:
✅ Comentários quebrados corrigidos (barra-asterisco no lugar errado)
✅ Ponteiros corrigidos (HwFont *f em hw_font_destroy)
✅ Removidos espaços quebrados em nomes de variáveis

Dependência:
• stb_truetype.h

USO:
Em UM arquivo .c da engine:
    #define HAMSTER_FONT_IMPLEMENTATION
    #include "Hamster_Font.h"

Nos demais arquivos:
    #include "Hamster_Font.h"
═══════════════════════════════════════════════════════════════════════
*/
//	###################################################################

#ifndef HAMSTER_FONT_H
#define HAMSTER_FONT_H

#include <vulkan/vulkan.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ===================================================================
Estruturas
=================================================================== */
typedef struct {
    float u0, v0, u1, v1;   /* coordenadas UV no atlas */
    float xoff, yoff;       /* offset de renderização */
    float advance;          /* avanço horizontal */
    int   w, h;             /* dimensões do glifo em pixels */
} HwGlyph;

typedef struct HwFont {
    /* Vulkan */
    VkDevice              device;
    VkPhysicalDevice      phys;
    VkQueue               queue;
    uint32_t              queue_family;

    /* Atlas */
    VkImage               image;
    VkDeviceMemory        memory;
    VkImageView           view;
    VkSampler             sampler;
    VkDescriptorSetLayout desc_layout;
    VkDescriptorSet       desc_set;
    unsigned char        *atlas_bitmap;
    int                   atlas_w;
    int                   atlas_h;

    /* Glifos ASCII 32..126 */
    HwGlyph               glyphs[95];

    /* Métricas */
    float                 size_px;
    float                 ascent;
    float                 descent;
    float                 line_gap;
} HwFont;

/* ===================================================================
API pública
=================================================================== */
HwFont *hw_font_load(VkDevice device,
                     VkPhysicalDevice phys,
                     uint32_t queue_family,
                     VkQueue queue,
                     const char *ttf_path,
                     float size_px);

void hw_font_destroy(HwFont *font);

bool hw_font_create_descriptor(HwFont *font, VkDescriptorPool pool);

const HwGlyph *hw_font_glyph(const HwFont *font, char c);

float hw_font_measure(const HwFont *font, const char *text);

float hw_font_line_height(const HwFont *font);

bool hw_font_dump_atlas(const HwFont *font, const char *path);

#ifdef __cplusplus
}
#endif

#endif /* HAMSTER_FONT_H */

/* ===================================================================
IMPLEMENTAÇÃO
=================================================================== */
#ifdef HAMSTER_FONT_IMPLEMENTATION
#ifndef HAMSTER_FONT_IMPLEMENTATION_DONE
#define HAMSTER_FONT_IMPLEMENTATION_DONE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifndef HW_STBTT_NO_IMPL
#ifndef STB_TRUETYPE_IMPLEMENTATION
#define STB_TRUETYPE_IMPLEMENTATION
#endif
#endif

#include "stb_truetype.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HW_FONT_ATLAS_W 512
#define HW_FONT_ATLAS_H 512

/* ===================================================================
Helpers Vulkan
=================================================================== */
static uint32_t hw_font_find_mem_(VkPhysicalDevice phys,
                                  uint32_t filter,
                                  VkMemoryPropertyFlags props) {
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(phys, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++) {
        if ((filter & (1u << i)) &&
            (mp.memoryTypes[i].propertyFlags & props) == props) {
            return i;
        }
    }
    return UINT32_MAX;
}

static bool hw_font_create_buffer_(HwFont *f,
                                   VkDeviceSize size,
                                   VkBufferUsageFlags usage,
                                   VkMemoryPropertyFlags props,
                                   VkBuffer *out_buffer,
                                   VkDeviceMemory *out_memory) {
    if (!f || !out_buffer || !out_memory) return false;

    VkBufferCreateInfo bci = {0};
    bci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bci.size = size;
    bci.usage = usage;
    bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(f->device, &bci, NULL, out_buffer) != VK_SUCCESS) {
        return false;
    }

    VkMemoryRequirements req;
    vkGetBufferMemoryRequirements(f->device, *out_buffer, &req);

    uint32_t mt = hw_font_find_mem_(f->phys, req.memoryTypeBits, props);
    if (mt == UINT32_MAX) {
        vkDestroyBuffer(f->device, *out_buffer, NULL);
        *out_buffer = VK_NULL_HANDLE;
        return false;
    }

    VkMemoryAllocateInfo mai = {0};
    mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    mai.allocationSize = req.size;
    mai.memoryTypeIndex = mt;

    if (vkAllocateMemory(f->device, &mai, NULL, out_memory) != VK_SUCCESS) {
        vkDestroyBuffer(f->device, *out_buffer, NULL);
        *out_buffer = VK_NULL_HANDLE;
        return false;
    }

    vkBindBufferMemory(f->device, *out_buffer, *out_memory, 0);
    return true;
}

static bool hw_font_begin_one_shot_(HwFont *f,
                                    VkCommandPool *out_pool,
                                    VkCommandBuffer *out_cmd) {
    if (!f || !out_pool || !out_cmd) return false;

    VkCommandPoolCreateInfo pci = {0};
    pci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pci.queueFamilyIndex = f->queue_family;
    pci.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;

    if (vkCreateCommandPool(f->device, &pci, NULL, out_pool) != VK_SUCCESS) {
        return false;
    }

    VkCommandBufferAllocateInfo ai = {0};
    ai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    ai.commandPool = *out_pool;
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1;

    if (vkAllocateCommandBuffers(f->device, &ai, out_cmd) != VK_SUCCESS) {
        vkDestroyCommandPool(f->device, *out_pool, NULL);
        *out_pool = VK_NULL_HANDLE;
        return false;
    }

    VkCommandBufferBeginInfo bi = {0};
    bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    if (vkBeginCommandBuffer(*out_cmd, &bi) != VK_SUCCESS) {
        vkDestroyCommandPool(f->device, *out_pool, NULL);
        *out_pool = VK_NULL_HANDLE;
        return false;
    }

    return true;
}

static bool hw_font_end_one_shot_(HwFont *f,
                                  VkCommandPool pool,
                                  VkCommandBuffer cmd) {
    if (!f || !pool || !cmd) return false;

    if (vkEndCommandBuffer(cmd) != VK_SUCCESS) {
        vkDestroyCommandPool(f->device, pool, NULL);
        return false;
    }

    VkSubmitInfo si = {0};
    si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.commandBufferCount = 1;
    si.pCommandBuffers = &cmd;

    bool ok = vkQueueSubmit(f->queue, 1, &si, VK_NULL_HANDLE) == VK_SUCCESS;
    if (ok) {
        vkQueueWaitIdle(f->queue);
    }

    vkDestroyCommandPool(f->device, pool, NULL);
    return ok;
}

static void hw_font_image_barrier_(VkCommandBuffer cmd,
                                   VkImage image,
                                   VkImageLayout old_layout,
                                   VkImageLayout new_layout,
                                   VkAccessFlags src_access,
                                   VkAccessFlags dst_access,
                                   VkPipelineStageFlags src_stage,
                                   VkPipelineStageFlags dst_stage) {
    VkImageMemoryBarrier barrier = {0};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = old_layout;
    barrier.newLayout = new_layout;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.layerCount = 1;
    barrier.srcAccessMask = src_access;
    barrier.dstAccessMask = dst_access;

    vkCmdPipelineBarrier(cmd,
                         src_stage,
                         dst_stage,
                         0,
                         0, NULL,
                         0, NULL,
                         1, &barrier);
}

static bool hw_font_create_image_(HwFont *f,
                                  const unsigned char *pixels,
                                  int w,
                                  int h) {
    if (!f || !pixels || w <= 0 || h <= 0) return false;

    VkDeviceSize image_size = (VkDeviceSize)(w * h);

    VkBuffer staging_buffer = VK_NULL_HANDLE;
    VkDeviceMemory staging_memory = VK_NULL_HANDLE;

    if (!hw_font_create_buffer_(
            f,
            image_size,
            VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
            VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
            &staging_buffer,
            &staging_memory)) {
        fprintf(stderr, "[font] erro ao criar staging buffer do atlas\n");
        return false;
    }

    void *mapped = NULL;
    if (vkMapMemory(f->device, staging_memory, 0, image_size, 0, &mapped) != VK_SUCCESS) {
        vkDestroyBuffer(f->device, staging_buffer, NULL);
        vkFreeMemory(f->device, staging_memory, NULL);
        return false;
    }

    memcpy(mapped, pixels, (size_t)image_size);

    VkMappedMemoryRange range = {0};
    range.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
    range.memory = staging_memory;
    range.offset = 0;
    range.size = image_size;
    vkFlushMappedMemoryRanges(f->device, 1, &range);
    vkUnmapMemory(f->device, staging_memory);

    VkImageCreateInfo ici = {0};
    ici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ici.imageType = VK_IMAGE_TYPE_2D;
    ici.format = VK_FORMAT_R8_UNORM;
    ici.extent.width = (uint32_t)w;
    ici.extent.height = (uint32_t)h;
    ici.extent.depth = 1;
    ici.mipLevels = 1;
    ici.arrayLayers = 1;
    ici.samples = VK_SAMPLE_COUNT_1_BIT;
    ici.tiling = VK_IMAGE_TILING_OPTIMAL;
    ici.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    ici.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    if (vkCreateImage(f->device, &ici, NULL, &f->image) != VK_SUCCESS) {
        vkDestroyBuffer(f->device, staging_buffer, NULL);
        vkFreeMemory(f->device, staging_memory, NULL);
        return false;
    }

    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(f->device, f->image, &req);

    uint32_t mt = hw_font_find_mem_(f->phys,
                                    req.memoryTypeBits,
                                    VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (mt == UINT32_MAX) {
        vkDestroyBuffer(f->device, staging_buffer, NULL);
        vkFreeMemory(f->device, staging_memory, NULL);
        return false;
    }

    VkMemoryAllocateInfo mai = {0};
    mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    mai.allocationSize = req.size;
    mai.memoryTypeIndex = mt;

    if (vkAllocateMemory(f->device, &mai, NULL, &f->memory) != VK_SUCCESS) {
        vkDestroyBuffer(f->device, staging_buffer, NULL);
        vkFreeMemory(f->device, staging_memory, NULL);
        return false;
    }

    vkBindImageMemory(f->device, f->image, f->memory, 0);

    VkCommandPool pool = VK_NULL_HANDLE;
    VkCommandBuffer cmd = VK_NULL_HANDLE;

    if (!hw_font_begin_one_shot_(f, &pool, &cmd)) {
        vkDestroyBuffer(f->device, staging_buffer, NULL);
        vkFreeMemory(f->device, staging_memory, NULL);
        return false;
    }

    hw_font_image_barrier_(
        cmd, f->image,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        0, VK_ACCESS_TRANSFER_WRITE_BIT,
        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT
    );

    VkBufferImageCopy copy = {0};
    copy.bufferOffset = 0;
    copy.bufferRowLength = 0;
    copy.bufferImageHeight = 0;
    copy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    copy.imageSubresource.mipLevel = 0;
    copy.imageSubresource.baseArrayLayer = 0;
    copy.imageSubresource.layerCount = 1;
    copy.imageOffset = (VkOffset3D){0, 0, 0};
    copy.imageExtent = (VkExtent3D){(uint32_t)w, (uint32_t)h, 1};

    vkCmdCopyBufferToImage(cmd,
                           staging_buffer,
                           f->image,
                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                           1,
                           &copy);

    hw_font_image_barrier_(
        cmd, f->image,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        VK_ACCESS_TRANSFER_WRITE_BIT,
        VK_ACCESS_SHADER_READ_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT
    );

    if (!hw_font_end_one_shot_(f, pool, cmd)) {
        vkDestroyBuffer(f->device, staging_buffer, NULL);
        vkFreeMemory(f->device, staging_memory, NULL);
        return false;
    }

    vkDestroyBuffer(f->device, staging_buffer, NULL);
    vkFreeMemory(f->device, staging_memory, NULL);

    VkImageViewCreateInfo vci = {0};
    vci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    vci.image = f->image;
    vci.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vci.format = VK_FORMAT_R8_UNORM;
    vci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    vci.subresourceRange.levelCount = 1;
    vci.subresourceRange.layerCount = 1;

    if (vkCreateImageView(f->device, &vci, NULL, &f->view) != VK_SUCCESS) {
        return false;
    }

    VkSamplerCreateInfo sci = {0};
    sci.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sci.magFilter = VK_FILTER_LINEAR;
    sci.minFilter = VK_FILTER_LINEAR;
    sci.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    sci.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.maxLod = 0.0f;

    if (vkCreateSampler(f->device, &sci, NULL, &f->sampler) != VK_SUCCESS) {
        return false;
    }

    return true;
}

/* ===================================================================
Carregamento
=================================================================== */
HwFont *hw_font_load(VkDevice device,
                     VkPhysicalDevice phys,
                     uint32_t queue_family,
                     VkQueue queue,
                     const char *ttf_path,
                     float size_px) {
    if (!device || !phys || !queue || !ttf_path || size_px <= 0.0f) {
        return NULL;
    }

    FILE *fp = fopen(ttf_path, "rb");
    if (!fp) {
        fprintf(stderr, "[font] nao consegui abrir '%s'\n", ttf_path);
        return NULL;
    }

    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    if (sz <= 0) { fclose(fp); return NULL; }

    unsigned char *ttf = (unsigned char *)malloc((size_t)sz);
    if (!ttf) { fclose(fp); return NULL; }

    if (fread(ttf, 1, (size_t)sz, fp) != (size_t)sz) {
        free(ttf);
        fclose(fp);
        return NULL;
    }
    fclose(fp);

    stbtt_fontinfo info;
    if (!stbtt_InitFont(&info, ttf, 0)) {
        fprintf(stderr, "[font] InitFont falhou (%s)\n", ttf_path);
        free(ttf);
        return NULL;
    }

    HwFont *f = (HwFont *)calloc(1, sizeof(HwFont));
    if (!f) { free(ttf); return NULL; }

    f->device = device;
    f->phys = phys;
    f->queue_family = queue_family;
    f->queue = queue;
    f->size_px = size_px;

    float scale = stbtt_ScaleForPixelHeight(&info, size_px);

    int ascent, descent, line_gap;
    stbtt_GetFontVMetrics(&info, &ascent, &descent, &line_gap);
    f->ascent = (float)ascent * scale;
    f->descent = (float)descent * scale;
    f->line_gap = (float)line_gap * scale;

    const int atlas_w = HW_FONT_ATLAS_W;
    const int atlas_h = HW_FONT_ATLAS_H;

    unsigned char *bitmap =
        (unsigned char *)calloc((size_t)(atlas_w * atlas_h), 1);
    if (!bitmap) { free(f); free(ttf); return NULL; }

    int pen_x = 1;
    int pen_y = 1;
    int row_h = 0;
    const int padding = 1;

    for (int c = 32; c <= 126; c++) {
        int gx0, gy0, gx1, gy1;
        stbtt_GetCodepointBitmapBox(&info, c, scale, scale,
                                    &gx0, &gy0, &gx1, &gy1);

        int gw = gx1 - gx0;
        int gh = gy1 - gy0;
        if (gw < 0) gw = 0;
        if (gh < 0) gh = 0;

        if (pen_x + gw + padding >= atlas_w) {
            pen_x = 1;
            pen_y += row_h + padding;
            row_h = 0;
        }

        if (pen_y + gh + padding >= atlas_h) {
            fprintf(stderr, "[font] atlas cheio (c=%d)\n", c);
            free(bitmap);
            free(f);
            free(ttf);
            return NULL;
        }

        if (gw > 0 && gh > 0) {
            unsigned char *dst =
                bitmap + (size_t)pen_y * (size_t)atlas_w + (size_t)pen_x;
            stbtt_MakeCodepointBitmap(&info,
                                      dst,
                                      gw,
                                      gh,
                                      atlas_w,
                                      scale,
                                      scale,
                                      c);
        }

        int adv, lsb;
        stbtt_GetCodepointHMetrics(&info, c, &adv, &lsb);

        HwGlyph *g = &f->glyphs[c - 32];
        g->u0 = (float)pen_x / (float)atlas_w;
        g->v0 = (float)pen_y / (float)atlas_h;
        g->u1 = (float)(pen_x + gw) / (float)atlas_w;
        g->v1 = (float)(pen_y + gh) / (float)atlas_h;
        g->xoff = (float)gx0;
        g->yoff = (float)gy0;
        g->advance = (float)adv * scale;
        g->w = gw;
        g->h = gh;

        pen_x += gw + padding;
        if (gh > row_h) row_h = gh;
    }

    f->atlas_bitmap = bitmap;
    f->atlas_w = atlas_w;
    f->atlas_h = atlas_h;

    if (!hw_font_create_image_(f, bitmap, atlas_w, atlas_h)) {
        fprintf(stderr, "[font] falha ao criar VkImage do atlas\n");
        hw_font_destroy(f);
        free(ttf);
        return NULL;
    }

    free(ttf);

    fprintf(stderr, "[font] fonte carregada: %s (%.1fpx)\n",
            ttf_path, size_px);

    return f;
}

/* ===================================================================
Descriptor
=================================================================== */
bool hw_font_create_descriptor(HwFont *f, VkDescriptorPool pool) {
    if (!f || !pool) return false;
    if (f->desc_set != VK_NULL_HANDLE) return true;

    VkDescriptorSetLayoutBinding b = {0};
    b.binding = 0;
    b.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    b.descriptorCount = 1;
    b.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo lci = {0};
    lci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    lci.bindingCount = 1;
    lci.pBindings = &b;

    if (f->desc_layout == VK_NULL_HANDLE) {
        if (vkCreateDescriptorSetLayout(f->device,
                                        &lci,
                                        NULL,
                                        &f->desc_layout) != VK_SUCCESS) {
            return false;
        }
    }

    VkDescriptorSetAllocateInfo ai = {0};
    ai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    ai.descriptorPool = pool;
    ai.descriptorSetCount = 1;
    ai.pSetLayouts = &f->desc_layout;

    if (vkAllocateDescriptorSets(f->device, &ai, &f->desc_set) != VK_SUCCESS) {
        f->desc_set = VK_NULL_HANDLE;
        return false;
    }

    VkDescriptorImageInfo ii = {0};
    ii.sampler = f->sampler;
    ii.imageView = f->view;
    ii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    VkWriteDescriptorSet w = {0};
    w.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    w.dstSet = f->desc_set;
    w.dstBinding = 0;
    w.dstArrayElement = 0;
    w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    w.descriptorCount = 1;
    w.pImageInfo = &ii;

    vkUpdateDescriptorSets(f->device, 1, &w, 0, NULL);

    return true;
}

/* ===================================================================
Destruição
✅ CORRIGIDO: HwFont *f (ponteiro, não valor)
=================================================================== */
void hw_font_destroy(HwFont *f) {
    if (!f) return;

    if (f->device) {
        /* desc_set é liberado junto com o VkDescriptorPool dono.
           Aqui destruímos apenas o layout e os objetos próprios da fonte. */
        if (f->desc_layout) {
            vkDestroyDescriptorSetLayout(f->device, f->desc_layout, NULL);
            f->desc_layout = VK_NULL_HANDLE;
        }
        if (f->sampler) {
            vkDestroySampler(f->device, f->sampler, NULL);
            f->sampler = VK_NULL_HANDLE;
        }
        if (f->view) {
            vkDestroyImageView(f->device, f->view, NULL);
            f->view = VK_NULL_HANDLE;
        }
        if (f->image) {
            vkDestroyImage(f->device, f->image, NULL);
            f->image = VK_NULL_HANDLE;
        }
        if (f->memory) {
            vkFreeMemory(f->device, f->memory, NULL);
            f->memory = VK_NULL_HANDLE;
        }
    }

    free(f->atlas_bitmap);
    f->atlas_bitmap = NULL;
    free(f);
}

/* ===================================================================
Consulta de glifo / métrica
=================================================================== */
const HwGlyph *hw_font_glyph(const HwFont *f, char c) {
    if (!f) return NULL;
    unsigned char uc = (unsigned char)c;
    if (uc < 32 || uc > 126) return NULL;
    return &f->glyphs[(int)uc - 32];
}

float hw_font_measure(const HwFont *f, const char *text) {
    if (!f || !text) return 0.0f;
    float total = 0.0f;
    for (const char *p = text; *p; p++) {
        const HwGlyph *g = hw_font_glyph(f, *p);
        if (g) total += g->advance;
        /* Bytes UTF-8 >= 128 são ignorados nesta versão ASCII.
           Suporte UTF-8 completo pode entrar depois. */
    }
    return total;
}

float hw_font_line_height(const HwFont *f) {
    if (!f) return 0.0f;
    return f->ascent - f->descent + f->line_gap;
}

/* ===================================================================
Debug
=================================================================== */
bool hw_font_dump_atlas(const HwFont *f, const char *path) {
    if (!f || !path || !f->atlas_bitmap) return false;
    FILE *fp = fopen(path, "wb");
    if (!fp) return false;
    fprintf(fp, "P5\n%d %d\n255\n", f->atlas_w, f->atlas_h);
    size_t n = (size_t)(f->atlas_w * f->atlas_h);
    bool ok = fwrite(f->atlas_bitmap, 1, n, fp) == n;
    fclose(fp);
    return ok;
}

#ifdef __cplusplus
}
#endif

#endif /* HAMSTER_FONT_IMPLEMENTATION_DONE */
#endif /* HAMSTER_FONT_IMPLEMENTATION */