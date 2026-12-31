"""A small FTP server for the tests. Drops the connection now and then, and can lack a command, as PS5 payloads do."""
import os, socket, socketserver, threading
class Handler(socketserver.StreamRequestHandler):
    def say(self, t): self.wfile.write((t + "\r\n").encode())
    def real(self, p):
        p = p if p.startswith("/") else self.cwd.rstrip("/") + "/" + p
        return self.server.root + os.path.normpath(p), os.path.normpath(p)
    def handle(self):
        self.cwd = "/"; data = None; self.say("220 test")
        for raw in self.rfile:
            cmd, _, arg = raw.decode().strip().partition(" "); cmd = cmd.upper(); full, path = self.real(arg)
            if cmd in ("USER", "PASS", "TYPE", "OPTS"): self.say("230 ok")
            elif cmd == "PWD": self.say(f'257 "{self.cwd}"')
            elif cmd == "CWD":
                if os.path.isdir(full): self.cwd = path; self.say("250 ok")
                else: self.say("550 no")
            elif cmd == "MKD":
                try: os.mkdir(full); self.say(f'257 "{path}"')
                except OSError: self.say("550 no")
            elif cmd == "SIZE": self.say(f"213 {os.path.getsize(full)}" if os.path.isfile(full) else "550 no")
            elif cmd == "DELE": os.remove(full); self.say("250 ok")
            elif cmd == "SITE":
                mode, _, target = arg.split(" ", 1)[1].partition(" "); os.chmod(self.real(target)[0], int(mode, 8)); self.say("200 ok")
            elif cmd in ("PASV", "EPSV"):
                data = socket.socket(); data.bind(("127.0.0.1", 0)); data.listen(1); n = data.getsockname()[1]
                self.say(f"229 (|||{n}|)" if cmd == "EPSV" else f"227 (127,0,0,1,{n >> 8},{n & 255})")
            elif cmd == "RNFR": self.old = full; self.say("350 go" if os.path.exists(full) else "550 no")
            elif cmd == "RNTO":
                if self.server.refuse and self.server.refuse in full: self.say("550 busy")
                else: os.rename(self.old, full); self.say("250 ok")
            elif cmd in ("LIST", "RETR"):
                self.say("150 go"); c, _ = data.accept(); data.close()
                if cmd == "RETR": c.sendall(open(full, "rb").read())
                else:
                    for n in [".", ".."] + sorted(os.listdir(self.server.root + self.cwd)):
                        st = os.stat(self.server.root + self.cwd + "/" + n); d = os.path.isdir(self.server.root + self.cwd + "/" + n)
                        c.sendall(f"{'d' if d else '-'}rwxrwxrwx 1 0 0 {st.st_size} Dec 31 01:32 {n}\r\n".encode())
                c.close(); self.say("226 ok")
            elif cmd == "STOR" and full.endswith(".profile") and os.path.exists(full) and not os.stat(full).st_mode & 2:
                self.say("550 Permission denied")   # the app's own file, as on the PS5
            elif cmd == "STOR":
                self.say("150 go"); c, _ = data.accept(); data.close()
                with self.server.lock: self.server.stored += 1; drop = self.server.drop and self.server.stored % self.server.drop == 0
                with open(full, "wb") as h:
                    while b := c.recv(65536):
                        h.write(b)
                        if drop: break
                c.close()
                if drop: h = open(full, "wb"); h.close(); return
                self.say("226 ok")
            elif cmd == "QUIT": self.say("221 bye"); return
            else: self.say("502 no")
class Server(socketserver.ThreadingTCPServer):
    allow_reuse_address = True; daemon_threads = True
def start(root, drop=0):
    s = Server(("127.0.0.1", 0), Handler); s.root, s.drop, s.stored, s.refuse, s.lock = str(root), drop, 0, "", threading.Lock()
    threading.Thread(target=s.serve_forever, daemon=True).start(); return s
