// The launcher's window: add your games, install, play. Drawn with GDI+ in the style of HALBERD's installer (GPL-3.0, the same author): its colors, buttons and
// drifting stars. "Star Gauntlet Deluxe.bat" compiles this file with the C# compiler that is part of Windows (C# 5); what the buttons do is in mods/launcher.py.
// Works with the mouse and the keyboard (Tab, the arrows, Space, Enter, Esc), at any display scale, and files can be dropped on it.
using System;
using System.Collections.Concurrent;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.IO;
using System.IO.Compression;
using System.Net;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Web.Script.Serialization;
using System.Windows.Forms;

[assembly: AssemblyTitle("Star Gauntlet Deluxe")]
[assembly: AssemblyProduct("Star Gauntlet Deluxe")]
[assembly: AssemblyVersion("1.0.0.0")]

namespace StarGauntlet
{
    static class Python                             // a private Python in deps\python: nothing is installed in Windows, deleting the folder removes it
    {
        // the same files as in scripts/bootstrap.ps1, each checked against its SHA-256
        const string Version = "3.13.16", PyUrl = "https://www.python.org/ftp/python/" + Version + "/python-" + Version + "-embed-amd64.zip";
        const string PySha = "97dae5274cc54867065e8d5a3226e48c35017ed332a0fdb0e27d5b5821961297";
        const string PipUrl = "https://files.pythonhosted.org/packages/f3/6e/1736e5b4ae2b778ef2f81c47d797de9f891d4d8acb047a24ca37a60294dd/pip-26.2.1-py3-none-any.whl";
        const string PipSha = "71138adf1f4ca900cdb7d289c21b7494329f2332b6d85f0e1c42108c0384ed3e";

        public static string Find(string repo)      // that of this folder, or that of an installed Kirby: Redream
        {
            var places = new List<string> { Path.Combine(repo, "deps", "python", "python.exe") };
            string where = Path.Combine(repo, "build_location.txt");
            if (File.Exists(where))
            {
                string up = Path.GetDirectoryName(File.ReadAllText(where).Trim().Trim('"'));
                if (!string.IsNullOrEmpty(up)) places.Add(Path.Combine(up, "deps", "python", "python.exe"));
            }
            if (Environment.GetEnvironmentVariable("STAR_GAUNTLET_ALONE") == null) places.Add(@"C:\Games\KirbyRedream\deps\python\python.exe");      // (set for a test: as on a PC without it)
            foreach (string p in places) if (File.Exists(p) && Run(p, "-c \"import zstandard, PIL, Crypto, lz4\"", repo) == null) return p;
            return "";
        }

        static string Run(string exe, string args, string repo)      // null if it worked, else the last line it said
        {
            var i = new ProcessStartInfo(exe, args) { WorkingDirectory = repo, UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true };
            string last = "";
            using (Process p = Process.Start(i))
            {
                DataReceivedEventHandler got = delegate(object s, DataReceivedEventArgs e) { if (!string.IsNullOrWhiteSpace(e.Data)) last = e.Data.Trim(); };
                p.OutputDataReceived += got;
                p.ErrorDataReceived += got;
                p.BeginOutputReadLine();
                p.BeginErrorReadLine();
                p.WaitForExit();
                return p.ExitCode == 0 ? null : last.Length > 0 ? last : "code " + p.ExitCode;
            }
        }

        static bool Fits(string file, string sha)
        {
            if (!File.Exists(file)) return false;
            using (var h = SHA256.Create()) using (var f = File.OpenRead(file)) return BitConverter.ToString(h.ComputeHash(f)).Replace("-", "").Equals(sha, StringComparison.OrdinalIgnoreCase);
        }

        static string Get(string url, string sha, string folder)
        {
            string to = Path.Combine(folder, Path.GetFileName(new Uri(url).LocalPath));
            if (Fits(to, sha)) return to;
            Directory.CreateDirectory(folder);
            using (var w = new WebClient()) w.DownloadFile(url, to + ".part");
            if (!Fits(to + ".part", sha)) { File.Delete(to + ".part"); throw new IOException(Path.GetFileName(to) + " came down damaged."); }
            if (File.Exists(to)) File.Delete(to);
            File.Move(to + ".part", to);
            return to;
        }

        static void Unpack(string zip, string folder)
        {
            string root = Path.GetFullPath(folder) + "\\";
            using (ZipArchive z = ZipFile.OpenRead(zip))
                foreach (ZipArchiveEntry e in z.Entries)
                {
                    string to = Path.GetFullPath(Path.Combine(root, e.FullName));
                    if (!to.StartsWith(root, StringComparison.OrdinalIgnoreCase)) throw new IOException("A file in " + Path.GetFileName(zip) + " has a wrong path.");
                    if (e.Name.Length == 0) continue;
                    Directory.CreateDirectory(Path.GetDirectoryName(to));
                    e.ExtractToFile(to, true);
                }
        }

