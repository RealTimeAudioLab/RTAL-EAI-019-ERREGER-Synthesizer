# SPDX-License-Identifier: GPL-3.0-only
"""Bilingual Windows GUI; all processing uses the offline converter."""
import queue
import threading
import tkinter as tk
from tkinter import ttk, filedialog, messagebox
from pathlib import Path
import webbrowser
import sd_builder as engine


def run():
    root=tk.Tk()
    root.title('RealTimeAudioLab | Erreger SD Card Builder V1.0.0 FINAL')
    root.geometry('840x680'); root.minsize(720,580)
    root.configure(bg='#132638')
    style=ttk.Style(root)
    style.theme_use('clam')
    style.configure('TFrame',background='#132638')
    style.configure('TLabel',background='#132638',foreground='#edf5fa',font=('Segoe UI',10))
    style.configure('TCheckbutton',background='#132638',foreground='#edf5fa',font=('Segoe UI',10))
    style.map('TCheckbutton',background=[('active','#132638')],foreground=[('active','#edf5fa')])
    style.configure('TButton',font=('Segoe UI',10),padding=6)
    style.configure('Build.TButton',font=('Segoe UI',11,'bold'),background='#087f91',foreground='white')
    style.map('Build.TButton',background=[('active','#1199a9'),('disabled','#50636c')])
    f=ttk.Frame(root,padding=20); f.pack(fill='both',expand=True)
    f.columnconfigure(0,weight=1); f.rowconfigure(15,weight=1)
    ttk.Label(f,text='RealTimeAudioLab  /  ERREGER',font=('Segoe UI',20,'bold'),foreground='#79d9ee').grid(row=0,column=0,columnspan=2,sticky='w')
    ttk.Label(f,text='SD CARD BUILDER V1.0.0 FINAL   •   384 presets  /  9 waves   •   Offline',font=('Segoe UI',11)).grid(row=1,column=0,columnspan=2,sticky='w',pady=(4,12))
    vars_=[tk.StringVar() for _ in range(4)]
    widgets=[]
    def browse(i):
        path=(filedialog.askopenfilename(parent=root,title='ZIP auswählen / Select ZIP',filetypes=[('ZIP','*.zip *.ZIP'),('All files','*.*')])
              if i<2 else filedialog.askdirectory(parent=root,title='Ordner auswählen / Select folder'))
        if path: vars_[i].set(path)
    def field(i,row,label):
        ttk.Label(f,text=label).grid(row=row,column=0,columnspan=2,sticky='w',pady=(8,3))
        e=ttk.Entry(f,textvariable=vars_[i]); e.grid(row=row+1,column=0,sticky='ew',padx=(0,8))
        b=ttk.Button(f,text='Browse / Auswahl',command=lambda:browse(i)); b.grid(row=row+1,column=1,sticky='ew'); widgets.extend([e,b])
    field(0,2,'01   Original InfeKt-FM1 1.19.8 installer ZIP (not firmware file)')
    field(1,4,'02   RTAL USER 128 ZIP — from sd_card_content/')
    field(2,6,'03   PC output & backup folder / Ausgabe- und Sicherungsordner (PC)')
    field(3,8,'04   Optional: SD card root / SD-Kartenlaufwerk (e.g. E:\\)')
    replace=tk.BooleanVar(value=False); consent=tk.BooleanVar(value=False)
    c=ttk.Checkbutton(f,text='Allow replacing differing SD files after backup / Ersetzen nach Sicherung erlauben',variable=replace); c.grid(row=10,column=0,columnspan=2,sticky='w',pady=(9,2)); widgets.append(c)
    c=ttk.Checkbutton(f,text='Authorized local use only / Rechte zur lokalen Nutzung liegen vor',variable=consent); c.grid(row=11,column=0,columnspan=2,sticky='w'); widgets.append(c)
    ttk.Label(f,text='No FM-1 flashing, no MIDI access. / Kein Flashen und kein MIDI-Zugriff.',foreground='#79d9ee').grid(row=12,column=0,columnspan=2,sticky='w',pady=(6,6))
    bar=ttk.Frame(f); bar.grid(row=13,column=0,columnspan=2,sticky='ew',pady=(3,8))
    ttk.Button(bar,text='Official InfeKt download',command=lambda:webbrowser.open(engine.DOWNLOAD)).pack(side='left')
    ttk.Button(bar,text='RTAL USER download',command=lambda:webbrowser.open('https://github.com/RealTimeAudioLab/RTAL-EAI-019-ERREGER-Synthesizer/tree/main/sd_card_content')).pack(side='left',padx=8)
    status=tk.StringVar(value='READY / Bereit')
    ttk.Label(f,textvariable=status,font=('Segoe UI',10,'bold')).grid(row=14,column=0,columnspan=2,sticky='w',pady=(0,4))
    log=tk.Text(f,height=10,bg='#091723',fg='#d6ecf5',insertbackground='white',font=('Consolas',10),wrap='word',state='disabled')
    log.grid(row=15,column=0,columnspan=2,sticky='nsew')
    messages=queue.Queue(); busy=False
    def append(text):
        log.configure(state='normal'); log.insert('end',str(text)+'\n'); log.see('end'); log.configure(state='disabled')
    def set_busy(value):
        nonlocal busy
        busy=value
        for w in widgets: w.configure(state='disabled' if value else 'normal')
    def start():
        if busy:return
        a,u,o,s=[v.get().strip() for v in vars_]
        if not (a and u and o and consent.get()):
            messagebox.showwarning('Inputs required / Eingaben fehlen','Select both ZIP files and a PC output folder, and confirm authorized local use.\nBeide ZIPs und PC-Zielordner auswählen und lokale Nutzungsrechte bestätigen.',parent=root); return
        if not Path(a).is_file() or not Path(u).is_file() or not Path(o).is_dir() or (s and not Path(s).is_dir()):
            messagebox.showerror('Invalid paths','Check selected files and folders / Pfade prüfen.',parent=root); return
        rep=replace.get()
        if s and not messagebox.askyesno('SD installation / Installation',f'Target / Ziel: {s}\n\nOnly RTAL_ERREGER files are written; other files retained. Existing differing presets may be replaced ONLY if enabled above. Backup is stored in PC output folder. Do not remove card during build.\n\nNur RTAL_ERREGER-Dateien werden geschrieben; bestehende abweichende Dateien nur bei aktivierter Option ersetzt. Sicherung im PC-Zielordner. Karte nicht entfernen.\n\nContinue / Fortfahren?',parent=root):return
        set_busy(True); status.set('BUILDING / Verarbeitung'); append('--- V1.0.0 FINAL ---')
        def worker():
            out=None
            try:
                if s:engine.validate_install_paths(s,o)
                files,notes=engine.prepare(a,u,lambda x:messages.put(('log',x)))
                out=engine.make_output(o,files,notes); messages.put(('log',f'BUILD OK: {out}'))
                if s:engine.install_sd(s,files,o,rep,lambda x:messages.put(('log',x)))
                messages.put(('done',str(out)))
            except Exception as exc:
                messages.put(('error',f'{exc}\n'+(f'Local build remains / Lokales Paket erhalten: {out}' if out else 'No build completed / Kein fertiges Paket.')))
        threading.Thread(target=worker,daemon=True).start()
    button=ttk.Button(bar,text='BUILD SD CARD',style='Build.TButton',command=start); button.pack(side='right'); widgets.append(button)
    def poll():
        try:
            while True:
                kind,msg=messages.get_nowait(); append(msg)
                if kind in ('done','error'):
                    set_busy(False); status.set('COMPLETE / Fertig' if kind=='done' else 'ERROR / Fehler')
                    if kind=='done':messagebox.showinfo('Build complete / Fertig',f'Output / Ausgabe:\n{msg}',parent=root)
                    else:messagebox.showerror('Build or SD installation failed',msg,parent=root)
        except queue.Empty:pass
        root.after(100,poll)
    def close():
        if busy:messagebox.showinfo('Processing / Verarbeitung','Do not close during processing. / Nicht während der Verarbeitung schließen.',parent=root)
        else:root.destroy()
    root.protocol('WM_DELETE_WINDOW',close); root.after(100,poll); root.mainloop()

if __name__=='__main__':run()
