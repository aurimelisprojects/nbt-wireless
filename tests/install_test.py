#!/usr/bin/env python3
"""install.py without a car: its commands run in a real shell, $P is a make-believe host program folder, PATH has only commands that the
NBT has.   install_test.py [dash|ksh]   The connection breaks at every step (before it, after it, and with half of a file copied).

The menu of the Windows zip (src/windows/menu.py) is tested here too; with RELEASE only when that zip has it, on Windows also its nbt-wireless.bat.
Once also the way a user does it: the program install.py, over SSH, to a small SSH server on this computer that accepts only what the NBT's
old one can do. QUICK=1: without the broken connections. RELEASE=<unpacked zip>: tests that one's install.py and files.
On Windows the shell is the dash that comes with Git, and file modes are not compared: Windows has none."""
import concurrent.futures, io, os, re, shutil, socket, stat, subprocess, sys, tempfile, threading, time
sys.dont_write_bytecode = True
WIN = os.name == "nt"; RELEASE = os.environ.get("RELEASE")
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE); sys.path.insert(0, os.path.abspath(RELEASE) if RELEASE else ROOT)
import install as D
SHELL = sys.argv[1] if len(sys.argv) > 1 else "dash"
GIT = os.path.join(os.path.dirname(os.path.dirname(shutil.which("git") or "")), "usr", "bin") if WIN else ""      # Git for Windows: sh, cat, tar, ...
SH = shutil.which(SHELL, path=GIT or None) or sys.exit("missing: " + SHELL); T = os.path.realpath(tempfile.mkdtemp(prefix="nbtw-install.")).replace("\\", "/"); BAD = 0; CMDS = set()
def read(p):
    with open(p, encoding="utf-8") as f: return f.read()
VER = read(os.path.join(RELEASE or ROOT, "src/controller/VERSION")).strip()


def write(p, data, mode=0o644):
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p, "wb") as f: f.write(data if isinstance(data, bytes) else data.encode())
    os.chmod(p, mode)
# our own files: the real scripts, small stand-ins for the built programs, so the test needs no build; or all of a release
D.ROOT = T + "/repo"
if RELEASE: shutil.copytree(RELEASE, D.ROOT)
else:
    shutil.copytree(os.path.join(ROOT, "src/controller"), os.path.join(D.ROOT, "src/controller"))
    for x in ("install.py", "nbt_ssh.py"): shutil.copy(os.path.join(ROOT, x), D.ROOT)
for src, _, _ in D.FILES + D.LFILES:
    if not RELEASE and src.startswith("build/"): write(os.path.join(D.ROOT, src), b"\x7fELF " + src.encode() * 50)
# the host program's folder as it is in a car, with made-up contents; slot b is in use
SRC = T + "/orig/NbtAndroidAutoRT"; big = bytes(range(256)) * 60
BOOT = "#!/bin/sh\nP=%s\nif test -e $P/trace-cluster -a -f $P/cluster-trace.sh; then\n  sh $P/cluster-trace.sh 3600 </dev/null >/dev/null 2>&1 &\nfi\n" % D.P
for s, v in (("a", "2026.12.12.36-57b2bb5b"), ("b", "2026.12.14.48-be19f03d")):
    for name, data, mode in (("version", v + "\n", 0o644), ("boot.sh", BOOT, 0o755), ("nbt_carplay", big, 0o755), ("assets/icon.png", big[:900], 0o644), ("empty", "", 0o644)): write("%s/slot-%s/%s" % (SRC, s, name), data, mode)
    os.symlink("nbt_carplay", "%s/slot-%s/link" % (SRC, s))
for name, data, mode in (("slot", "b\n", 0o644), ("bt-own-addr", "66:77:88:99:AA:BB\n", 0o666), ("bt-user", "00:11:22:33:44:55 x\n", 0o666), ("vid.dpi", "160\n", 0o644), ("open-on-connect", "always\n", 0o644),
                         ("session-logs", "", 0o644), ("carplay/identity", big[:64], 0o600), ("logs/native.log", "x\n", 0o666), ("freeze-1212-153551/153551/state.txt", "x\n", 0o666)): write("%s/%s" % (SRC, name), data, mode)
os.makedirs(SRC + "/logs.prev"); os.makedirs(SRC + "/empty-folder")
BIN = T + "/bin"; os.makedirs(BIN)
for c in () if WIN else "cat ls rm mv cp mkdir chmod tar date grep tail sleep".split(): os.symlink(shutil.which(c), os.path.join(BIN, c))


def X(name, body): write(os.path.join(BIN, name), "#!/bin/bash\n" + body, 0o755)
X("uname", "echo 'QNX hu-intel 6.5.0 2013/07/12-16:53:36EDT x86pc x86'\n")
X("pidin", "[ \"$1\" = info ] && { echo 'CPU:X86 FreeMem:443Mb/1024Mb'; exit; }\necho '1 procnto'; [ -f $NBT/runs ] && echo \"77 sh $NBT$PP/nbt-wireless/wireless.sh run\"; exit 0\n")
X("df", "echo \"/dev/${DISK:-sda0t178} 507888 50396 ${FREE:-457492} 10% /fs/sda1/\"\n")


