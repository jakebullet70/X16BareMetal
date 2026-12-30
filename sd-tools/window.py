"""The window of sd-tools.

Make fills in a Job and runs cards.build() in a thread of its own. The thread never touches the
window: it puts what it has to say in a queue, and tick() reads the queue.
"""

import os
import queue
import threading
import tkinter as tk
from tkinter import filedialog, messagebox, ttk

import cards
import image
import sources

TICK = 50                               # milliseconds
CLOSE_WAIT = 5000                       # A download that hangs does not keep the window open longer.
AUTOMATIC = "Automatic"
SIZES = {AUTOMATIC: None, "64 MB": 64, "256 MB": 256, "512 MB": 512, "1 GB": 1024, "2 GB": 2048}
IMAGES = [("SD card images", ("*.img", "*.IMG")), ("All files", "*")]     # Linux keeps the two apart.
X16, DOS = "x16", "6502dos"
NAMES = {X16: "X16.IMG", DOS: "6502DOS.IMG"}
LABELS = {X16: cards.X16_LABEL, DOS: cards.DOS_LABEL}
# The name in Job, the text of the check box and what is beside it.
CHOICES = (
    ("card", "The X16's standard card", "Games, demos and tools. A download of 126 MB."),
    ("veranda", "Veranda", "A graphical desktop. A download of 2.5 MB."),
    ("xfmgr", "XFMGR2", "A file manager. A download of 70 KB."),
    ("gpc", "GPC", "A BASIC compiler. A download of 1.6 MB."),
    ("tests", "Test programs", "Keys, mouse, gamepad, sound, sprites and clock."),
)
DOS_TESTS = "PADTEST, for gamepads. NETSTAT, for the network, is in 6502DOS."


