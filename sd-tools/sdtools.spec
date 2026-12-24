# PyInstaller spec for SDTOOLS.EXE: one file, no console. mkzip.py runs it. The exe looks for files/ and
# downloads/ in the folder it is in.

analysis = Analysis([os.path.join(SPECPATH, "sdtools.py")])
archive = PYZ(analysis.pure)
exe = EXE(archive, analysis.scripts, analysis.binaries, analysis.datas, [],
          name="SDTOOLS", console=False, upx=False)
