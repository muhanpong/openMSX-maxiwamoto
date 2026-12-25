# Switch 2: Tcl's Makefile builds and installs the library without tclsh,
# which can't be linked there.
import sys

path = sys.argv[1]
with open(path) as f:
	lines = f.readlines()
out = []
for line in lines:
	if line.startswith('binaries:'):
		line = 'binaries: ${LIB_FILE}\n'
	elif 'INSTALL_PROGRAM) ${TCL_EXE}' in line:
		continue
	out.append(line)
with open(path, 'w') as f:
	f.writelines(out)