class Window:
    def __init__(self, root):
        self.root = root
        self.lines = queue.Queue()      # (kind, value) from the thread
        self.bytes = None               # (done, total) of the work, the newest only
        self.running = self.stopping = self.closing = False
        root.title("sd-tools: make an SD card image for the X16")
        root.protocol("WM_DELETE_WINDOW", self.close)
        page = ttk.Frame(root, padding=10)
        page.pack(fill="both", expand=True)
        page.columnconfigure(1, weight=1)
        self.page, self.row, self.fields = page, 0, []

        self.system = tk.StringVar(value=X16)
        self.line("For", self.radio(self.system, ((X16, "The X16's own ROM"), (DOS, "6502DOS")), self.adapt))

        self.is_new = tk.BooleanVar(value=True)
        starts = (True, "A new image"), (False, "An image that is there")
        self.line("Start from", self.radio(self.is_new, starts, self.adapt))
        self.start = tk.StringVar()
        self.start_field = self.path_line("", self.start, self.browse_start)

        both = ttk.Frame(page)
        self.picked = {name: tk.BooleanVar() for name, _, _ in CHOICES}
        self.x16_choices = self.boxes(both, [(self.picked[name], *texts) for name, *texts in CHOICES])
        self.dos = tk.BooleanVar(value=True)
        self.dos_choices = self.boxes(both, [(self.dos, "The files of 6502DOS", "Its shell, programs and help."),
                                             (self.picked["tests"], "Test programs", DOS_TESTS)])
        self.line("Put on it", both)

        self.files = tk.StringVar()
        self.path_line("My own files", self.files, self.browse_files)
        self.note("A folder on this PC. Leave it empty for none.")

        self.size = tk.StringVar(value=AUTOMATIC)
        sizes = ttk.Combobox(page, textvariable=self.size, values=list(SIZES), state="readonly", width=12)
        self.fields.append(sizes)
        self.line("Size", sizes)
        self.label = tk.StringVar()
        label = ttk.Entry(page, textvariable=self.label, width=15)
        self.fields.append(label)
        self.line("Label", label)
        self.label_note = self.note("")

        self.path = tk.StringVar(value=os.path.join(sources.HERE, NAMES[X16]))
        self.path_line("Save as", self.path, self.browse_path)
        self.note("An image that has this name now is kept, with .bak after its name.")

        buttons = ttk.Frame(page)
        self.make_button = ttk.Button(buttons, text="Make the image", command=self.make)
        self.make_button.pack(side="left")
        self.stop_button = ttk.Button(buttons, text="Stop", command=self.stop, state="disabled")
        self.stop_button.pack(side="left", padx=6)
        self.bar = ttk.Progressbar(buttons, length=300)
        self.bar.pack(side="left", fill="x", expand=True, padx=(6, 0))
        buttons.grid(row=self.row, column=0, columnspan=2, sticky="ew", pady=(12, 6))
        page.rowconfigure(self.row + 1, weight=1)
        log = ttk.Frame(page)
        log.grid(row=self.row + 1, column=0, columnspan=2, sticky="nsew")
        self.log = tk.Text(log, height=10, width=90, state="disabled", wrap="word", font="TkFixedFont")
        slider = ttk.Scrollbar(log, command=self.log.yview)
        self.log.configure(yscrollcommand=slider.set)
        slider.pack(side="right", fill="y")
        self.log.pack(side="left", fill="both", expand=True)
        self.adapt()
        root.update_idletasks()
        root.minsize(root.winfo_reqwidth(), root.winfo_reqheight())

    # The parts of the page

    def line(self, text, widget):
        ttk.Label(self.page, text=text).grid(row=self.row, column=0, sticky="nw", padx=(0, 12), pady=3)
        widget.grid(row=self.row, column=1, sticky="ew" if isinstance(widget, ttk.Frame) else "w", pady=3)
        self.row += 1

    def note(self, text):
        label = ttk.Label(self.page, text=text, foreground="#606060")
        label.grid(row=self.row, column=1, sticky="w", pady=(0, 3))
        self.row += 1
        return label

    def radio(self, variable, choices, command):
        frame = ttk.Frame(self.page)
        for value, text in choices:
            button = ttk.Radiobutton(frame, text=text, value=value, variable=variable, command=command)
            button.pack(side="left", padx=(0, 16))
            self.fields.append(button)
        return frame

    def boxes(self, parent, choices):
        frame = ttk.Frame(parent)
        for row, (variable, text, more) in enumerate(choices):
            box = ttk.Checkbutton(frame, text=text, variable=variable)
            box.grid(row=row, column=0, sticky="w")
            ttk.Label(frame, text=more, foreground="#606060").grid(row=row, column=1, sticky="w", padx=12)
            self.fields.append(box)
        return frame

    def path_line(self, text, variable, browse):
        frame = ttk.Frame(self.page)
        entry = ttk.Entry(frame, textvariable=variable)
        entry.pack(side="left", fill="x", expand=True)
        button = ttk.Button(frame, text="Browse...", command=browse)
        button.pack(side="left", padx=(6, 0))
        self.fields += [entry, button]
        self.line(text, frame)
        return entry, button

    def adapt(self):
        """Show the choices that go with the system and the start."""
        system, is_new = self.system.get(), self.is_new.get()
        shown, hidden = self.x16_choices, self.dos_choices
        if system == DOS:
            shown, hidden = hidden, shown
        hidden.pack_forget()
        shown.pack(anchor="w")
        for widget in self.start_field:
            widget.configure(state="disabled" if is_new else "normal")
        self.dos.set(is_new)
        name = f'"{LABELS[system]}"' if is_new else "the label it has"
        self.label_note.configure(text=f"Up to 11 letters and digits. Leave it empty for {name}.")
        folder, name = os.path.split(self.path.get())
        if name in NAMES.values():      # The user has not picked a name yet.
            self.path.set(os.path.join(folder, NAMES[system]))

    # The user picks

    def browse_start(self):
        if path := filedialog.askopenfilename(parent=self.root, title="An image that is there",
                                              filetypes=IMAGES):
            self.start.set(os.path.normpath(path))
            self.path.set(os.path.normpath(path))

    def browse_files(self):
        if path := filedialog.askdirectory(parent=self.root, title="The folder with your files",
                                           mustexist=True):
            self.files.set(os.path.normpath(path))

    def browse_path(self):
        folder, name = os.path.split(self.path.get())
        if path := filedialog.asksaveasfilename(
                parent=self.root, title="Save the image as", filetypes=IMAGES, defaultextension=".IMG",
                initialdir=folder, initialfile=name, confirmoverwrite=False):
            self.path.set(os.path.normpath(path))

    def job(self):
        """Return the Job for what is picked, or None after telling the user what is missing."""
        job = cards.Job(self.path.get().strip())
        if self.system.get() == DOS:
            job.dos, job.tests = self.dos.get(), self.picked["tests"].get()
        else:
            for name, variable in self.picked.items():
                setattr(job, name, variable.get())
        job.files = self.files.get().strip() or None
        job.size = SIZES[self.size.get()]
        job.label = self.label.get().strip() or None
        if not self.is_new.get():
            job.start = self.start.get().strip()
            if not job.start:
                return self.error("Pick the image to start from, or a new image.")
        if not (job.for_x16 or job.dos or job.tests or job.files):
            return self.error("Pick what goes on the image, or a folder with your own files.")
        return job

    def error(self, text):
        messagebox.showerror("sd-tools", text, parent=self.root)

    # The work

    def make(self):
        job = self.job()
        if self.running or job is None:
            return
        self.running, self.stopping = True, False
        self.bytes = None
        self.states = [(widget, str(widget.cget("state"))) for widget in self.fields]
        for widget in self.fields:
            widget.configure(state="disabled")
        self.make_button.configure(state="disabled")
        self.stop_button.configure(state="normal")
        self.log.configure(state="normal")
        self.log.delete("1.0", "end")
        self.log.insert("end", "Starting...\n")
        self.log.configure(state="disabled")
        threading.Thread(target=self.work, args=(job,), daemon=True).start()
        self.root.after(TICK, self.tick)

    def work(self, job):
        """The thread."""
        try:
            cards.build(job, self.say, self.progress, self.ask)
            self.lines.put(("end", None))
        except cards.Stopped:
            self.lines.put(("say", "Stopped. No image is made."))
            self.lines.put(("end", None))
        except (image.ImageError, OSError) as error:
            self.lines.put(("say", f"No image is made. {error}"))
            self.lines.put(("end", str(error)))
        except BaseException as error:
            self.lines.put(("end", f"A fault in sd-tools: {type(error).__name__}: {error}"))
            raise

    def say(self, text):
        self.check()
        self.lines.put(("say", text))

    def progress(self, done, total):
        self.check()
        self.bytes = done, total

    def ask(self, text):
        """Show a license and wait for the answer."""
        answer = queue.Queue()
        self.lines.put(("ask", (text, answer)))
        yes = answer.get()
        self.check()
        return yes

    def check(self):
        if self.stopping:
            raise cards.Stopped

    def tick(self):
        """Show what the thread put in the queue."""
        try:
            while True:
                kind, value = self.lines.get_nowait()
                if kind == "say":
                    self.log.configure(state="normal")
                    self.log.insert("end", value + "\n")
                    self.log.see("end")
                    self.log.configure(state="disabled")
                    self.bytes = None
                    self.bar.configure(value=0)
                elif kind == "ask":
                    value[1].put(not self.stopping and License(self.root, value[0]).yes)
                else:
                    self.finish(value)
                    return
        except queue.Empty:
            pass
        if self.bytes:
            done, total = self.bytes
            self.bar.configure(value=100 * done / total if total else 100)
        self.root.after(TICK, self.tick)

    def finish(self, error):
        self.running = False
        if self.closing:
            self.root.destroy()
            return
        for widget, state in self.states:
            widget.configure(state=state)
        self.make_button.configure(state="normal")
        self.stop_button.configure(state="disabled")
        self.bar.configure(value=0)
        if error:
            self.error(error)

    def stop(self):
        self.stopping = True
        self.stop_button.configure(state="disabled")

    def close(self):
        if not self.running:
            self.root.destroy()
        elif not self.closing:
            self.closing = True
            self.stop()
            self.root.after(CLOSE_WAIT, self.root.destroy)


