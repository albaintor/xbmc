/*
 *  Copyright (C) 2026 Team Kodi
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#include "MediaCodecTextureYUV.h"

#include "ServiceBroker.h"
#include "cores/VideoPlayer/DVDCodecs/Video/DVDVideoCodecAndroidMediaCodec.h"
#include "cores/VideoPlayer/VideoRenderers/VideoShaders/ConversionMatrix.h"
#include "rendering/RenderSystem.h"
#include "utils/GLUtils.h"

#include <array>

namespace
{
constexpr std::array<GLenum, 5> DISABLED{GL_BLEND, GL_CULL_FACE, GL_DEPTH_TEST, GL_SCISSOR_TEST,
                                         GL_STENCIL_TEST};
constexpr int PLANES = 2;

unsigned int GetPlaneSize(int plane, unsigned int size)
{
  return plane ? (size + 1) / 2 : size;
}

using Row = std::array<GLfloat, 4>;

//! \return what Y, U and V take from red, green, blue and 1, as the renderer converts them back
std::array<Row, 3> GetYuvRows(const VideoPicture& picture)
{
  // The columns are those of Y, U and V: from V to red and from U to blue
  const Matrix4 toRgb = CConvertMatrix()
                            .SetSourceColorSpace(picture.color_space)
                            .SetSourceLimitedRange(false)
                            .GetYuvMat();
  const float vToRed = toRgb[2][0];
  const float uToBlue = toRgb[1][2];
  const float red = 1.0f - vToRed / 2.0f;
  const float blue = 1.0f - uToBlue / 2.0f;
  const float green = 1.0f - red - blue;

  const bool full = picture.color_range == 1;
  const float luma = full ? 1.0f : 219.0f / 255.0f;
  const float black = full ? 0.0f : 16.0f / 255.0f;
  const float chroma = full ? 1.0f : 224.0f / 255.0f;
  const float zero = full ? 0.5f : 128.0f / 255.0f;
  const float u = chroma / uToBlue;
  const float v = chroma / vToRed;
  return {{{luma * red, luma * green, luma * blue, black},
           {-u * red, -u * green, u * (1.0f - blue), zero},
           {v * (1.0f - red), -v * green, -v * blue, zero}}};
}
} // namespace

CMediaCodecTextureYUV::CMediaCodecTextureYUV()
  : CGLSLShaderProgram("gles_mediacodec_yuv.vert", "gles_mediacodec_yuv.frag")
{
}

CMediaCodecTextureYUV::~CMediaCodecTextureYUV()
{
  if (m_framebuffer)
    glDeleteFramebuffers(1, &m_framebuffer);
}

bool CMediaCodecTextureYUV::IsSupported()
{
  unsigned int major = 0;
  unsigned int minor = 0;
  CServiceBroker::GetRenderSystem()->GetRenderVersion(major, minor);
  return major >= 3;
}

void CMediaCodecTextureYUV::OnCompiledAndLinked()
{
  m_position = glGetAttribLocation(ProgramHandle(), "m_attrpos");
  m_textureMatrix = glGetUniformLocation(ProgramHandle(), "m_textureMatrix");
  m_rows = glGetUniformLocation(ProgramHandle(), "m_rows");
}

bool CMediaCodecTextureYUV::Read(CMediaCodecVideoBuffer& buffer,
                                 const VideoPicture& picture,
                                 GLuint* planes)
{
  if (buffer.GetBufferId() < 0 || (!OK() && !CompileAndLink()))
    return false;

  if (!m_framebuffer)
    glGenFramebuffers(1, &m_framebuffer);

  for (int i = 0; i < PLANES; ++i)
  {
    if (planes[i])
      continue;
    glGenTextures(1, &planes[i]);
    glBindTexture(GL_TEXTURE_2D, planes[i]);
    glTexImage2D(GL_TEXTURE_2D, 0, i ? GL_RG8 : GL_R8, GetPlaneSize(i, picture.iWidth),
                 GetPlaneSize(i, picture.iHeight), 0, i ? GL_RG : GL_RED, GL_UNSIGNED_BYTE,
                 nullptr);
  }
  glBindTexture(GL_TEXTURE_2D, 0);

  glActiveTexture(GL_TEXTURE0);
  buffer.ReleaseOutputBuffer(true, 0);
  buffer.UpdateTexImage();
  float textureMatrix[16];
  buffer.GetTransformMatrix(textureMatrix);

  glBindTexture(GL_TEXTURE_EXTERNAL_OES, buffer.GetTextureId());
  DrawPlanes(picture, textureMatrix, planes);
  glBindTexture(GL_TEXTURE_EXTERNAL_OES, 0);
  VerifyGLState();
  return true;
}

void CMediaCodecTextureYUV::DrawPlanes(const VideoPicture& picture,
                                       const float* textureMatrix,
                                       const GLuint* planes)
{
  GLint framebuffer = 0;
  GLint viewport[4] = {};
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &framebuffer);
  glGetIntegerv(GL_VIEWPORT, viewport);
  GLboolean colorMask[4] = {};
  glGetBooleanv(GL_COLOR_WRITEMASK, colorMask);
  glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
  std::array<GLboolean, DISABLED.size()> enabled;
  for (size_t i = 0; i < DISABLED.size(); ++i)
  {
    enabled[i] = glIsEnabled(DISABLED[i]);
    glDisable(DISABLED[i]);
  }

  const std::array<Row, 3> rows = GetYuvRows(picture);
  static constexpr GLfloat corners[] = {-1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f};
  glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
  Enable();
  glUniformMatrix4fv(m_textureMatrix, 1, GL_FALSE, textureMatrix);
  glVertexAttribPointer(m_position, 2, GL_FLOAT, GL_FALSE, 0, corners);
  glEnableVertexAttribArray(m_position);
  for (int i = 0; i < PLANES; ++i)
  {
    glUniform4fv(m_rows, 2, rows[i].data());
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, planes[i], 0);
    glViewport(0, 0, GetPlaneSize(i, picture.iWidth), GetPlaneSize(i, picture.iHeight));
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  }
  glDisableVertexAttribArray(m_position);
  Disable();

  for (size_t i = 0; i < DISABLED.size(); ++i)
  {
    if (enabled[i])
      glEnable(DISABLED[i]);
  }
  glColorMask(colorMask[0], colorMask[1], colorMask[2], colorMask[3]);
  glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
  glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
}
