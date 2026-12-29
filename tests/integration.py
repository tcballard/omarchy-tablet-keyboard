"""Linux desktop regression run. Starts its own headless Sway and a disposable HOME."""
import os, pathlib, socket, ssl, subprocess as sp, tempfile, time, signal, select

root = pathlib.Path(__file__).resolve().parents[1]
binaries = root / os.environ.get("KEYBOARD_TEST_DIR", "libexec/" + os.uname().machine)
with tempfile.TemporaryDirectory(prefix="keyboard-") as tmp:
    home = pathlib.Path(tmp)
    theme = home/".local/state/omarchy/current/theme/colors.toml"
    theme.parent.mkdir(parents=True)
    theme.symlink_to(home/"palette")
    cfg = home/"sway.conf"
    cfg.write_text("seat seat0 fallback true\nxwayland disable\noutput HEADLESS-1 mode 1024x768\n")
    env = dict(os.environ, HOME=tmp, XDG_RUNTIME_DIR=tmp, LAB_OUT=tmp, LAB_THEME="1",
               TEST_LOCK=str(home/"locked"), WLR_BACKENDS="headless", WLR_RENDERER="pixman",
               WLR_LIBINPUT_NO_DEVICES="1", WLR_HEADLESS_OUTPUTS="1", QT_QPA_PLATFORM="offscreen",
               QT_QUICK_BACKEND="software", QT_SCALE_FACTOR="1")
    for k in ("WAYLAND_SOCKET","WAYLAND_DISPLAY","SWAYSOCK","DISPLAY","HYPRLAND_INSTANCE_SIGNATURE",
              "XDG_CONFIG_HOME","XDG_STATE_HOME","XDG_CACHE_HOME","WAYLAND_DEBUG"):
        env.pop(k,None)
    procs=[]
    def start(args,**kw):
        p=sp.Popen(args,env=env,start_new_session=True,**kw)
        procs.append(p)
        return p
    try:
        sway=start(["sway","-c",str(cfg)])
        for _ in range(80):
            socketfile=next((s for s in home.glob("wayland-*") if s.is_socket()),None)
            if socketfile: break
            time.sleep(.05)
        if not socketfile or sway.poll() is not None: raise RuntimeError("No disposable compositor")
        env["WAYLAND_DISPLAY"]=str(socketfile)
        time.sleep(.35)
        foot=start(["foot","--config=/dev/null","sh","-c",r"""IFS= read -r line; printf '%s\n' "$line" > "$LAB_OUT/line"; sleep 25"""])
        time.sleep(.4)
        assert foot.poll() is None
        with (home/"trace").open("wb") as log:
            env["WAYLAND_DEBUG"]="client"
            host=start([str(binaries/"test-host")],stdout=sp.PIPE,stderr=log,text=True)
            env.pop("WAYLAND_DEBUG")
            if not select.select([host.stdout],[],[],10)[0]: raise TimeoutError("share")
            code,mark=host.stdout.readline().strip().split(" ",1)
            ctx=ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
            ctx.check_hostname=False
            ctx.verify_mode=ssl.CERT_NONE
            with ctx.wrap_socket(socket.create_connection(("127.0.0.1",47936),timeout=3)) as s:
                s.sendall(("pair "+("00000000" if code!="00000000" else "11111111")+"\n").encode())
                assert not s.recv(100)
            sp.run([str(binaries/"test-keyboard")],env=dict(env,HOST_MARK=mark,LAB_CODE=code),
                   check=True,timeout=30)
            assert (home/"line").read_text()=="Hello from Omarchy Keyboard\n"
            trace=(home/"trace").read_text()
            for item in (".button(", ".axis(", ".motion(", ".axis_stop(", ", 273, 1)", "held 0"):
                assert item in trace,item
            print("PASS   paired touch input, compositor events, terminal, theme and failsafes")
    finally:
        for p in reversed(procs):
            if p.poll() is None:
                try: os.killpg(p.pid,signal.SIGTERM)
                except ProcessLookupError: pass
                try: p.wait(timeout=3)
                except sp.TimeoutExpired: p.kill(); p.wait()