class Broken(OSError): pass
ENV = {"PATH": BIN + os.pathsep + GIT, "SYSTEMROOT": os.environ["SYSTEMROOT"]} if WIN else {"PATH": BIN}
def shell(c):
    """a command as a file on Windows: there the arguments of a program are one string, which every program takes apart in its own way"""
    if not WIN: return [SH, "-c", c]
    f, p = tempfile.mkstemp(dir=T, suffix=".sh"); os.write(f, c.encode()); os.close(f); return [SH, p.replace("\\", "/")]
def mode(p): return 0 if WIN else stat.S_IMODE(os.lstat(p).st_mode)


class Fake:
    """breaks: the number of the command, and how (before, after, half)"""
    def __init__(self, breaks=None, how="before", env=None):
        self.k, self.breaks, self.how, self.env = 0, breaks, how, env or {}
        self.r = tempfile.mkdtemp(dir=T).replace("\\", "/"); os.makedirs(self.r + os.path.dirname(D.P)); shutil.copytree(SRC, self.r + D.P, symlinks=True); os.makedirs(self.r + "/fs/ram3/nbt-wl")
        write(self.r + "/fs/ram3/nbt-aa-state", "state=waiting_for_phone\n"); write(self.r + "/usr/sbin/usb", "#!/bin/sh\necho 'Vendor : 0x2357'; echo 'Product : 0x011e'\n", 0o755)
        self.before = self.all()
    def f(self, p): return self.r + p
    def raw(self, cmd, data=None, timeout=0):
        CMDS.add(cmd); self.k += 1; b = self.breaks == self.k
        if b and self.how == "before": raise Broken("connection")
        if b and self.how == "half" and data: data = data[:len(data) // 2]
        m = re.search(r"sh \S*wireless\.sh (start|stop|status)", cmd)
        if m and os.path.exists(self.r + D.H + "/wireless.sh"):      # the controller itself is tested by controller.sh
            v = self.r + "/runs"
            if m[1] == "start": write(v, ""); write(self.r + "/fs/ram3/nbt-wl/log", "iPhone connected\n")
            if m[1] == "stop" and os.path.exists(v): os.remove(v)
            out = b"good\nCODE=0\n"
        else:
            c = cmd.replace("/var/opt", self.r + "/var/opt").replace("/fs/ram3", self.r + "/fs/ram3").replace("/usr/sbin/usb", self.r + "/usr/sbin/usb")
            if "/btlink - w" in c: c = "echo 'iphone=00:11:22:33:44:55 android=00:AA:AA:AA:AA:AA'; echo CODE=0"
            out = subprocess.run(shell(c), input=data if data is not None else b"", stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, env=dict(ENV, NBT=self.r, PP=D.P, HOME=self.r, **self.env)).stdout
        if b: raise Broken("connection")
        return out
    def all(self):
        """every file that is not ours: contents and mode"""
        d = {}
        for a, b, c in os.walk(self.r + D.P):
            if a == self.r + D.P: b[:] = [x for x in b if not x.startswith(("nbt-wireless", "langas"))]; c = [x for x in c if x not in D.OURS]
            for x in b + c:
                p = os.path.join(a, x); s = os.lstat(p)
                if stat.S_ISREG(s.st_mode):
                    with open(p, "rb") as f: h = D.sha(f.read())
                else: h = os.readlink(p) if stat.S_ISLNK(s.st_mode) else ""
                d[os.path.relpath(p, self.r).replace(os.sep, "/")] = (mode(p), h)
        return d
    def without_label(self):
        """like all(), but our mark in the version text is allowed (and its unfinished .n file)"""
        d = {k: v for k, v in self.all().items() if not k.endswith("/version.n")}
        for k in d:
            if k.endswith("/version"): d[k] = (d[k][0], D.sha(D.plain(read(os.path.join(self.r, k))).encode()))
        return d
    def ours(self): return sorted(x for x in os.listdir(self.r + D.P) if x.startswith(("nbt-wireless", "langas")) or x in D.OURS)


OUT = []; INSTALLED = ["cluster-trace.sh", "langas", "nbt-wireless"]
def inst(n, **k): return D.Installer(n, k.pop("yes", True), out=lambda s="": OUT.append(str(s)), flush=0, backups=n.r + "/backups", logs=n.r + "/logs", **k)   # --yes, unless yes=False
def OK(txt, g):
    """a text that begins with ~ is only shown when it is bad"""
    global BAD
    if not g: BAD += 1
    if not g or not txt.startswith("~"): print("  %s %s" % ("ok  " if g else "BAD ", txt.lstrip("~")), flush=True)
def problem(f):
    try: f(); return None
    except (D.Problem, OSError) as e: return str(e) or "problem"


print("== the whole way (%s)" % os.path.basename(SH)); n = Fake(); d = inst(n)
OK("check: can be installed, writes nothing", d.check() is True and n.ours() == [] and n.all() == n.before)
d.install(); OK("installed, automatic start off", n.ours() == INSTALLED and d.intact() == VER)
H = n.f(D.H); m = lambda p: stat.S_IMODE(os.stat(p).st_mode); OLDFILES = ("last-phone", "known-phones")
if not WIN: OK("modes: conf 600, folder and state 700, programs 700", [m(H + x) for x in ("/conf", "", "/state", "/nbtwifi", "/wireless.sh", "/shim/libusbdi.so.2")] == [0o600, 0o700, 0o700, 0o700, 0o700, 0o755] and m(n.f(D.RUN)) == 0o700)
LA = n.f(D.LA); OK("the animation: langas/ with its program, both pictures and the version, nothing else", sorted(os.listdir(LA)) == ["langas", "langas-en.bin", "langas-lt.bin", "sha256", "version"] and read(LA + "/version").strip() == VER and (WIN or [m(LA), m(LA + "/langas"), m(LA + "/langas-lt.bin")] == [0o755, 0o700, 0o644]))
conf = lambda: dict(l.split("=", 1) for l in read(H + "/conf").splitlines()); PW = conf()["PASS"].strip("'"); NAME = conf()["SSID"].strip("'")
c = subprocess.run(shell('. %s/conf; echo "$SSID|$CHANNEL|$STATE|${#PHONE}|${#CAR}|$PASS"' % H), capture_output=True, text=True).stdout.strip(); OK("a shell can read conf", re.fullmatch("nbt-wireless-[0-9A-F]{4}", NAME) and c == "%s|36|%s/state|17|17|%s" % (NAME, D.H, PW))
n2 = Fake(); inst(n2).install(); p2 = re.search(r"^PASS='?([^'\n]+)", read(n2.f(D.H + "/conf")), re.M)[1]; OK("the Wi-Fi password is long and another one in every car", len(PW) >= 20 and len(p2) >= 20 and PW != p2)
V = {s: read(n.f(D.P + "/slot-%s/version" % s)) for s in "ab"}; OK("\"About\": " + V["b"].strip(), re.match(r"2026\.\d+\.\d+\.\d+-%s-be19" % re.escape(D.mark(VER)), V["b"]) and D.without_w(V["b"]) == D.without_w(V["b"].replace(D.mark(VER), "W12.31.7")) == "2026.12.14.48-be19f03d\n" and "-W" not in V["a"] and (WIN or m(n.f(D.P + "/slot-b/version")) == 0o644))
pv = n.f(D.P + "/slot-b/version")
for before in ("2026.12.14.48-be19f03d+nbt-wireless\n", "2026.12.14.48-W1231-be19f03d+nbt-wireless\n"):      # write(): bytes, Windows would make \r\n of a text
    write(pv, before); d.label(VER); a = read(pv); OK("\"About\" with our plugin's package: our version in place of +nbt-wireless (%s)" % a.strip(), a == "2026.12.14.48-be19f03d" + D.our_end("2026.12.14.48-be19f03d", VER) + "\n" and "+nbt-wireless" not in a and len("Slot A: " + a.strip() + " (in use)") <= 52)
    write(pv, a); d.label(VER); OK("labelled again: the same", read(pv) == a); d.label(); OK("without the label: +nbt-wireless again", read(pv) == "2026.12.14.48-be19f03d+nbt-wireless\n")
OK("our version in \"About\" for every kind of version", all(D.plain(D.with_version("2026.12.14.48-be19f03d+nbt-wireless\n", v)) == "2026.12.14.48-be19f03d+nbt-wireless\n" and "+nbt-wireless" not in D.with_version("2026.12.14.48-be19f03d+nbt-wireless\n", v) for v in ("v2026.12.20.2", "v2026.12.21", "v2026.12.20-rc2", "v2026.12.31.12", "v2026.12.31-rc23")))
write(pv, V["b"]); d.label(VER); OK("mark short enough for \"About\": " + D.mark(VER), len("Slot A: " + V["b"].strip() + "+CLEAN (in use)") <= 52 and read(pv) == V["b"])
d.start(); OK("does not overwrite a running one", "first stop" in (problem(d.install) or "")); d.enable(); OK("switched on", os.path.exists(n.f(D.AUTO)) and read(H + "/starts") == "0\n"); d.status(); d.logs()
write(H + "/state/key", "pairing"); write(H + "/logs/session-1.txt", "events " + PW); write(H + "/gave-up", "x")
for x in OLDFILES: write(H + "/" + x, "00:22:22:22:22:22\n")
d.stop(); z = conf(); OK("conf: other phones may connect, no Android address", z.get("ANYPHONE") == "1" and "ANDROID" not in z)
d.android = "00:AA:AA:AA:AA:AA"; d.install(); z = conf(); d.android = None; d.anyphone = False; d.install(); y = conf(); OK("the Android address is written and stays when updating; --own-only: no ANYPHONE", z.get("ANDROID") == y.get("ANDROID") == "00:AA:AA:AA:AA:AA" and z.get("ANYPHONE") == "1" and "ANYPHONE" not in y)
d.android = "no"; d.anyphone = True; d.install(); z = conf(); d.android = None; d.install(); y = conf(); OK("--no-android: ANDROID=no, ANYPHONE stays; the next installation has Android again", z.get("ANDROID") == "no" and z.get("ANYPHONE") == "1" and "ANDROID" not in y)
OK("the Wi-Fi name and password stay when updating", conf()["PASS"].strip("'") == PW and conf()["SSID"].strip("'") == NAME)
write(H + "/conf", read(H + "/conf").replace(NAME, "nbt-wireless")); d.install(); z = conf(); OK("an old name without the 4 characters gets them, the password stays", re.fullmatch("nbt-wireless-[0-9A-F]{4}", z["SSID"].strip("'")) and z["PASS"].strip("'") == PW)
OK("remembered phones stay when updating", all(read(H + "/" + x) == "00:22:22:22:22:22\n" for x in OLDFILES))
OK("updated: pairing stays, automatic start off, nothing old left", read(H + "/state/key") == "pairing" and n.ours() == INSTALLED and os.path.exists(H + "/logs/session-1.txt"))
d.start(); d.enable(); d.disable(); OK("switched off and stopped", not os.path.exists(n.f(D.AUTO)) and not os.path.exists(n.r + "/runs"))
write(LA + "/isjungta", ""); write(LA + "/startai", "2\n"); d.install(); OK("an update: the animation switched off stays off, its restart guard starts again", os.path.exists(LA + "/isjungta") and not os.path.exists(LA + "/startai") and read(LA + "/version").strip() == VER)
d.status(); OK("status shows the animation", any(x.startswith("Animation: %s, switched off" % VER) for x in OUT[-12:])); os.remove(LA + "/isjungta")
write(LA + "/langas", "damaged"); d.status(); OK("status: a damaged animation program", any("DAMAGED: langas/langas" in x for x in OUT[-12:])); d.install()
d.enable(); r = d.uninstall(); OK("uninstalled: everything byte for byte as before (%d files)" % len(n.before), r is True and n.ours() == [] and n.all() == n.before)
l = [read(os.path.join(a, x)) for a, _, c in os.walk(n.r + "/logs") for x in c if x.endswith("session-1.txt")]; OK("logs were copied before, without the password", l and all(x == "events ***" for x in l))
e = problem(inst(Fake()).logs); OK("logs without an installation: no error", e is None)

print("== an animation installed earlier by hand")
n = Fake()
for x, t in (("langas", "old program"), ("langas.bin", "old pictures"), ("versija", "v48\n"), ("isjungta", "")): write(n.f(D.LA + "/" + x), t)
write(n.f(D.P + "/langas.naujas/langas"), "broken off"); a = n.all(); d = inst(n); d.install()
OK("replaced by ours, switched off stays off, the broken off copy is gone", sorted(os.listdir(n.f(D.LA))) == ["isjungta", "langas", "langas-en.bin", "langas-lt.bin", "sha256", "version"] and n.ours() == INSTALLED and n.without_label() == a)
OK("uninstall removes it with the rest", d.uninstall() is True and n.ours() == [] and n.all() == a)
n = Fake(); write(n.f(D.LA + "/langas"), "by hand"); d = inst(n); d.backup(); d.install(); d.backups = n.r + "/old-backups"; os.makedirs(d.backups)
os.rename(sorted(os.path.join(n.r, "backups", x) for x in os.listdir(n.r + "/backups"))[0], d.backups + "/2026-12-20-000000-00")   # made before by an older install.py, langas/ in it
import json; j = d.backups + "/2026-12-20-000000-00/sha256.json"; z = json.load(open(j)); z["langas/langas"] = "x"; json.dump(z, open(j, "w"))
OK("uninstall after an older backup that holds langas/: still \"as before\"", d.uninstall() is True and n.ours() == [])

print("== when it refuses to install")
def refuses(txt, prepare, env=None, word=""):
    n = Fake(env=env); prepare(n); a = n.all(); b = n.ours(); e = problem(inst(n).install); OK(txt, e and n.all() == a and n.ours() == b and word in e + " ".join(OUT[-30:]))
w = lambda n, p, t: write(n.f(D.P + "/" + p), t)
refuses("somebody else's cluster-trace.sh", lambda n: (w(n, "cluster-trace.sh", "#!/bin/sh\necho other\n"), w(n, "trace-cluster", "")), word="somebody else's")
refuses("somebody else's trace-cluster", lambda n: w(n, "trace-cluster", ""), word="somebody else's")
refuses("not enough space", lambda n: None, {"FREE": "9000"}, "free space")
refuses("not enough space for the animation (60 MB)", lambda n: None, {"FREE": "61440"}, "free space")
refuses("the folder is in RAM, not on the disk", lambda n: None, {"DISK": "blk/ram-0"}, "RAM")
refuses("the host program is switched off (disabled)", lambda n: w(n, "disabled", ""))
refuses("no address of the car", lambda n: os.remove(n.f(D.P + "/bt-own-addr")), word="Maintain Bluetooth")
refuses("a boot.sh that cannot start us", lambda n: [w(n, "slot-%s/boot.sh" % s, "#!/bin/sh\n") for s in "ab"])
def nophone(n): os.remove(n.f(D.P + "/bt-user"))
n = Fake(); nophone(n); d = inst(n); d.anyphone = False; e = problem(d.install); OK("--own-only, but no phone is known", e and n.ours() == [] and "there is a phone that may connect" in e + " ".join(OUT[-30:]))
n = Fake(env=None); nophone(n); a = n.all(); d = inst(n); d.install(); z = dict(l.split("=", 1) for l in read(n.f(D.H + "/conf")).splitlines())
OK("but only an Android phone, never an iPhone: installed, and nothing of it left after uninstalling", z["PHONE"] == D.NONE and z["ANYPHONE"] == "1" and d.uninstall() is True and n.all() == a)
n = Fake(); nophone(n); d = inst(n); d.anyphone = False; d.android = "00:AA:AA:AA:AA:AA"; d.install(); z = dict(l.split("=", 1) for l in read(n.f(D.H + "/conf")).splitlines()); OK("--own-only with one Android phone and no iPhone", z["PHONE"] == D.NONE and z["ANDROID"] == "00:AA:AA:AA:AA:AA" and "ANYPHONE" not in z)
# the typed yes, in this process: tty=lambda: True stands for a terminal (the tests have none, on Windows neither), ask for the person who answers
def answered(*a):
    """install, answered with these in turn (an exception is raised instead): its problem, the make-believe NBT, and every question asked,
    with whether it came after the check and the risks"""
    n = Fake(); q = []; A = list(a); i = len(OUT)
    def ask(t):
        q.append((t, any("IT CAN BE INSTALLED" in x for x in OUT[i:]) and OUT[-1] == "\n" + D.RISK)); x = A.pop(0)
        if isinstance(x, BaseException): raise x
        return x
    e = problem(inst(n, yes=False, ask=ask, tty=lambda: True).install); return e, n, q
e, n, q = answered("no"); OK("without yes: asked once, after the check and the risks; nothing written, no backup", "cancelled" in e and q == [("Type yes to go on: ", True)] and n.ours() == [] and n.all() == n.before and not os.path.exists(n.r + "/backups"))
r = [answered(x) for x in ("", "y", "yes please", EOFError(), KeyboardInterrupt())]; OK("an empty answer, y, other words, end of input, Ctrl-C: cancelled, nothing written", all(e and "cancelled" in e and n.ours() == [] and n.all() == n.before for e, n, _ in r))
e, n, q = answered("  Yes \n"); OK("yes with capitals and spaces: installed", e is None and n.ours() == INSTALLED and len(q) == 1)
n = Fake(); e = problem(inst(n, yes=False, ask=lambda t: "yes", tty=lambda: False).install); OK("no terminal and no --yes: refused after showing the risks, not asked, nothing written", "in a terminal, or add --yes" in (e or "") and OUT[-1] == "\n" + D.RISK and n.ours() == [] and n.all() == n.before and not os.path.exists(n.r + "/backups"))
n = Fake(); d = inst(n); d.install(); p = n.f(D.H + "/nbtwifi"); write(p, "damaged"); OK("a damaged file: neither enabled nor started", all("damaged" in (problem(f) or "") for f in (d.enable, d.start)) and not os.path.exists(n.f(D.AUTO)))

print("== install.py over SSH, as a user runs it")
import paramiko
class Server(paramiko.ServerInterface):
    def __init__(self): self.commands = {}
    def get_allowed_auths(self, user): return "password"
    def check_auth_password(self, user, password): return paramiko.AUTH_SUCCESSFUL if (user, password) == ("root", "made up") else paramiko.AUTH_FAILED
    def check_channel_request(self, kind, number): return paramiko.OPEN_SUCCEEDED if kind == "session" else paramiko.OPEN_FAILED_ADMINISTRATIVELY_PROHIBITED
    def check_channel_exec_request(self, channel, command): threading.Thread(target=self.run, args=(channel, command.decode()), daemon=True).start(); return True
    def run(self, channel, command):
        data = b""
        while (b := channel.recv(65536)): data += b
        channel.sendall(self.nbt.raw(command, data)); channel.send_exit_status(0); channel.close()
def ssh(n, key=paramiko.RSAKey.generate(2048)):
    """an SSH server for the make-believe NBT n; its port"""
    l = socket.create_server(("127.0.0.1", 0))
    def serve():
        while True:
            c, _ = l.accept(); t = paramiko.Transport(c, disabled_algorithms={"keys": ["rsa-sha2-256", "rsa-sha2-512"]}); t.add_server_key(key); s = Server(); s.nbt = n; t.start_server(server=s)
    threading.Thread(target=serve, daemon=True).start(); return l.getsockname()[1]
def user(*a, password="made up", answer=""):
    r = subprocess.run([sys.executable, os.path.join(D.ROOT, "install.py"), *a, "--host", "127.0.0.1", "--port", str(port)], input=answer.encode(), capture_output=True, env=dict(os.environ, NBT_PASSWORD=password))
    OUT.append((r.stdout + r.stderr).decode("utf-8", "replace").replace("\r\n", "\n")); return r.returncode, OUT[-1]      # Windows: \r\n
n = Fake(); port = ssh(n)
k, t = user("check", password="wrong"); OK("a wrong password: says so, writes nothing", k == 1 and "refused the password" in t and n.all() == n.before)
k, t = user("check"); OK("check", k == 0 and "IT CAN BE INSTALLED" in t and n.ours() == [])
k, t = user("install", answer="yes\n"); OK("install without --yes, its input not a terminal: shows the risks, refuses, writes nothing", k == 1 and D.RISK in t and "in a terminal, or add --yes" in t and "Type yes" not in t and n.ours() == [] and n.all() == n.before)
k, t = user("install", "--yes"); OK("install --yes: shows the risks, does not ask, installs", k == 0 and D.RISK in t and "Type yes" not in t and "INSTALLED " + VER in t and n.ours() == INSTALLED and problem(inst(n).intact) is None)
same = all(D.sha(D.local(src)) == D.sha(open(n.f(D.H + "/" + name), "rb").read()) for src, name, _ in D.FILES) and all(D.sha(D.local(src)) == D.sha(open(n.f(D.LA + "/" + name), "rb").read()) for src, name, _ in D.LFILES); OK("every file arrived byte for byte, scripts without Windows line ends", same and b"\r" not in open(n.f(D.H + "/wireless.sh"), "rb").read())
r = [user(x, "--yes") for x in ("start", "enable", "status", "logs", "stop")]; OK("start, enable, status, logs, stop", all(k == 0 for k, _ in r) and "Automatic start: on" in r[2][1] and "Android phone 00:" in r[2][1])
k, t = user("uninstall", "--yes"); OK("uninstall: everything byte for byte as before", k == 0 and "All files agree with the backup" in t and n.ours() == [] and n.all() == n.before)

MENU = os.path.join(RELEASE or os.path.join(ROOT, "src/windows"), "menu.py")
if os.path.exists(MENU):
    print("== the menu of the Windows zip")
    sys.path.insert(0, os.path.dirname(MENU)); import menu
    class Typed(io.StringIO):                                            # what somebody types, in a terminal
        def isatty(self): return True
    def menus(typed, passwords=(), options=None, prepare=None):
        """the menu with these lines typed and these passwords given: all it printed, how many passwords it asked for, the menu"""
        A = list(passwords); q = []; keep = sys.stdin, sys.stdout, sys.argv, D.Installer.settle; os.environ.pop("NBT_PASSWORD", None)
        def password(t):
            q.append(t); x = A.pop(0)
            if isinstance(x, BaseException): raise x
            return x
        m = menu.Menu(["--host", "127.0.0.1", "--port", str(port)] if options is None else options, password)
        if prepare: prepare(m)
        sys.stdin, sys.stdout = Typed("\n".join(typed) + "\n"), io.TextIOWrapper(io.BytesIO(), "utf-8"); D.Installer.settle = lambda self: None
        try: code = m.run(); sys.stdout.flush(); t = sys.stdout.buffer.getvalue().decode().replace("\r\n", "\n")
        finally: sys.stdin, sys.stdout, sys.argv, D.Installer.settle = keep; os.environ.pop("NBT_PASSWORD", None)
        OUT.append(t); return (t if code == 0 else "code %s" % code), len(q), m
    def holding(): return {os.path.join(a, x) for a, _, c in os.walk(D.ROOT) for x in c if b"made up" in open(os.path.join(a, x), "rb").read()}
    held = holding()                                                     # a comment in paramiko has these words too
    n = Fake(); port = ssh(n)
    t, k, m = menus(["1", "", "0"], ["wrong", "made up"]); OK("a wrong password is asked for again; Check; the menu then points at Install", k == 2 and "refused the password" in t and "IT CAN BE INSTALLED" in t and m.next == "install" and "-> 2  Install" in t and n.ours() == [])
    t, k, m = menus(["1", "", "0"], [""]); OK("no password: back to the menu, nothing done", k == 1 and "nothing was done" in t and "NBT system" not in t and m.next == "check")
    t, k, m = menus(["2", "no", "", "2", "yes", "", "3", "", "4", "yes", "", "5", "", "0"], ["made up"])
    OK("Install (no, then yes), Start, Enable, Status: the password asked for once", k == 1 and "cancelled, nothing was changed" in t and "INSTALLED " + VER in t and "Automatic start: on" in t and n.ours() == sorted(INSTALLED + ["trace-cluster"]) and D.RISK in t and "WITHOUT IT, NOTHING COMES" in t)
    t, k, m = menus(["6", "", "7", "", "8", "", "9", "yes", "", "0"], ["made up"]); OK("Logs, Stop, Disable, Uninstall: everything byte for byte as before", "REMOVED" in t and "All files agree with the backup" in t and n.ours() == [] and n.all() == n.before)
    t, k, m = menus(["12", "", "status", "", "exit"], ["made up"]); OK("another number is refused, a command's name works", "Only the numbers 0 to 9" in t and "Installed: no" in t)
    s = socket.create_server(("127.0.0.1", 0)); free = s.getsockname()[1]; s.close()
    t, k, m = menus(["1", "", "1", "", "0"], ["made up"], ["--host", "127.0.0.1", "--port", str(free)]); OK("no connection: says so, does not ask for the password again", k == 1 and t.count("no connection to the NBT") == 2 and "Wait a minute" in t)
    t, k, m = menus(["1", "", "0"], [KeyboardInterrupt()]); OK("Ctrl-C at the password: back to the menu", "Stopped by you" in t and m.next == "check")
    def cut(m, how, real=D.Installer.put):
        """the third file that is copied: Ctrl-C, or an error of the SSH library"""
        c = []
        def put(self, *a):
            c.append(1)
            if len(c) == 3: raise how
            return real(self, *a)
        D.Installer.put = put
    real = D.Installer.put
    for how in (KeyboardInterrupt(), paramiko.SSHException("broken")):
        t, k, m = menus(["2", "yes", "", "0"], ["made up"], prepare=lambda m: cut(m, how)); D.Installer.put = real; OK("~stopped in the middle of Install, no traceback: %r" % how, ("Choose the same again" in t or "broken" in t) and n.without_label() == n.before and "nbt-wireless" not in n.ours())
        t, k, m = menus(["2", "yes", "", "9", "yes", "", "0"], ["made up"]); OK("stopped in the middle of Install (%s), then again: installed, and removed without a trace" % how.__class__.__name__, "INSTALLED " + VER in t and "All files agree" in t and n.ours() == [] and n.all() == n.before)
    OK("the password is in no file and in nothing that was shown", not any("made up" in x for x in OUT) and holding() == held)
    if WIN and RELEASE:                                                  # nbt-wireless.bat, without anything of this computer
        base = T + "/ąčęė įšųū (1) & ž"; shutil.copytree(RELEASE, base); clean = {k: os.environ[k] for k in ("SYSTEMROOT", "COMSPEC", "TEMP", "TMP", "PATHEXT") if k in os.environ}
        clean.update(PATH=os.path.join(os.environ["SYSTEMROOT"], "System32"), PYTHONHOME="C:\\none", PYTHONPATH="C:\\none", NBT_PASSWORD="made up")
        def bat(*a, typed=""): r = subprocess.run([base.replace("/", "\\") + "\\nbt-wireless.bat", *a], input=typed.encode(), capture_output=True, env=clean, cwd=os.environ["SYSTEMROOT"]); return r.returncode, (r.stdout + r.stderr).decode("utf-8", "replace")
        where = ("--host", "127.0.0.1", "--port", str(port))
        k, t = bat("check", *where); OK("nbt-wireless.bat check, in a folder with spaces, &, ( ) and Lithuanian letters, PATH without Python", k == 0 and "IT CAN BE INSTALLED" in t)
        k, t = bat(*where, typed="5\n\n0\n"); OK("nbt-wireless.bat: the menu, Status, Exit", k == 0 and "Installed: no" in t and "-> 1  Check" in t)
        r = subprocess.run([base + "/python/python.exe", "-c", "import sys, paramiko, cryptography, install; print(chr(10).join([sys.executable, *sys.path, paramiko.__file__, cryptography.__file__, install.__file__]))"], capture_output=True, env=dict(clean, PYTHONIOENCODING="utf-8"))
        OK("its Python takes modules only from the folder of the zip", r.returncode == 0 and r.stdout.count(b"\n") >= 8 and all(os.path.basename(T).encode() in x for x in r.stdout.strip().split(b"\n")))
        os.remove(base + "/python/python.exe"); k, t = bat(); OK("not unpacked: it says so", k == 1 and "Unpack the whole zip first" in t)

if not os.environ.get("QUICK"): print("== the connection breaks at every step")
def breaks(txt, prepare, action):
    n = Fake(); prepare(n); n.k = 0; getattr(inst(n), action)(); total = n.k; before = BAD
    def one(how, i):
        n = Fake(); prepare(n); n.k, n.breaks, n.how = 0, i, how; e = problem(getattr(inst(n), action)); w = "~%s %s %d/%d: " % (txt, how, i, total); noticed = bool(e)
        OK(w + "files of others changed", n.without_label() == n.before); n.breaks = None; d = inst(n)
        h = os.path.isdir(n.f(D.H)); OK(w + "half a folder in use", not h or problem(d.intact) is None or action == "uninstall")
        if action == "install": OK(w + "automatic start left on", not os.path.exists(n.f(D.AUTO)) or (h and problem(d.intact) is None))
        if action == "uninstall" and e is not None: OK(w + "automatic start on with an unfinished removal", not os.path.exists(n.f(D.AUTO)) or problem(d.intact) is None)
        if os.path.exists(n.r + "/runs"): os.remove(n.r + "/runs")
        e = problem(getattr(d, action)); OK(w + "failed when repeated: %s" % e, e is None)
        if action == "install": OK(w + "wrong state after repeating %s" % n.ours(), n.ours() == INSTALLED and d.intact() == VER and (txt != "update" or read(n.f(D.H + "/state/key")) == "pairing" and read(n.f(D.H + "/known-phones")) == "x\n"))
        e = problem(d.uninstall); OK(w + "not as before after uninstalling: %s" % e, e is None and n.ours() == [] and n.all() == n.before); shutil.rmtree(n.r); return noticed
    with concurrent.futures.ThreadPoolExecutor(int(os.environ.get("JOBS", 8))) as ex: g = sum(ex.map(lambda a: one(*a), [(k, i) for k in ("before", "after", "half") for i in range(1, total + 1)]))
    OK("%s: %d steps x 3 ways, noticed %d times" % (txt, total, g), BAD == before and g >= 2 * total)
def installed(n): d = inst(n); d.install(); write(n.f(D.H + "/state/key"), "pairing"); write(n.f(D.H + "/known-phones"), "x\n"); d.start(); d.enable(); d.stop()
if not os.environ.get("QUICK"): breaks("first installation", lambda n: None, "install"); breaks("update", installed, "install"); breaks("removal", installed, "uninstall")

print("== the launcher and the commands")
n = Fake(); inst(n).install(); write(n.f(D.H + "/wireless.sh"), 'echo "$1" >> %s/called\n' % n.r); subprocess.run([SH, n.f(D.RUN), "3600"], env=ENV if WIN else None); OK("cluster-trace.sh, run the way boot.sh does it, calls wireless.sh auto", read(n.r + "/called") == "auto\n")
on = lambda: os.path.exists(n.f(D.H + "/touchpad/on"))
OK("the touch pad is off in a new installation", not on()); d = inst(n); d.touch = True; d.install(); OK("install --touchpad: on", on())
inst(n).install(); OK("an update without --touchpad keeps it on", on())
if not WIN:   # the launcher starts the touch pad only when it is on
    write(n.f(D.H + "/touchpad/touchpad"), "#!/bin/sh\necho started >> %s/tp\n" % n.r, 0o700); write(n.f(D.H + "/wireless.sh"), ":\n")
    subprocess.run([SH, n.f(D.RUN), "3600"]); time.sleep(.5); OK("the launcher starts the touch pad when it is on", os.path.exists(n.r + "/tp"))
if not WIN:   # the animation: the launcher and start run it with its folder, not when it is switched off
    write(n.f(D.LA + "/langas"), "#!/bin/sh\necho $1 >> %s/la\n" % n.r, 0o700)
    subprocess.run([SH, n.f(D.RUN), "3600"]); time.sleep(.5); OK("the launcher starts the animation in langas/", read(n.r + "/la") == n.f(D.LA) + "\n")
    inst(n).langas(); time.sleep(.5); OK("start starts it too", read(n.r + "/la").count("\n") == 2)
    write(n.f(D.LOFF), ""); subprocess.run([SH, n.f(D.RUN), "3600"]); inst(n).langas(); time.sleep(.5); OK("... neither with langas/isjungta", read(n.r + "/la").count("\n") == 2)
    os.remove(n.f(D.LOFF))
d = inst(n); d.touch = False; d.install(); OK("install --no-touchpad: off again", not on())
if not WIN:
    write(n.f(D.H + "/touchpad/touchpad"), "#!/bin/sh\necho started >> %s/tp2\n" % n.r, 0o700); write(n.f(D.H + "/wireless.sh"), ":\n")
    subprocess.run([SH, n.f(D.RUN), "3600"]); time.sleep(.5); OK("... and not when it is off", not os.path.exists(n.r + "/tp2"))
shutil.rmtree(n.f(D.H)); shutil.rmtree(n.f(D.LA)); OK("without the folders the launcher ends quietly", subprocess.run([SH, n.f(D.RUN), "3600"], capture_output=True, env=ENV if WIN else None).returncode == 0)
p = os.path.join(T, "commands.sh"); write(p, "\n".join(sorted(CMDS))); r = subprocess.run([sys.executable, os.path.join(HERE, "commands.py"), p], capture_output=True, text=True); OK("all %d commands of the installer are in the NBT: %s" % (len(CMDS), r.stdout.strip().split("\n")[-1]), r.returncode == 0)
if r.returncode: print(r.stdout)
ALL = "\n".join(OUT); OK("the password and whole addresses are never shown", PW not in ALL and p2 not in ALL and not re.search(r"(?:[0-9A-Fa-f]{2}:){5}", ALL))
shutil.rmtree(T, ignore_errors=True); print("INSTALLER GOOD" if not BAD else "INSTALLER: %d ERRORS" % BAD); sys.exit(1 if BAD else 0)
