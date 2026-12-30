#!/usr/bin/env python3
"""Boundary / valid / invalid tests.  usage: python3 run_tests.py ./dscan [--feed]"""
import subprocess, sys, re, tempfile

# (id, input, number of errors expected, token kinds expected)
CORE = [
 ("B01","GOTO 0.0 0.0",0,"GOTO DECIMAL DECIMAL"),
 ("B02","GOTO 90.0 180.0",0,"GOTO DECIMAL DECIMAL"),
 ("B03","GOTO -90.0 -180.0",0,"GOTO DECIMAL DECIMAL"),
 ("B04","time <= 00:00",0,"IDENTIFIER RELOP TIME"),
 ("B05","time <= 23:59",0,"IDENTIFIER RELOP TIME"),
 ("B06","ALT 0",0,"ALT INTEGER"),
 ("B07","ALT 120",0,"ALT INTEGER"),
 ("I01","time <= 24:00",1,"IDENTIFIER RELOP"),
 ("I02","time <= 12:60",1,"IDENTIFIER RELOP"),
 ("I03","ALT 121",1,"ALT"),
 ("I04","GOTO 90.1 0.0",1,"GOTO DECIMAL"),
 ("I05","GOTO 0.0 180.1",1,"GOTO DECIMAL"),
 ("I06","time <= 25:61",1,"IDENTIFIER RELOP"),
 ("I07",'LOG "Battery low ;',1,"LOG SEMI"),
 ("I08","battery >= 40 $ wind < 25",1,"IDENTIFIER RELOP INTEGER IDENTIFIER RELOP INTEGER"),
 ("V01","< <= > >= == !=",0,"RELOP RELOP RELOP RELOP RELOP RELOP"),
 ("V02","IF IFX if med_run",0,"IF IDENTIFIER IDENTIFIER IDENTIFIER"),
 ("V03","LAND ; # note\n// note\nRETURN ;",0,"LAND SEMI RETURN SEMI"),
]
FEED = [
 ("F01","3F9A1C07B2D4E86A",0,"SERIAL"),
 ("F02","NFZ-TN-0421",0,"ZONE"),
 ("F03","2026-11-20T14:30:00Z",0,"TIMESTAMP"),
 ("F04","2026-11-20T14:30:00+05:30",0,"TIMESTAMP"),
 ("F05","3F9A1C07B2D4E86",1,""),
 ("F06","3F9A1C07B2D4E86A1",1,""),
 ("F07","NFZ-TN-42",1,""),
 ("F08","2026-13-20T14:30:00Z",1,""),
 ("F09","2026-11-20T24:00:00Z",1,""),
 ("F10","F3A91C07B2D4E86",1,""),
]
exe = sys.argv[1]
tests = CORE + (FEED if "--feed" in sys.argv else [])
passed = 0
for tid, text, nerr, kinds in tests:
    with tempfile.NamedTemporaryFile("w", suffix=".ds", delete=False) as f:
        f.write(text + "\n")
    out = subprocess.run([exe, f.name], capture_output=True, text=True).stdout
    got = re.findall(r"^line \d+\s+([A-Z]+)\s", out, re.M) or \
          [k for k in re.findall(r"^\d+ ([A-Z]+) ", out, re.M)]
    errs = int(re.search(r"errors=(\d+)", out).group(1))
    ok = errs == nerr and " ".join(got) == kinds
    passed += ok
    shown = text.replace("\n", " | ")
    print(f"{tid}  {'PASS' if ok else 'FAIL'}  errors={errs}  {shown}")
    if not ok:
        print("     got:", got)
print(f"\n{passed}/{len(tests)} tests passed")
