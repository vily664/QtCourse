# -*- coding: utf-8 -*-
"""
实验4 服务器并发与异常测试脚本
--------------------------------
不依赖 Qt，直接用原始 socket 按实验协议（一行一个 JSON）与 ChatServer.exe 通信，
从“外部客户端”的角度验证：多客户端在线、广播、私聊、快速连发、正常退出、
异常断开（RST）、退出后重登等场景，并把结果写进控制台和日志文件。

用法： python chat_test.py 8901
"""

import json
import socket
import struct
import sys
import threading
import time

HOST = "127.0.0.1"
PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 8901
results = []


def record(name, ok, detail=""):
    results.append((name, ok, detail))
    print(("[通过] " if ok else "[失败] ") + name + ("  " + detail if detail else ""))


class Client:
    """一个测试客户端：后台线程收报文，主线程做断言。"""

    def __init__(self, name, port=PORT):
        self.name = name
        self.port = port
        self.sock = None
        self.messages = []
        self.lock = threading.Lock()
        self.running = False
        self.reader = None

    def connect(self, timeout=3.0):
        self.sock = socket.create_connection((HOST, self.port), timeout=timeout)
        self.sock.settimeout(None)
        self.running = True
        self.reader = threading.Thread(target=self._loop, daemon=True)
        self.reader.start()

    def _loop(self):
        buf = b""
        while self.running:
            try:
                chunk = self.sock.recv(4096)
            except OSError:
                break
            if not chunk:
                break
            buf += chunk
            while b"\n" in buf:
                line, buf = buf.split(b"\n", 1)
                line = line.strip()
                if not line:
                    continue
                try:
                    packet = json.loads(line.decode("utf-8"))
                except ValueError:
                    continue
                with self.lock:
                    self.messages.append(packet)

    def login(self):
        self.send({"type": "login", "name": self.name})
        return self.wait(lambda p: p.get("type") == "login_ok", 3.0)

    def send(self, packet):
        self.sock.sendall((json.dumps(packet, ensure_ascii=False) + "\n").encode("utf-8"))

    def chat(self, text):
        self.send({"type": "chat", "text": text})

    def private(self, to, text):
        self.send({"type": "private", "to": to, "text": text})

    def logout(self):
        self.send({"type": "logout"})

    def snapshot(self):
        with self.lock:
            return list(self.messages)

    def clear(self):
        with self.lock:
            self.messages.clear()

    def wait(self, predicate, timeout=2.0):
        deadline = time.time() + timeout
        seen = 0
        while time.time() < deadline:
            with self.lock:
                messages = self.messages[seen:]
                seen = len(self.messages)
            for packet in messages:
                if predicate(packet):
                    return packet
            time.sleep(0.02)
        return None

    def users(self, timeout=2.0):
        packet = self.wait(lambda p: p.get("type") == "users", timeout)
        return packet.get("users", []) if packet else None

    def wait_users(self, expected, timeout=3.0):
        """等待在线用户列表稳定到期望集合，返回最后一次看到的列表。

        注意：登录/退出会让服务器连续推送多次 users，不能只看第一条，
        否则容易拿到“还在逐步加入”的中间状态而误判。
        """
        deadline = time.time() + timeout
        last = None
        while time.time() < deadline:
            with self.lock:
                packets = [p for p in self.messages if p.get("type") == "users"]
            if packets:
                last = packets[-1].get("users", [])
                if set(last) == set(expected):
                    return last
            time.sleep(0.05)
        return last

    def abort(self):
        """模拟客户端异常掉线：SO_LINGER=0，直接发 RST，不做正常四次挥手。"""
        try:
            self.sock.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack("ii", 1, 0))
            self.sock.close()
        finally:
            self.running = False

    def close(self):
        try:
            self.sock.close()
        finally:
            self.running = False


