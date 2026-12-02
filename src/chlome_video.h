#pragma once
#include "platform.h"
#include <cstdint>
#include <cstring>

namespace chlome {

class Video {
 public:
  bool Init(int width, int height) {
    width_ = width;
    height_ = height;
#if defined(CHLOME_PS4_BUILD)
    // Keep this sequence aligned with OpenOrbis samples/_common/graphics.cpp:
    // one contiguous direct-memory allocation, 0x33 CPU/GPU mapping, and a
    // 60 Hz flip rate. A valid PKG can still exit at launch if video-out is
    // initialized with an invalid buffer arrangement.
    int32_t user = ORBIS_VIDEO_USER_MAIN;
    handle_ = sceVideoOutOpen(user, ORBIS_VIDEO_OUT_BUS_MAIN, 0, nullptr);
    if (handle_ < 0) return false;

    frame_bytes_ = (size_t)width_ * height_ * 4;
    direct_mem_size_ = (frame_bytes_ * 2 + 0x1FFFFF) & ~((size_t)0x1FFFFF);
    if (sceKernelAllocateDirectMemory(
            0, (off_t)sceKernelGetDirectMemorySize(), direct_mem_size_,
            0x200000, ORBIS_KERNEL_WB_ONION, &direct_mem_off_) != ORBIS_OK)
      return false;

    void* mapped = nullptr;
    if (sceKernelMapDirectMemory(
            &mapped, direct_mem_size_,
            ORBIS_KERNEL_PROT_CPU_RW | ORBIS_KERNEL_PROT_GPU_RW,
            0, direct_mem_off_, 0x200000) != ORBIS_OK) {
      sceKernelReleaseDirectMemory(direct_mem_off_, direct_mem_size_);
      direct_mem_off_ = 0;
      direct_mem_size_ = 0;
      return false;
    }

    buffers_[0] = static_cast<uint32_t*>(mapped);
    buffers_[1] = reinterpret_cast<uint32_t*>(
        reinterpret_cast<uint8_t*>(mapped) + frame_bytes_);
    std::memset(mapped, 0, frame_bytes_ * 2);

    void* buf_ptrs[2] = {buffers_[0], buffers_[1]};
    OrbisVideoOutBufferAttribute attribute{};
    // These values match the OpenOrbis graphics sample: scan-out RGBA,
    // linear tiling, 16:9 aspect ratio.
    sceVideoOutSetBufferAttribute(
        &attribute, 0x80000000, 1, 0,
        (uint32_t)width_, (uint32_t)height_, (uint32_t)width_);
    if (sceVideoOutRegisterBuffers(handle_, 0, buf_ptrs, 2, &attribute) != ORBIS_OK) {
      sceKernelReleaseDirectMemory(direct_mem_off_, direct_mem_size_);
      direct_mem_off_ = 0;
      direct_mem_size_ = 0;
      return false;
    }
    sceVideoOutSetFlipRate(handle_, ORBIS_VIDEO_OUT_FLIP_60HZ);
    return true;
#else
    // Host-check path: plain heap memory standing in for scan-out memory.
    auto& fb = MockFB();
    fb.width = width_;
    fb.height = height_;
    fb.pixels.assign((size_t)width_ * height_, 0xFF000000u);
    buffers_[0] = fb.pixels.data();
    buffers_[1] = fb.pixels.data();  // single buffer is enough for the host check
    handle_ = sceVideoOutOpen(kMockUserId, 0, 0, nullptr);
    return true;
#endif
  }

  uint32_t* BackBuffer() { return buffers_[back_index_]; }
  int width() const { return width_; }
  int height() const { return height_; }

  void Present() {
#if defined(CHLOME_PS4_BUILD)
    sceVideoOutSubmitFlip(handle_, back_index_, ORBIS_VIDEO_OUT_FLIP_VSYNC, 0);
    sceVideoOutWaitVblank();
    back_index_ ^= 1;
#else
    sceVideoOutSubmitFlip(handle_, back_index_, 0, 0);
#endif
  }

 private:
  int32_t handle_ = -1;
  int width_ = 0, height_ = 0;
  uint32_t* buffers_[2] = {nullptr, nullptr};
  int back_index_ = 0;
#if defined(CHLOME_PS4_BUILD)
  size_t frame_bytes_ = 0;
  size_t direct_mem_size_ = 0;
  off_t direct_mem_off_ = 0;
#endif
};

}  // namespace chlome
