/*
 *  Copyright (C) 2026 Team Kodi
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#version 100

attribute vec4 m_attrpos;
varying vec2 m_cord;
uniform mat4 m_textureMatrix;

void main()
{
  gl_Position = m_attrpos;
  // The matrix expects the origin at the bottom of the picture
  m_cord = (m_textureMatrix * vec4(0.5 + 0.5 * m_attrpos.x, 0.5 - 0.5 * m_attrpos.y, 0.0, 1.0)).xy;
}