class License(tk.Toplevel):
    """Show a license until the user picks. yes is the answer."""

    def __init__(self, root, text):
        super().__init__(root)
        self.yes = False
        self.title("The license of the X16's standard card")
        self.transient(root)
        frame = ttk.Frame(self, padding=10)
        frame.pack(fill="both", expand=True)
        buttons = ttk.Frame(frame)
        buttons.pack(side="bottom", pady=(10, 0))
        ttk.Button(buttons, text="I accept", command=self.accept).pack(side="left", padx=6)
        ttk.Button(buttons, text="No", command=self.destroy).pack(side="left", padx=6)
        page = tk.Text(frame, width=90, height=28, wrap="word", font="TkFixedFont")
        slider = ttk.Scrollbar(frame, command=page.yview)
        page.configure(yscrollcommand=slider.set)
        slider.pack(side="right", fill="y")
        page.pack(side="left", fill="both", expand=True)
        page.insert("1.0", text)
        page.configure(state="disabled")
        self.wait_visibility()          # The grab fails in a window that is not on the screen.
        self.grab_set()
        self.focus_set()
        self.wait_window()

    def accept(self):
        self.yes = True
        self.destroy()


def main():
    try:                                # Without it Windows makes the text blurred on a large screen.
        from ctypes import windll
        windll.shcore.SetProcessDpiAwareness(1)
    except (ImportError, AttributeError, OSError):
        pass
    root = tk.Tk()
    Window(root)
    root.mainloop()
