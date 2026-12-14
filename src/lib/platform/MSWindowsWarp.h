/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "platform/MSWindowsHook.h"

namespace deskflow::platform {

// Called after PRE_WARP. Return false if a pending drain had to be interrupted.
inline bool discardWarpMotion()
{
  // warpCursorNoFlush posts both markers on this thread. If the second post
  // failed, leave real motion queued and never wait for a future warp.
  MSG msg{};
  if (!PeekMessage(&msg, nullptr, DESKFLOW_MSG_POST_WARP, DESKFLOW_MSG_POST_WARP, PM_NOREMOVE) ||
      msg.message != DESKFLOW_MSG_POST_WARP)
    return true;

  constexpr unsigned maxWarpMessages = 1024;
  for (unsigned i = 0; i < maxWarpMessages; ++i) {
    // The queued POST may belong to a later PRE. Leave that pair intact.
    if (!PeekMessage(&msg, nullptr, DESKFLOW_MSG_MOUSE_MOVE, DESKFLOW_MSG_PRE_WARP, PM_NOREMOVE))
      break;
    if (msg.message == WM_QUIT || msg.message == DESKFLOW_MSG_PRE_WARP)
      break;
    if (!PeekMessage(&msg, nullptr, DESKFLOW_MSG_MOUSE_MOVE, DESKFLOW_MSG_POST_WARP, PM_REMOVE))
      break;
    if (msg.message == WM_QUIT) {
      PostQuitMessage(static_cast<int>(msg.wParam));
      break;
    }
    if (msg.message == DESKFLOW_MSG_POST_WARP)
      return true;
  }
  return false;
}

} // namespace deskflow::platform