        public static void SetUp(string repo, Action<float, string> tell)
        {
            ServicePointManager.SecurityProtocol = SecurityProtocolType.Tls12;
            string dir = Path.Combine(repo, "deps", "python"), exe = Path.Combine(dir, "python.exe"), load = Path.Combine(repo, "build", "downloads"), site = Path.Combine(dir, "Lib", "site-packages");
            tell(0.1f, "Downloading Python");
            if (!File.Exists(exe)) Unpack(Get(PyUrl, PySha, load), dir);
            string[] pth = Directory.GetFiles(dir, "python*._pth");
            if (pth.Length == 0) throw new IOException("The Python that came down is not complete.");
            File.WriteAllText(pth[0], File.ReadAllText(pth[0]).Replace("#import site", "import site"));
            tell(0.35f, "Downloading what Python needs");
            Unpack(Get(PipUrl, PipSha, load), site);
            // (this Python leaves a script's own folder out of its search; our scripts import their neighbors)
            File.WriteAllText(Path.Combine(site, "ssbu_scriptdir.pth"), "import sys, os; a = sys.argv[0] if sys.argv else ''; (a and os.path.isfile(a) and sys.path.insert(0, os.path.dirname(os.path.abspath(a))))\n");
            tell(0.5f, "Setting up Python");
            string wrong = Run(exe, "-m pip install --only-binary=:all: --no-warn-script-location --disable-pip-version-check -r \"" + Path.Combine(repo, "requirements.txt") + "\"", repo);
            if (wrong == null && Find(repo) != exe) wrong = "The new Python does not work.";
            if (wrong != null) throw new IOException(wrong);
            File.WriteAllText(Path.Combine(repo, "build", "python_path.txt"), exe + "\r\n");
        }
    }

    public class Window : Form
    {
        const float W = 780, H = 640;
        static readonly Color Pink = Color.FromArgb(242, 120, 173), PinkLight = Color.FromArgb(252, 158, 201), Gold = Color.FromArgb(255, 214, 77);
        static readonly Color PlumDark = Color.FromArgb(28, 11, 33), PlumMid = Color.FromArgb(69, 31, 71), PlumHigh = Color.FromArgb(102, 46, 99);
        static readonly Color Cream = Color.FromArgb(255, 245, 242), Muted = Color.FromArgb(204, 168, 194);

        enum Page { First, Games, Working, Failed }
        enum Work { None, Python, Install, Update }
        enum Kind { Button, Small, Tick, Cross }

        class Item
        {
            public Kind Kind;
            public RectangleF At;
            public string Text;
            public Action Press;
            public Func<bool> Ticked;
            public bool Main, Off;
            public float Lit;
        }

        class Game
        {
            public string Id, Name, State, Version, Brings;
            public int Fights;
            public bool Needed;
            public List<string> Files = new List<string>();
        }

        readonly string repo;
        string python;
        float scale = 1, time, shown, part;
        Page page;
        Work work;
        readonly List<Item> items = new List<Item>();
        readonly List<Game> games = new List<Game>();
        readonly ConcurrentQueue<Action> heard = new ConcurrentQueue<Action>();
        int over = -1, down = -1, focus;
        bool keys, searching, needKeys, haveKeys, installed, ready, old, newer, desktop = true, startMenu = true, playing, asking, done;
        string wrong = "", folder = "", title = "", log = "", error = "", hint = "", tail = "", first = "";
        int left = -1;
        Process running;
        readonly Timer timer = new Timer();
        readonly JavaScriptSerializer json = new JavaScriptSerializer();
        readonly FontFamily font = Family();
        readonly Dictionary<string, Font> fonts = new Dictionary<string, Font>();

        // ------------------------------------------------------------------------------------------------ start
        [DllImport("user32.dll")] static extern IntPtr SetThreadDpiAwarenessContext(IntPtr c);
        [DllImport("user32.dll")] static extern int GetDpiForWindow(IntPtr w);
        [DllImport("user32.dll")] static extern bool ReleaseCapture();
        [DllImport("user32.dll")] static extern IntPtr SendMessage(IntPtr w, int m, IntPtr a, IntPtr b);
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr w, int what, ref int value, int size);

        [STAThread]
        public static void Main(string[] args)
        {
            string here = Path.GetDirectoryName(Application.ExecutablePath), repo = Path.GetFullPath(Path.Combine(here, "..", ".."));      // (it lies in build\\launcher)
            if (args.Length == 5 && args[0] == "--picture") { Picture(repo, args[1], File.ReadAllText(args[2]), args[3], args[4]); return; }
            string now = Path.Combine(repo, "launcher", "window.cs"), mine = Path.Combine(here, "window.cs");
            if (args.Length == 0 && File.Exists(mine) && File.ReadAllText(now) != File.ReadAllText(mine)) { Again(repo); return; }      // (the sources are newer: compiled anew)
            try { Start(repo); }
            catch (Exception e) { MessageBox.Show("The launcher stopped: " + e.Message, "Star Gauntlet Deluxe", MessageBoxButtons.OK, MessageBoxIcon.Error); }
        }

        static void Again(string repo)
        {
            var i = new ProcessStartInfo("cmd.exe", "/c \"" + Quoted(Path.Combine(repo, "Star Gauntlet Deluxe.bat")) + "\"") { WorkingDirectory = repo, UseShellExecute = false, CreateNoWindow = true };
            Process.Start(i);
        }

        static void Start(string repo)
        {
            try { SetThreadDpiAwarenessContext(new IntPtr(-4)); } catch (EntryPointNotFoundException) { }      // (each monitor's own scale; Windows 10 1703 and later)
            Application.EnableVisualStyles();
            using (var w = new Window(repo, null))
            {
                using (var b = new Bitmap(64, 64))
                {
                    using (Graphics g = Graphics.FromImage(b)) { g.SmoothingMode = SmoothingMode.AntiAlias; Star(g, 32, 34, 25, 0, Gold); }
                    w.Icon = Icon.FromHandle(b.GetHicon());
                }
                Application.Run(w);
            }
        }

        static FontFamily Family()
        {
            try { return new FontFamily("Segoe UI"); } catch (ArgumentException) { return FontFamily.GenericSansSerif; }
        }

