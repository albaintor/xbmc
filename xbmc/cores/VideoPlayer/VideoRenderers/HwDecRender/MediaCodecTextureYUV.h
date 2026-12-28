/*
 *  Copyright (C) 2026 Team Kodi
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#pragma once

#include "guilib/Shader.h"

#include "system_gl.h"

class CMediaCodecVideoBuffer;
struct VideoPicture;

/*!
 * \brief Copies pictures of MediaCodec to textures of their planes.
 *
 * A SurfaceTexture only has its latest picture, and as RGB. For use on the render thread.
 */
class CMediaCodecTextureYUV : private Shaders::CGLSLShaderProgram
{
public:
  CMediaCodecTextureYUV();
  ~CMediaCodecTextureYUV() override;

  //! \return whether the graphics system can render to such planes
  static bool IsSupported();

  /*!
   * \param planes The textures of Y and of UV, created when they are 0
   * \return false when MediaCodec has already taken the picture back
   */
  bool Read(CMediaCodecVideoBuffer& buffer, const VideoPicture& picture, GLuint* planes);

private:
  void OnCompiledAndLinked() override;
  void DrawPlanes(const VideoPicture& picture, const float* textureMatrix, const GLuint* planes);

  GLuint m_framebuffer{0};
  GLint m_position{-1};
  GLint m_textureMatrix{-1};
  GLint m_rows{-1};
};
