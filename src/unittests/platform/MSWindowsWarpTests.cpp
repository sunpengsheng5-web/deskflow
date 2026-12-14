/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "platform/MSWindowsWarp.h"

#include <QTest>

using deskflow::platform::discardWarpMotion;

class MSWindowsWarpTests : public QObject
{
  Q_OBJECT

  static void post(UINT message, WPARAM value = 0)
  {
    QVERIFY(PostThreadMessage(GetCurrentThreadId(), message, value, 0));
  }

  static void expectMessage(UINT message, WPARAM value = 0)
  {
    MSG msg{};
    QVERIFY(PeekMessage(&msg, nullptr, DESKFLOW_MSG_INPUT_FIRST, DESKFLOW_MSG_INPUT_LAST, PM_REMOVE));
    QCOMPARE(msg.message, message);
    QCOMPARE(msg.wParam, value);
  }

private Q_SLOTS:
  void initTestCase()
  {
    // Create a thread queue before the first PostThreadMessage.
    MSG msg{};
    PeekMessage(&msg, nullptr, 0, 0, PM_NOREMOVE);
  }

  void cleanup()
  {
    MSG msg{};
    QVERIFY(!PeekMessage(&msg, nullptr, DESKFLOW_MSG_INPUT_FIRST, DESKFLOW_MSG_INPUT_LAST, PM_NOREMOVE));
  }

  void missingPostPreservesMotion()
  {
    QVERIFY(discardWarpMotion());
    post(DESKFLOW_MSG_MOUSE_MOVE, 1);
    QVERIFY(discardWarpMotion());
    expectMessage(DESKFLOW_MSG_MOUSE_MOVE, 1);
  }

  void stopsAtNextPre()
  {
    post(DESKFLOW_MSG_MOUSE_MOVE);
    post(DESKFLOW_MSG_PRE_WARP);
    post(DESKFLOW_MSG_POST_WARP);
    QVERIFY(!discardWarpMotion());
    expectMessage(DESKFLOW_MSG_PRE_WARP);
    QVERIFY(discardWarpMotion());
  }

  void preservesButtonAndMotionAfterPost()
  {
    post(DESKFLOW_MSG_MOUSE_MOVE, 1);
    post(DESKFLOW_MSG_MOUSE_BUTTON, WM_LBUTTONDOWN);
    post(DESKFLOW_MSG_MOUSE_MOVE, 2);
    post(DESKFLOW_MSG_POST_WARP);
    post(DESKFLOW_MSG_MOUSE_MOVE, 3);
    QVERIFY(discardWarpMotion());
    expectMessage(DESKFLOW_MSG_MOUSE_BUTTON, WM_LBUTTONDOWN);
    expectMessage(DESKFLOW_MSG_MOUSE_MOVE, 3);
  }

  void boundsDrain()
  {
    for (int i = 0; i < 1024; ++i)
      post(DESKFLOW_MSG_MOUSE_MOVE);
    post(DESKFLOW_MSG_POST_WARP);
    QVERIFY(!discardWarpMotion());
    expectMessage(DESKFLOW_MSG_POST_WARP);
  }

  void preservesQuitCode()
  {
    PostQuitMessage(7);
    QVERIFY(discardWarpMotion());
    expectMessage(WM_QUIT, 7);
  }
};

QTEST_APPLESS_MAIN(MSWindowsWarpTests)
#include "MSWindowsWarpTests.moc"