        public Window(string repo, string python)
        {
            this.repo = repo;
            this.python = python;
            Text = "Star Gauntlet Deluxe";
            FormBorderStyle = FormBorderStyle.None;
            StartPosition = FormStartPosition.Manual;
            AutoScaleMode = AutoScaleMode.None;
            AllowDrop = true;
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.UserPaint | ControlStyles.OptimizedDoubleBuffer, true);
            timer.Interval = 15;
            timer.Tick += delegate { Step(); };
        }

        protected override CreateParams CreateParams
        {
            get
            {
                CreateParams p = base.CreateParams;
                p.Style |= 0x20000 | 0x80000;       // (minimized and closed from the taskbar)
                p.ClassStyle |= 0x20000;            // (a shadow)
                return p;
            }
        }

        protected override void OnLoad(EventArgs e)
        {
            base.OnLoad(e);
            try { scale = GetDpiForWindow(Handle) / 96f; } catch (EntryPointNotFoundException) { using (Graphics g = CreateGraphics()) scale = g.DpiX / 96f; }
            Rectangle area = Screen.FromPoint(Cursor.Position).WorkingArea;
            scale = Math.Min(scale, Math.Min(area.Width / W, area.Height / H));
            ClientSize = new Size((int)(W * scale), (int)(H * scale));
            Location = new Point(area.X + (area.Width - Width) / 2, area.Y + (area.Height - Height) / 2);
            int round = 2;                          // (round corners, Windows 11)
            try { DwmSetWindowAttribute(Handle, 33, ref round, 4); } catch (DllNotFoundException) { }
            Begin();
            timer.Start();
        }

        protected override void WndProc(ref Message m)
        {
            if (m.Msg == 0x2E0)                     // WM_DPICHANGED
            {
                scale = (m.WParam.ToInt64() & 0xFFFF) / 96f;
                ClientSize = new Size((int)(W * scale), (int)(H * scale));
                return;
            }
            base.WndProc(ref m);
        }

        void Begin()
        {
            Go(Page.Games);
            if (python == null)                     // (the window is there at once; this takes a moment)
            {
                var t = new System.Threading.Thread(delegate()
                {
                    string found = Python.Find(repo);
                    heard.Enqueue(delegate { python = found; if (found.Length == 0) Go(Page.First); else Begin(); });
                });
                t.IsBackground = true;
                t.Start();
                return;
            }
            Ask("state", delegate(Dictionary<string, object> a)
            {
                Take(a);
                if (!installed && (!Deluxe() || !haveKeys))
                {
                    searching = true;
                    Ask("state --search", delegate(Dictionary<string, object> b) { searching = false; Take(b); });
                }
                Ask("look", delegate(Dictionary<string, object> c) { newer = Yes(c, "newer"); if (page == Page.Games) Go(Page.Games); });
            });
        }

        // ------------------------------------------------------------------------------------------------ the work underneath
        static string Quoted(string s)
        {
            if (s.EndsWith("\\")) s += "\\";        // (a backslash before the quote would swallow it)
            return "\"" + s + "\"";
        }

        string Script { get { return "-u " + Quoted(Path.Combine(repo, "mods", "launcher.py")) + " "; } }

        Process Launch(string exe, string args, Action<string> line, Action<int> end)
        {
            var i = new ProcessStartInfo(exe, args);
            i.WorkingDirectory = repo;
            i.UseShellExecute = false;
            i.CreateNoWindow = true;
            i.RedirectStandardOutput = i.RedirectStandardError = true;
            i.StandardOutputEncoding = i.StandardErrorEncoding = Encoding.UTF8;
            i.EnvironmentVariables["PYTHONIOENCODING"] = "utf-8";
            i.EnvironmentVariables["PYTHONDONTWRITEBYTECODE"] = "1";
            var p = new Process();
            p.StartInfo = i;
            DataReceivedEventHandler got = delegate(object s, DataReceivedEventArgs e) { if (e.Data != null) heard.Enqueue(delegate { line(e.Data); }); };
            p.OutputDataReceived += got;
            p.ErrorDataReceived += got;
            p.Start();
            p.BeginOutputReadLine();
            p.BeginErrorReadLine();
            var wait = new System.Threading.Thread(delegate() { p.WaitForExit(); int code = p.ExitCode; heard.Enqueue(delegate { end(code); }); });
            wait.IsBackground = true;
            wait.Start();
            return p;
        }

        Dictionary<string, object> Read(string line)
        {
            if (!line.StartsWith("{")) return null;
            try { return json.DeserializeObject(line) as Dictionary<string, object>; } catch (ArgumentException) { return null; }
        }

        static bool Yes(Dictionary<string, object> a, string k) { object v; return a.TryGetValue(k, out v) && v is bool && (bool)v; }
        static string Str(Dictionary<string, object> a, string k) { object v; return a.TryGetValue(k, out v) && v != null ? v.ToString() : ""; }

        void Ask(string what, Action<Dictionary<string, object>> answer)
        {
            Dictionary<string, object> last = null;
            string rest = "";
            Launch(python, Script + what, delegate(string l) { var a = Read(l); if (a != null) last = a; else rest = l; }, delegate(int code)
            {
                if (last == null || last.ContainsKey("error"))
                {
                    wrong = last != null ? Str(last, "error") : rest;
                    last = new Dictionary<string, object>();
                }
                answer(last);
            });
        }

        void Take(Dictionary<string, object> a)
        {
            object list;
            if (!a.TryGetValue("games", out list)) { if (page == Page.Games) Go(Page.Games); return; }
            games.Clear();
            foreach (object o in (object[])list)
            {
                var d = (Dictionary<string, object>)o;
                var g = new Game();
                g.Id = Str(d, "id"); g.Name = Str(d, "name"); g.State = Str(d, "state"); g.Version = Str(d, "version"); g.Brings = Str(d, "brings");
                g.Fights = Convert.ToInt32(d["fights"]); g.Needed = Yes(d, "needed");
                foreach (object f in (object[])d["files"]) g.Files.Add(f.ToString());
                games.Add(g);
            }
            haveKeys = Str(a, "keys").Length > 0;
            needKeys = Yes(a, "needKeys"); installed = Yes(a, "installed"); ready = Yes(a, "ready"); old = Yes(a, "old");
            if (folder.Length == 0 || installed) folder = Str(a, "folder");
            wrong = Str(a, "wrong");
            if (page == Page.Games) Go(Page.Games);
        }

        bool Deluxe() { return games.Count > 0 && games[0].State != "missing"; }
        int Waiting() { int n = 0; foreach (Game g in games) if (!g.Needed && g.State == "added") n++; return n; }

        void Do(Work what)
        {
            work = what;
            shown = part = 0;
            left = -1;
            title = what == Work.Python ? "Getting ready" : "Starting";
            error = hint = tail = first = "";
            done = asking = false;
            Go(Page.Working);
            if (what == Work.Python)
            {
                var t = new System.Threading.Thread(delegate()
                {
                    string bad = "";
                    try { Python.SetUp(repo, delegate(float p, string s) { heard.Enqueue(delegate { part = p; title = s; }); }); }
                    catch (Exception e) { bad = e.Message; }
                    heard.Enqueue(delegate { tail = bad; Ended(bad.Length == 0 ? 0 : 1); });
                });
                t.IsBackground = true;              // (closing the window ends it; the next time it goes on)
                t.Start();
                return;
            }
            string args = what == Work.Update ? "update" : "install" + (installed ? "" : " --folder " + Quoted(folder) + (desktop ? " --desktop" : "") + (startMenu ? " --start-menu" : ""));
            running = Launch(python, Script + args, Said, Ended);
        }

        void Said(string line)
        {
            var a = Read(line);
            if (a == null) { if (line.Trim().Length > 0) tail = line.Trim(); return; }
            if (a.ContainsKey("part")) { part = Math.Max(part, Convert.ToSingle(a["part"])); left = Convert.ToInt32(a["left"]); if (Str(a, "title").Length > 0) title = Str(a, "title"); }
            if (a.ContainsKey("log")) log = Str(a, "log");
            if (a.ContainsKey("error")) { error = Str(a, "error"); hint = Str(a, "hint"); }
            if (Yes(a, "done")) done = true;
        }

        void Ended(int code)
        {
            running = null;
            if (asking && page == Page.Working) asking = false;
            if (work == Work.Python)
            {
                string own = Path.Combine(repo, "deps", "python", "python.exe");
                if (code == 0 && File.Exists(own)) { python = own; part = 1; Begin(); return; }
                error = "The private Python could not be set up. Are you online?";
                hint = tail;
            }
            else if (code == 0 && done)
            {
                if (work == Work.Update) { Restart(); return; }
                part = 1;
                Begin();
                return;
            }
            else if (error.Length == 0) { error = "It stopped with code " + code + "."; hint = tail; }
            Go(Page.Failed);
        }

        void Restart()                              // (the window itself may be new as well)
        {
            Again(repo);
            Close();
        }

        void Play()
        {
            if (playing) return;
            string hub = Path.Combine(folder, "mods", "StarGauntletHub", "start_hub.py");
            playing = true;
            tail = first = "";
            Hide();
            Launch(python, "-u " + Quoted(hub), delegate(string l)
            {
                if (l.Trim().Length == 0) return;
                if (first.Length == 0 && !l.StartsWith("Not set up")) first = l.Trim();
                tail = l.Trim();
            }, delegate(int code)
            {
                playing = false;
                if (code == 0) { Close(); return; }
                work = Work.None;
                error = "The game did not start, or stopped with an error.";
                hint = tail.Length > 0 ? tail : first;
                Go(Page.Failed);
                Show();
                Activate();
            });
        }

        void Quit()                                // (the cross, Esc, Alt+F4)
        {
            if (page == Page.Working && running != null)
            {
                asking = true;
                Go(Page.Working);
                return;
            }
            Close();
        }

        void Halt()                                 // stops what runs, with everything it started itself; the next time it goes on from there
        {
            Process p = running;
            if (p != null)
            {
                try
                {
                    var i = new ProcessStartInfo("taskkill.exe", "/PID " + p.Id + " /T /F");
                    i.UseShellExecute = false;
                    i.CreateNoWindow = true;
                    using (Process k = Process.Start(i)) k.WaitForExit(10000);
                }
                catch (InvalidOperationException) { }
            }
            running = null;
            Close();
        }

        protected override void OnFormClosing(FormClosingEventArgs e)
        {
            if (running != null && e.CloseReason == CloseReason.UserClosing) { e.Cancel = true; if (!asking) Quit(); }
            base.OnFormClosing(e);
        }

        // ------------------------------------------------------------------------------------------------ pages
        void Put(Kind kind, float x, float y, float w, float h, string text, Action press, bool main = false, bool off = false, Func<bool> ticked = null)
        {
            items.Add(new Item { Kind = kind, At = new RectangleF(x, y, w, h), Text = text, Press = press, Main = main, Off = off, Ticked = ticked });
        }

        static RectangleF Card(int i)               // the needed game over the whole width, the others in two columns
        {
            return i == 0 ? new RectangleF(40, 122, W - 80, 62) : new RectangleF(40 + (i - 1) % 2 * 355, 222 + (i - 1) / 2 * 66, 345, 58);
        }

        static RectangleF KeysAt { get { return new RectangleF(40, 428, W - 80, 46); } }
        bool KeysShown { get { return needKeys; } }

        void Go(Page to)
        {
            page = to;
            items.Clear();
            over = down = -1;
            focus = 0;
            const float mid = W / 2;
            if (to == Page.First)
                Put(Kind.Button, mid - 130, 430, 260, 56, "Get Started", delegate { Do(Work.Python); }, true);
            else if (to == Page.Games && games.Count > 0)
            {
                bool can = installed || (Deluxe() && haveKeys);
                int more = Waiting();
                string name = !installed ? "Install" : !ready ? "Set Up" : more > 0 ? (more == 1 ? "Add the Game" : "Add the Games") : old ? "Finish Update" : "Play";
                if (name == "Play")
                {
                    Put(Kind.Button, mid - 130, 530, 260, 56, name, Play, true);
                }
                else if (ready)
                {
                    Put(Kind.Button, mid - 220, 530, 250, 56, name, delegate { Do(Work.Install); }, true);
                    Put(Kind.Button, mid + 50, 530, 170, 56, "Play", Play);
                }
                else Put(Kind.Button, mid - 130, 530, 260, 56, name, delegate { Do(Work.Install); }, true, !can);
                if (newer) Put(Kind.Small, W - 170, 596, 130, 30, "Update", delegate { Do(Work.Update); });
                for (int i = 0; i < games.Count; i++)
                {
                    Game g = games[i];
                    if (g.State == "ready" || (i == 0 && installed)) continue;
                    RectangleF c = Card(i);
                    Put(Kind.Small, c.Right - 92, c.Y + (c.Height - 34) / 2, 80, 34, g.State == "missing" ? "Choose" : "Change", delegate { Choose(g); }, g.Needed && g.State == "missing");
                }
                if (KeysShown) Put(Kind.Small, KeysAt.Right - 92, KeysAt.Y + 7, 80, 32, haveKeys ? "Change" : "Choose", ChooseKeys, !haveKeys);
                if (!installed)
                {
                    Put(Kind.Small, W - 132, 484, 80, 30, "Change", ChooseFolder);
                    Put(Kind.Tick, 40, 594, 170, 28, "Desktop shortcut", delegate { desktop = !desktop; }, false, false, delegate { return desktop; });
                    Put(Kind.Tick, 220, 594, 190, 28, "Start menu shortcut", delegate { startMenu = !startMenu; }, false, false, delegate { return startMenu; });
                }
            }
            else if (to == Page.Working && asking)
            {
                Put(Kind.Button, mid - 190, 430, 180, 56, "Keep Going", delegate { asking = false; Go(Page.Working); }, true);
                Put(Kind.Button, mid + 10, 430, 180, 56, "Stop", Halt);
            }
            else if (to == Page.Failed)
            {
                Put(Kind.Button, mid - 190, 430, 180, 56, "Back", delegate { wrong = ""; if (python.Length == 0) Go(Page.First); else Begin(); }, true);
                Put(Kind.Button, mid + 10, 430, 180, 56, "Close", Quit);
                if (log.Length > 0 && File.Exists(log)) Put(Kind.Small, mid - 60, 506, 120, 34, "Open Log", delegate { Process.Start("notepad.exe", Quoted(log)); });
            }
            Put(Kind.Cross, W - 40, 12, 28, 28, "", Quit);
        }

        static string Filter(Game g) { string all = "*" + string.Join(";*", g.Files.ToArray()); return g.Name + " (" + all + ")|" + all; }

        void Choose(Game g)
        {
            using (var d = new OpenFileDialog())
            {
                d.Title = "Choose your copy of " + g.Name;
                d.Filter = Filter(g);
                if (d.ShowDialog(this) == DialogResult.OK) Add(new[] { d.FileName }, g.Id);
            }
        }

        void ChooseKeys()
        {
            using (var d = new OpenFileDialog())
            {
                d.Title = "Choose the prod.keys of your console";
                d.Filter = "prod.keys|*.keys";
                if (d.ShowDialog(this) == DialogResult.OK) Add(new[] { d.FileName }, "");
            }
        }

        void ChooseFolder()
        {
            using (var d = new FolderBrowserDialog())
            {
                d.Description = "Where should the game go? It needs about 15 GB.";
                if (d.ShowDialog(this) != DialogResult.OK) return;
                folder = Path.GetFileName(d.SelectedPath.TrimEnd('\\')).StartsWith("StarGauntlet", StringComparison.OrdinalIgnoreCase) ? d.SelectedPath : Path.Combine(d.SelectedPath, "StarGauntletDeluxe");
            }
        }

        void Add(string[] files, string to)
        {
            var a = new StringBuilder("add" + (to.Length > 0 ? " --to " + to : ""));
            foreach (string f in files) a.Append(' ').Append(Quoted(f));
            searching = true;
            wrong = "";
            Ask(a.ToString(), delegate(Dictionary<string, object> b) { searching = false; Take(b); });
        }

        protected override void OnDragEnter(DragEventArgs e) { e.Effect = page == Page.Games && e.Data.GetDataPresent(DataFormats.FileDrop) ? DragDropEffects.Copy : DragDropEffects.None; }
        protected override void OnDragDrop(DragEventArgs e) { Add((string[])e.Data.GetData(DataFormats.FileDrop), ""); }

        // ------------------------------------------------------------------------------------------------ drawing
        static Color Mixed(Color a, Color b, float t) { return Color.FromArgb((int)(a.R + (b.R - a.R) * t), (int)(a.G + (b.G - a.G) * t), (int)(a.B + (b.B - a.B) * t)); }
        static Color Faded(Color c, float a) { return Color.FromArgb((int)(255 * Math.Max(0, Math.Min(1, a))), c); }

        static GraphicsPath Round(RectangleF r, float radius)
        {
            float d = Math.Min(radius * 2, Math.Min(r.Width, r.Height));
            var p = new GraphicsPath();
            p.AddArc(r.X, r.Y, d, d, 180, 90);
            p.AddArc(r.Right - d, r.Y, d, d, 270, 90);
            p.AddArc(r.Right - d, r.Bottom - d, d, d, 0, 90);
            p.AddArc(r.X, r.Bottom - d, d, d, 90, 90);
            p.CloseFigure();
            return p;
        }

        static void Fill(Graphics g, RectangleF r, float radius, Color c) { using (var p = Round(r, radius)) using (var b = new SolidBrush(c)) g.FillPath(b, p); }
        static void Line(Graphics g, RectangleF r, float radius, Color c, float width) { using (var p = Round(r, radius)) using (var n = new Pen(c, width)) g.DrawPath(n, p); }

        static void Star(Graphics g, float x, float y, float radius, float turn, Color c)
        {
            var p = new PointF[10];
            for (int i = 0; i < 10; i++)
            {
                double a = turn + Math.PI * (i / 5.0 - 0.5);
                float r = (i & 1) != 0 ? radius * 0.52f : radius;
                p[i] = new PointF(x + r * (float)Math.Cos(a), y + r * (float)Math.Sin(a));
            }
            using (var b = new SolidBrush(c)) g.FillPolygon(b, p);
            if (c.A != 255) return;                 // (the two would show through each other)
            using (var n = new Pen(c, radius * 0.3f)) { n.LineJoin = LineJoin.Round; g.DrawPolygon(n, p); }      // (rounded points)
        }

        Font Sized(float size, bool bold)
        {
            string k = size + (bold ? "b" : "");
            Font f;
            if (!fonts.TryGetValue(k, out f)) fonts[k] = f = new Font(font, size, bold ? FontStyle.Bold : FontStyle.Regular, GraphicsUnit.Pixel);
            return f;
        }

        void Write(Graphics g, string s, float x, float y, float w, float h, float size, Color c, StringAlignment across = StringAlignment.Center, bool bold = false, bool wrap = false, bool path = false)
        {
            using (var how = new StringFormat(wrap ? 0 : StringFormatFlags.NoWrap))
            using (var b = new SolidBrush(c))
            {
                how.Alignment = across;
                how.LineAlignment = StringAlignment.Center;
                how.Trimming = path ? StringTrimming.EllipsisPath : StringTrimming.EllipsisCharacter;
                g.DrawString(s, Sized(size, bold), b, new RectangleF(x, y, w, h), how);
            }
        }

        void Draw(Graphics g, Item i, bool focused)
        {
            RectangleF r = i.At;
            if (down >= 0 && down < items.Count && items[down] == i && !i.Off) r.Offset(0, 1.5f);
            if (i.Kind == Kind.Cross)
            {
                Fill(g, r, 8, Faded(Pink, 0.9f * i.Lit));
                float n = r.Width * 0.34f;
                using (var p = new Pen(Mixed(Muted, Cream, i.Lit), 2))
                {
                    g.DrawLine(p, r.X + n, r.Y + n, r.Right - n, r.Bottom - n);
                    g.DrawLine(p, r.Right - n, r.Y + n, r.X + n, r.Bottom - n);
                }
            }
            else if (i.Kind == Kind.Tick)
            {
                var box = new RectangleF(r.X, r.Y + (r.Height - 20) / 2, 20, 20);
                bool on = i.Ticked();
                Fill(g, box, 6, on ? Pink : Mixed(PlumMid, PlumHigh, i.Lit));
                Line(g, box, 6, Mixed(on ? Pink : PlumHigh, PinkLight, i.Lit), 1.5f);
                if (on) Star(g, box.X + 10, box.Y + 10.8f, 5.6f, 0, Gold);
                Write(g, i.Text, box.Right + 8, r.Y, r.Width - 28, r.Height, 14, Mixed(Color.FromArgb(232, 214, 226), Cream, i.Lit), StringAlignment.Near);
            }
            else
            {
                float radius = i.Kind == Kind.Small ? 10 : 16;
                if (i.Off) Fill(g, r, radius, Mixed(PlumDark, PlumMid, 0.6f));
                else if (i.Main)
                {
                    Fill(g, new RectangleF(r.X, r.Y + 3, r.Width, r.Height), radius, Faded(Color.Black, 0.25f));
                    Fill(g, r, radius, Mixed(Pink, PinkLight, i.Lit));
                }
                else Fill(g, r, radius, Mixed(PlumMid, PlumHigh, 0.35f + 0.65f * i.Lit));
                Write(g, i.Text, r.X, r.Y, r.Width, r.Height, i.Kind == Kind.Small ? 14 : 20, i.Off ? Faded(Muted, 0.55f) : i.Main ? PlumDark : Cream, StringAlignment.Center, i.Kind != Kind.Small);
            }
            if (focused) Line(g, new RectangleF(r.X - 4, r.Y - 4, r.Width + 8, r.Height + 8), i.Kind == Kind.Button ? 18 : 12, Gold, 2);
        }

        static string Count(Game g) { return g.Fights + " fights" + (g.Brings.Length > 0 ? ", " + g.Brings : ""); }

        void DrawCard(Graphics g, RectangleF r, string state, string name, string under)
        {
            Fill(g, r, 12, Faded(PlumDark, 0.75f));
            if (state == "ready") Line(g, r, 12, Faded(Gold, 0.35f), 1);
            float sway = state == "missing" ? 0 : 0.15f * (float)Math.Sin(time * 2 + r.X + r.Y);
            Star(g, r.X + 27, r.Y + r.Height / 2 + 1, 10.5f, sway, state == "ready" ? Gold : state == "added" ? Pink : PlumHigh);
            float w = r.Width - 52 - (state == "ready" ? 12 : 100), top = r.Y + r.Height / 2 - 22;
            Write(g, name, r.X + 50, top, w, 23, 16, Cream, StringAlignment.Near);
            Write(g, under, r.X + 50, top + 23, w, 19, 12.5f, state == "ready" ? Gold : state == "added" ? PinkLight : Muted, StringAlignment.Near);
        }

        static string Remaining(int s)
        {
            if (s < 0) return "";
            if (s < 50) return "Less than a minute left";
            int m = (s + 30) / 60;
            return m >= 60 ? "About " + m / 60 + " h " + m % 60 + " min left" : "About " + m + (m == 1 ? " minute left" : " minutes left");
        }

        public void Draw(Graphics g)
        {
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.TextRenderingHint = TextRenderingHint.AntiAlias;
            g.PixelOffsetMode = PixelOffsetMode.Half;
            g.ScaleTransform(scale, scale);
            using (var back = new LinearGradientBrush(new PointF(0, -1), new PointF(0, H + 1), PlumDark, PlumMid)) g.FillRectangle(back, 0, 0, W, H);
            for (int k = 0; k < 18; k++)            // stars drift by
            {
                float size = 4 + k * 3.7f % 7, x = (k * 131f + time * (5 + size * 1.6f)) % (W + 40) - 20, y = (k * 89f + 30) % H + 6 * (float)Math.Sin(time * 0.6f + k);
                Star(g, x, y, size, time * 0.35f + k, Faded(k % 3 == 0 ? Gold : PinkLight, 0.10f + 0.06f * (float)Math.Sin(time * 1.3f + k * 2)));
            }
            using (var edge = new Pen(PlumHigh, 1)) g.DrawRectangle(edge, 0.5f, 0.5f, W - 1, H - 1);

            float bob = 2.5f * (float)Math.Sin(time * 1.4f), at = page == Page.Games ? 24 : 110;
            Star(g, W / 2 - 232, at + 39 + bob, 20, 0.2f * (float)Math.Sin(time), Gold);
            Star(g, W / 2 + 232, at + 39 + bob, 20, -0.2f * (float)Math.Sin(time), Gold);
            Write(g, "STAR GAUNTLET", 2, at + 3 + bob, W, 46, 42, Faded(Color.Black, 0.35f), StringAlignment.Center, true);
            Write(g, "STAR GAUNTLET", 0, at + bob, W, 46, 42, Pink, StringAlignment.Center, true);
            Write(g, "D E L U X E", 0, at + 48 + bob, W, 26, 19, Cream, StringAlignment.Center, true);

            if (page == Page.First)
            {
                Write(g, "A boss rush with the bosses and Kirbys of several games, built from your own copies.", 60, 260, W - 120, 28, 17, Cream);
                Write(g, "It first needs Python. About 30 MB are downloaded and stay in this folder.", 60, 300, W - 120, 24, 15, Muted);
                Write(g, "No game is included. You add your own copies next.", 60, 326, W - 120, 24, 15, Muted);
            }
            else if (page == Page.Games) DrawGames(g);
            else if (page == Page.Working)
            {
                string what = asking ? "Stop now?" : work == Work.Update ? "Updating" : work == Work.Python ? "Getting ready" : ready || installed ? "Adding your games" : "Installing";
                Write(g, what, 60, 262, W - 120, 36, 23, Cream, StringAlignment.Center, true);
                Write(g, asking ? "Nothing is lost: the next time it goes on from here." : title + (shown > 0.985f ? "" : "..."), 60, 300, W - 120, 24, 15.5f, Muted);
                var bar = new RectangleF(110, 346, W - 220, 18);
                Fill(g, bar, 9, PlumDark);
                float w = Math.Max(18, bar.Width * shown);
                Fill(g, new RectangleF(bar.X, bar.Y, w, bar.Height), 9, Pink);
                Star(g, bar.X + w - 4, bar.Y + 9, 17, time * 3, Gold);
                if (!asking) Write(g, Remaining(left), 60, 380, W - 120, 24, 15, Muted);
                if (!asking && work == Work.Install && !installed) Write(g, "This happens once. You can use your PC in the meantime.", 60, 408, W - 120, 24, 13.5f, Muted);
            }
            else
            {
                Write(g, work == Work.None ? "That did not work" : work == Work.Update ? "It was not updated" : "It is not finished yet", 60, 250, W - 120, 36, 23, Cream, StringAlignment.Center, true);
                Write(g, error, 70, 292, W - 140, 62, 15.5f, PinkLight, StringAlignment.Center, false, true);
                Write(g, hint, 70, 356, W - 140, 58, 14, Muted, StringAlignment.Center, false, true);
            }
            for (int i = 0; i < items.Count; i++) Draw(g, items[i], keys && i == focus);
        }

        void DrawGames(Graphics g)
        {
            if (games.Count == 0) { Write(g, wrong.Length > 0 ? wrong : "Looking for your games...", 60, 300, W - 120, 60, 17, wrong.Length > 0 ? PinkLight : Muted, StringAlignment.Center, false, true); return; }
            for (int i = 0; i < games.Count; i++)
            {
                Game m = games[i];
                string under = m.State == "ready" ? Count(m) : m.State == "added" ? (i == 0 && installed ? "Installed" : i == 0 ? "Added. " + Count(m) : Count(m))
                    : i == 0 ? "Needed: " + string.Join(", ", m.Files.ToArray()) + ", version " + m.Version : Count(m);
                DrawCard(g, Card(i), m.State, i == 0 ? "Kirby's " + m.Name : m.Name, under);
            }
            Write(g, "More bosses and Kirbys (optional)", 42, 194, 400, 22, 14, Muted, StringAlignment.Near);
            if (KeysShown) DrawCard(g, KeysAt, haveKeys ? "added" : "missing", "prod.keys", haveKeys ? "Found. They stay where they are." : "Needed: the keys of your own console");
            else
            {
                int n = 0;
                foreach (Game m in games) if (m.State == "ready") n += m.Fights;
                Write(g, n + " fights are ready to play.", 60, 436, W - 120, 30, 18, Gold, StringAlignment.Center, true);
            }
            if (wrong.Length > 0) Write(g, wrong, 40, 482, installed ? W - 80 : W - 180, 34, 14, PinkLight, installed ? StringAlignment.Center : StringAlignment.Near);
            else if (searching) Write(g, "Looking at your files...", 40, 482, 500, 34, 14, Muted, installed ? StringAlignment.Center : StringAlignment.Near);
            else if (!installed) Write(g, "Folder: " + folder, 42, 482, W - 180, 34, 14, Muted, StringAlignment.Near, false, false, true);
            else if (newer) Write(g, "A new version is out.", 40, 482, W - 80, 34, 14, Gold);
            else if (Waiting() == 0 && old && ready) Write(g, "The new version has to be set up once.", 40, 482, W - 80, 34, 14, Muted);
            if (installed) Write(g, "You can drop game files on this window.", 40, 598, 500, 26, 13, Muted, StringAlignment.Near);
        }

        protected override void OnPaint(PaintEventArgs e) { Draw(e.Graphics); }
        protected override void OnPaintBackground(PaintEventArgs e) { }

        // a page as a picture, for testing without a window on the screen
        static void Picture(string repo, string to, string answer, string what, string other)
        {
            var w = new Window(repo, "python");
            w.Take(w.Read(answer));
            w.wrong = other;
            w.time = 3;
            if (what == "working" || what == "asking") { w.shown = 0.42f; w.left = 1260; w.title = "Compile the game"; w.work = Work.Install; w.asking = what == "asking"; }
            if (what == "failed") { w.work = Work.Install; w.error = other; w.hint = "Choose Install again: it goes on where it stopped."; }
            w.Go(what == "first" ? Page.First : what == "failed" ? Page.Failed : what == "games" ? Page.Games : Page.Working);
            using (var b = new Bitmap((int)W, (int)H)) { using (Graphics g = Graphics.FromImage(b)) w.Draw(g); b.Save(to); }
        }

        // ------------------------------------------------------------------------------------------------ the clock, the mouse and the keys
        void Step()
        {
            Action a;
            while (heard.TryDequeue(out a)) a();
            if (IsDisposed || !Visible) return;
            time += 1f / 60;
            for (int i = 0; i < items.Count; i++) items[i].Lit += ((!items[i].Off && (i == over || (keys && i == focus)) ? 1 : 0) - items[i].Lit) * 0.22f;
            if (page == Page.Working) shown += (part - shown) * 0.08f;
            Invalidate();
        }

        int Under(Point p)
        {
            for (int i = 0; i < items.Count; i++) if (items[i].At.Contains(p.X / scale, p.Y / scale)) return i;
            return -1;
        }

        void Press(int i)
        {
            if (i < 0 || i >= items.Count || items[i].Off || items[i].Press == null || searching && items[i].Kind != Kind.Cross) return;
            items[i].Press();
        }

        protected override void OnMouseMove(MouseEventArgs e)
        {
            over = Under(e.Location);
            keys = false;
            Cursor = over >= 0 && !items[over].Off ? Cursors.Hand : Cursors.Default;
        }

        protected override void OnMouseLeave(EventArgs e) { over = -1; }

        protected override void OnMouseDown(MouseEventArgs e)
        {
            if (e.Button != MouseButtons.Left) return;
            down = Under(e.Location);
            if (down >= 0) return;
            ReleaseCapture();                       // moved by any place that does nothing else
            SendMessage(Handle, 0xA1, new IntPtr(2), IntPtr.Zero);
        }

        protected override void OnMouseUp(MouseEventArgs e)
        {
            int was = down;
            down = -1;
            if (e.Button == MouseButtons.Left && was >= 0 && was == Under(e.Location)) Press(was);
        }

        protected override bool ProcessCmdKey(ref Message m, Keys k)
        {
            bool back = k == Keys.Left || k == Keys.Up || k == (Keys.Tab | Keys.Shift);
            if (back || k == Keys.Tab || k == Keys.Right || k == Keys.Down)
            {
                if (keys) do focus = (focus + (back ? items.Count - 1 : 1)) % items.Count; while (items[focus].Off);
                keys = true;
            }
            else if (k == Keys.Enter || k == Keys.Space) Press(keys || k == Keys.Enter ? focus : -1);
            else if (k == Keys.Escape) Quit();
            else return base.ProcessCmdKey(ref m, k);
            return true;
        }
    }
}
