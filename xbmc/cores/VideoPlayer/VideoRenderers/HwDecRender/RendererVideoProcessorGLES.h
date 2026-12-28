/*
 *  Copyright (C) 2026 Team Kodi
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#pragma once

#include "cores/VideoPlayer/VideoRenderers/LinuxRendererGLES.h"
#if defined(TARGET_ANDROID)
#include "MediaCodecTextureYUV.h"
#else
#include "DRMPRIMEEGL.h"
#endif

#include <array>
#include <cstdint>
#include <memory>

namespace KODI::UTILS::EGL
{
class CEGLFence;
}

class CAddonVideoProcessor;
struct VIDEO_PROCESSOR_STREAM;
struct VIDEO_PROCESSOR_TEXTURES;
struct VideoProcessorSource;

/*!
 * \brief Shows the pictures that a video processing add-on renders from its source pictures.
 */
class CRendererVideoProcessorGLES : public CLinuxRendererGLES
{
public:
  static void Register();
  static bool Describe(const VideoPicture& picture,
                       VIDEO_PROCESSOR_STREAM& stream,
                       std::shared_ptr<void>& device);

  CRendererVideoProcessorGLES();
  ~CRendererVideoProcessorGLES() override;

  bool Configure(const VideoPicture& picture, float fps, unsigned int orientation) override;
  bool ConfigChanged(const VideoPicture& picture) override;
  void ReleaseBuffer(int index) override;
  bool NeedBuffer(int index) override;

protected:
  bool CreateTexture(int index) override;
  void DeleteTexture(int index) override;
  bool UploadTexture(int index) override;
  void AfterRenderHook(int index) override;
  EShaderFormat GetShaderFormat() override;

private:
  struct Upload
  {
    uint64_t id{0};
    GLuint planes[3]{};
  };

  bool GetTextures(const VideoProcessorSource& source, VIDEO_PROCESSOR_TEXTURES& textures);
  bool UploadSource(const VideoProcessorSource& source, Upload& upload);

  std::shared_ptr<CAddonVideoProcessor> m_processor;
  bool m_planar{true};
  int m_textureBits{8}; //!< depth of source textures that need scaling, otherwise 8
  int m_renderedIndex{-1}; //!< the add-on only keeps the textures of its latest picture

  std::array<Upload, 2> m_uploads; //!< copies of the current and the next picture
#if defined(TARGET_ANDROID)
  CMediaCodecTextureYUV m_mediaCodec;
#else
  CDRMPRIMETexturePool m_texturePool;
#endif
  //! Not set on Android, where the GPU does not read the pictures after UploadTexture()
  std::array<std::unique_ptr<KODI::UTILS::EGL::CEGLFence>, NUM_BUFFERS> m_fences;
  std::array<bool, NUM_BUFFERS> m_rendered{}; //!< since its fence
};
