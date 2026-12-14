/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-FileCopyrightText: (C) 2025 Chris Rizzitello <sithlord48@gmail.com>
 * SPDX-FileCopyrightText: (C) 2014 - 2016 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "ServerTests.h"

#include "server/RemoteMotion.h"
#include "server/Server.h"

using namespace std::chrono_literals;

void ServerTests::SwitchToComputerInfo_alloc_computer()
{
  auto actual = new Server::SwitchToComputerInfo("test");
  QCOMPARE(actual->m_computer, "test");
  delete actual;
}

void ServerTests::KeyboardBroadcastInfo_alloc_stateAndComputers()
{
  auto info = new Server::KeyboardBroadcastInfo(Server::KeyboardBroadcastInfo::State::kOn, "test");
  QCOMPARE(info->m_state, Server::KeyboardBroadcastInfo::State::kOn);
  QCOMPARE(info->m_computers, "test");
  delete info;
}

void ServerTests::remoteMotion_coalescesBurstAndPreservesFinalPosition()
{
  RemoteMotion motion;
  const RemoteMotion::Clock::time_point start{};
  int sent = 0;
  for (int i = 0; i < 8000; ++i) {
    const auto now = start + i * 125us;
    if (motion.offer(i, -i, now) == 0.0) {
      const auto point = motion.take(now);
      QCOMPARE(point.x, i);
      QCOMPARE(point.y, -i);
      ++sent;
    }
  }

  QCOMPARE(sent, 125);
  QVERIFY(motion.hasPending());
  const auto last = motion.take(start + 1s);
  QCOMPARE(last.x, 7999);
  QCOMPARE(last.y, -7999);
  QVERIFY(!motion.hasPending());
}

void ServerTests::remoteMotion_keepsDeadlineAndFlushesBeforeInput()
{
  RemoteMotion motion;
  const RemoteMotion::Clock::time_point start{};
  QCOMPARE(motion.offer(10, 20, start), 0.0);
  motion.take(start);
  QCOMPARE(motion.offer(11, 21, start + 1ms), 0.007);
  QCOMPARE(motion.offer(12, 22, start + 3ms), 0.005);

  const auto point = motion.take(start + 4ms);
  QCOMPARE(point.x, 12);
  QCOMPARE(point.y, 22);
  QVERIFY(!motion.hasPending());
  QCOMPARE(motion.offer(13, 23, start + 12ms), 0.0);
}

void ServerTests::remoteMotion_resetDropsPreviousClientPosition()
{
  RemoteMotion motion;
  const RemoteMotion::Clock::time_point start{};
  motion.offer(1, 2, start);
  motion.take(start);
  QVERIFY(motion.offer(3, 4, start + 1ms) > 0.0);
  motion.reset();
  QVERIFY(!motion.hasPending());
  QCOMPARE(motion.offer(5, 6, start + 2ms), 0.0);
}

QTEST_MAIN(ServerTests)
