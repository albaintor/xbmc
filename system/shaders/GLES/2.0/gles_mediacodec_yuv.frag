/*
 *  Copyright (C) 2026 Team Kodi
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#version 100

#extension GL_OES_EGL_image_external : require

precision highp float;
uniform samplerExternalOES m_samp0;
uniform vec4 m_rows[2]; // of the matrix from RGB, for red and green of the plane
varying vec2 m_cord;

void main()
{
  vec4 rgb = vec4(texture2D(m_samp0, m_cord).rgb, 1.0);
  gl_FragColor = vec4(dot(m_rows[0], rgb), dot(m_rows[1], rgb), 0.0, 1.0);
}