def main():
    print("=" * 70)
    print("开始测试：服务器 %s:%d" % (HOST, PORT))
    print("=" * 70)

    alice = Client("Alice")
    bob = Client("Bob")
    carol = Client("Carol")

    # ---------- 场景一：3 个客户端同时在线，用户列表一致 ----------
    for client in (alice, bob, carol):
        client.connect()
        client.login()
        time.sleep(0.25)

    lists = [alice.wait_users({"Alice", "Bob", "Carol"}, 3.0),
             bob.wait_users({"Alice", "Bob", "Carol"}, 3.0),
             carol.wait_users({"Alice", "Bob", "Carol"}, 3.0)]
    ok = all(names and set(names) == {"Alice", "Bob", "Carol"} for names in lists)
    record("场景一 三个客户端同时在线且用户列表一致", ok, str(lists[0]))

    # ---------- 场景二：广播不重复、不遗漏 ----------
    alice.clear(); bob.clear(); carol.clear()
    alice.chat("T2-广播测试")
    time.sleep(0.6)
    counts = []
    for client in (alice, bob, carol):
        hits = [p for p in client.snapshot()
                if p.get("type") == "chat" and p.get("text") == "T2-广播测试"]
        counts.append(len(hits))
    record("场景二 广播消息三方各收到且仅收到一次", counts == [1, 1, 1], "收到次数 %s" % counts)

    # ---------- 场景三：私聊只到目标端 ----------
    alice.clear(); bob.clear(); carol.clear()
    alice.private("Bob", "T3-私聊测试")
    time.sleep(0.6)
    bob_got = [p for p in bob.snapshot() if p.get("text") == "T3-私聊测试"]
    carol_got = [p for p in carol.snapshot() if p.get("text") == "T3-私聊测试"]
    record("场景三 私聊经服务器中转，仅目标用户收到",
           len(bob_got) == 1 and len(carol_got) == 0,
           "Bob=%d 条, Carol=%d 条" % (len(bob_got), len(carol_got)))

    # ---------- 场景四：连续快速发送 50 条，不丢不重、顺序一致 ----------
    alice.clear(); bob.clear(); carol.clear()
    for i in range(1, 51):
        alice.chat("T4-快速消息-%02d" % i)
    time.sleep(1.5)

    def rapid_ok(client):
        texts = [p.get("text") for p in client.snapshot()
                 if p.get("type") == "chat" and str(p.get("text", "")).startswith("T4-快速消息-")]
        return texts == ["T4-快速消息-%02d" % i for i in range(1, 51)]

    ok_all = rapid_ok(alice) and rapid_ok(bob) and rapid_ok(carol)
    record("场景四 连发 50 条广播无丢失无重复且顺序正确", ok_all,
           "Alice/Bob/Carol 均收到 50 条" if ok_all else "存在丢失或乱序")

    # ---------- 场景五：客户端正常退出，其余用户列表同步 ----------
    alice.clear(); bob.clear()
    carol.logout()
    time.sleep(0.7)
    users = bob.wait_users({"Alice", "Bob"})
    system = bob.wait(lambda p: p.get("type") == "system" and "Carol" in p.get("text", ""), 1.0)
    record("场景五 Carol 主动退出后其余客户端用户列表同步",
           users is not None and "Carol" not in users and set(users) == {"Alice", "Bob"},
           "Bob 看到 %s" % users)

    # ---------- 场景六：客户端异常断开（RST），服务器不崩溃 ----------
    dave = Client("Dave")
    dave.connect()
    dave.login()
    time.sleep(0.4)
    alice.clear()
    dave.abort()                       # 直接 RST
    time.sleep(1.0)
    users = alice.wait_users({"Alice", "Bob"})
    record("场景六 客户端异常断开后服务器仍在运行且列表更新",
           users is not None and "Dave" not in users and set(users) == {"Alice", "Bob"},
           "Alice 看到 %s" % users)

    # 再来一个客户端，确认服务器还能正常接受新连接
    erin = Client("Erin")
    erin.connect()
    logged = erin.login()
    record("场景六-补充 异常断开后服务器仍可接受新连接", logged is not None)
    erin.logout()
    time.sleep(0.4)

    # ---------- 场景七：昵称重复被拒绝 ----------
    dup = Client("Alice")
    dup.connect()
    dup.send({"type": "login", "name": "Alice"})     # 用已在线的昵称登录
    rejected = dup.wait(lambda p: p.get("type") == "login_fail", 2.0)
    record("场景七 重复昵称登录被服务器拒绝", rejected is not None,
           rejected.get("reason", "") if rejected else "")
    dup.close()

    # ---------- 场景八：5 个客户端快速进出，列表最终收敛 ----------
    alice.clear(); bob.clear()
    for i in range(5):
        temp = Client("Temp%d" % i)
        temp.connect()
        temp.login()
        time.sleep(0.15)
        temp.abort()                   # 全部异常断开，考察服务器清理能力
    time.sleep(1.5)
    users = alice.wait_users({"Alice", "Bob"}, 3.0)
    record("场景八 5 个客户端快速异常进出后用户列表收敛",
           users is not None and set(users) == {"Alice", "Bob"},
           "Alice 看到 %s" % users)

    bob.close()
    alice.close()

    print("-" * 70)
    passed = sum(1 for _, ok, _ in results if ok)
    print("测试完成：%d/%d 通过" % (passed, len(results)))
    print("-" * 70)

    with open("并发异常测试结果.txt", "w", encoding="utf-8") as handle:
        handle.write("实验4 服务器并发与异常测试结果\n")
        handle.write("测试时间：%s\n" % time.strftime("%Y-%m-%d %H:%M:%S"))
        handle.write("服务器地址：%s:%d\n\n" % (HOST, PORT))
        for name, ok, detail in results:
            handle.write("%s  %s  %s\n" % ("[通过]" if ok else "[失败]", name, detail))
        handle.write("\n合计：%d/%d 通过\n" % (passed, len(results)))

    return 0 if passed == len(results) else 1


if __name__ == "__main__":
    sys.exit(main())