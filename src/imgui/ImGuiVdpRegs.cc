#include "ImGuiVdpRegs.hh"

#include "ImGuiCpp.hh"
#include "ImGuiUtils.hh"
#include "ImGuiVDPUtils.hh"
#include "VDPRegisterViewer.hh"

#include "VDP.hh"

#include "strCat.hh"
#include "xrange.hh"
#include "zstring_view.hh"

#include "imgui.h"

#include <array>

namespace openmsx {

void ImGuiVdpRegs::save(ImGuiTextBuffer& buf)
{
	savePersistent(buf, *this, persistentElements);
}

void ImGuiVdpRegs::loadLine(std::string_view name, zstring_view value)
{
	loadOnePersistent(name, value, *this, persistentElements);
}

static zstring_view modeName(uint32_t v)
{
	// NOTE: bits M1 and M2 are swapped!!
	static constexpr std::array<zstring_view, 32> modeNames = {
		"Graphic 1 (screen 1)", // 0
		"Multicolor (screen 3)", // 2
		"Text 1 (screen 0, width 40)", // 1
		"3 - invalid", // 3

		"Graphic 2 (screen 2)", // 4
		"Multicolor-Q", // 6
		"Text 1-Q", // 5
		"7 - invalid", // 7

		"Graphic 3 (screen 4)", // 8
		"10 - invalid", // 10
		"Text 2 (screen 0, width 80)", // 9
		"11 - invalid", // 11

		"Graphic 4 (screen 5)", // 12
		"14 - invalid", // 14
		"13 - invalid", // 13
		"15 - invalid", // 15

		"Graphic 5 (screen 6)", // 16
		"18 - invalid", // 18
		"17 - invalid", // 17
		"19 - invalid", // 19

		"Graphic 6 (screen 7)", // 20
		"22 - invalid", // 22
		"21 - invalid", // 21
		"23 - invalid", // 23

		"24 - invalid", // 24
		"26 - invalid", // 26
		"25 - invalid", // 25
		"27 - invalid", // 27

		"Graphic 7 (screen 8)", // 28
		"30 - invalid", // 30
		"29 - invalid", // 29
		"31 - invalid", // 31
	};
	assert(v < 32);
	return modeNames[v];
}

using RD = RegisterDescription;
static constexpr auto registerDescriptions = std::array{
	RD{{" 0 ", "DG ", "IE2", "IE1", "M5 ", "M4 ", "M3 ", " 0 "}, "Mode register 0"}, // R#0
	RD{{" 0 ", "BL ", "IE0", "M1 ", "M2 ", " 0 ", "SI ", "MAG"}, "Mode register 1"}, // R#1
	RD{{" 0 ", "A16", "A15", "A14", "A13", "A12", "A11", "A10"}, "Pattern name table base address register"}, // R#2
	RD{{"A13", "A12", "A11", "A10", "A9 ", "A8 ", "A7 ", "A6 "}, "Color table base address register low"}, // R#3
	RD{{" 0 ", " 0 ", "A16", "A15", "A14", "A13", "A12", "A11"}, "Pattern generator table base address register"}, // R#4
	RD{{"A14", "A13", "A12", "A11", "A10", "A9 ", "A8 ", "A7 "}, "Sprite attribute table base address register low"}, // R#5
	RD{{" 0 ", " 0 ", "A16", "A15", "A14", "A13", "A12", "A11"}, "Sprite pattern generator table base address register"}, // R#6
	RD{{"TC3", "TC2", "TC1", "TC0", "BD3", "BD2", "BD1", "BD0"}, "Text color/Back drop color register"}, // R#7

	RD{{"MS ", "LP ", "TP ", "CB ", "VR ", " 0 ", "SPD", "BW "}, "Mode register 2"}, // R#8
	RD{{"LN ", " 0 ", "S1 ", "S2 ", "IL ", "EO ", "*NT", "DC "}, "Mode register 3"}, // R#9
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "A16", "A15", "A14"}, "Color table base address register high"}, // R#10
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "A16", "A15"}, "Sprite attribute table base address register high"}, // R#11
	RD{{"T23", "T22", "T21", "T20", "BC3", "BC2", "BC1", "BC0"}, "Text color/Back color register"}, // R#12
	RD{{"ON3", "ON2", "ON1", "ON0", "OF3", "OF2", "OF1", "OF0"}, "Blinking period register"}, // R#13
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "A16", "A15", "A14"}, "VRAM Access base address register"}, // R#14
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", "S3 ", "S2 ", "S1 ", "S0 "}, "Status register pointer"}, // R#15

	RD{{" 0 ", " 0 ", " 0 ", " 0 ", "C3 ", "C2 ", "C1 ", "C0 "}, "Color palette address register"}, // R#16
	RD{{"AII", " 0 ", "RS5", "RS4", "RS3", "RS2", "RS1", "RS0"}, "Control register pointer"}, // R#17
	RD{{"V3 ", "V2 ", "V1 ", "V0 ", "H3 ", "H2 ", "H1 ", "H0 "}, "Display adjust register"}, // R#18
	RD{{"IL7", "IL6", "IL5", "IL4", "IL3", "IL2", "IL1", "IL0"}, "Interrupt line register"}, // R#19
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 0 "}, "Color burst register 1"}, // R#20
	RD{{" 0 ", " 0 ", " 1 ", " 1 ", " 1 ", " 0 ", " 1 ", " 1 "}, "Color burst register 2"}, // R#21
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 1 ", " 0 ", " 1 "}, "Color burst register 3"}, // R#22
	RD{{"DO7", "DO6", "DO5", "DO4", "DO3", "DO2", "DO1", "DO0"}, "Display offset register"}, // R#23

	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#24
	RD{{" 0 ", "CMD", "VDS", "YAE", "YJK", "WTE", "MSK", "SP2"}, "V9958 control register"}, // R#25
	RD{{" 0 ", " 0 ", "HO8", "HO7", "HO6", "HO5", "HO4", "HO3"}, "Horizontal scroll register high"}, // R#26
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "HO2", "HO1", "HO0"}, "Horizontal scroll register low"}, // R#27
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#28
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#29
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#30
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#31

	RD{{"SX7", "SX6", "SX5", "SX4", "SX3", "SX2", "SX1", "SX0"}, "Source X low register"}, // R#32
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "SX8"}, "Source X high register"}, // R#33
	RD{{"SY7", "SY6", "SY5", "SY4", "SY3", "SY2", "SY1", "SY0"}, "Source Y low register"}, // R#34
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "SY9", "SY8"}, "Source Y high register"}, // R#35
	RD{{"DX7", "DX6", "DX5", "DX4", "DX3", "DX2", "DX1", "DX0"}, "Destination X low register"}, // R#36
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "DX8"}, "Destination X high register"}, // R#37
	RD{{"DY7", "DY6", "DY5", "DY4", "DY3", "DY2", "DY1", "DY0"}, "Destination Y low register"}, // R#38
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "DY9", "DY8"}, "Destination Y high register"}, // R#39

	RD{{"NX7", "NX6", "NX5", "NX4", "NX3", "NX2", "NX1", "NX0"}, "Number of dots X low register"}, // R#40
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "NX8"}, "Number of dots X high register"}, // R#41
	RD{{"NY7", "NY6", "NY5", "NY4", "NY3", "NY2", "NY1", "NY0"}, "Number of dots Y low register"}, // R#42
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "NY9", "NY8"}, "Number of dots Y high register"}, // R#43
	RD{{"CH3", "CH2", "CH1", "CH0", "CL3", "CL2", "CL1", "CL0"}, "Color register"}, // R#44
	RD{{" 0 ", "MXC", "MXD", "MXS", "DIY", "DIX", "EQ ", "MAJ"}, "Argument register"}, // R#45
	RD{{"CM3", "CM2", "CM1", "CM0", "LO3", "LO2", "LO1", "LO0"}, "Command register"}, // R#46
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#47

	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#48
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#49
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#50
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#51
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#52
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#53
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#54
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#55

	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#56
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#57
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#58
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#59
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#60
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#61
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#62
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#63

	// We put info on the status registers in the same table as the normal VDP registers,
	// (as-if they were registers R#64-R73, but that's nonsense of course)
	RD{{" F ", "5S ", " C ", "FS4", "FS3", "FS2", "FS1", "FS0"}, "Status register 0"}, // S#0
	RD{{"FL ", "LPS", "ID4", "ID3", "ID2", "ID1", "ID0", "FH "}, "Status register 1"}, // S#1
	RD{{"TR ", "VR ", "HR ", "BD ", " 1 ", " 1 ", "EO ", "CE "}, "Status register 2"}, // S#2
	RD{{"X7 ", "X6 ", "X5 ", "X4 ", "X3 ", "X2 ", "X1 ", "X0 "}, "Column register low"}, // S#3
	RD{{" 1 ", " 1 ", " 1 ", " 1 ", " 1 ", " 1 ", " 1 ", "X8 "}, "Column register high"}, // S#4
	RD{{"Y7 ", "Y6 ", "Y5 ", "Y4 ", "Y3 ", "Y2 ", "Y1 ", "Y0 "}, "Row register low"}, // S#5
	RD{{" 1 ", " 1 ", " 1 ", " 1 ", " 1 ", " 1 ", "EO ", "Y8 "}, "Row register high"}, // S#6
	RD{{"C7 ", "C6 ", "C5 ", "C4 ", "C3 ", "C2 ", "C1 ", "C0 "}, "Color register"}, // S#7

	RD{{"BX7", "BX6", "BX5", "BX4", "BX3", "BX2", "BX1", "BX0"}, "Border X register low"}, // S#8
	RD{{" 1 ", " 1 ", " 1 ", " 1 ", " 1 ", " 1 ", " 1 ", "BX8"}, "Border X register high"}, // S#9
};

static constexpr auto registerDescriptionsV9968_Old = std::array{
	RD{{" 0 ", "DG ", "IE2", "IE1", "M5 ", "M4 ", "M3 ", " 0 "}, "Mode register 0"}, // R#0
	RD{{" 0 ", "BL ", "IE0", "M1 ", "M2 ", " 0 ", "SI ", "MAG"}, "Mode register 1"}, // R#1
	RD{{"A17", "A16", "A15", "A14", "A13", "A12", "A11", "A10"}, "Pattern name table base address register"}, // R#2
	RD{{"A13", "A12", "A11", "A10", "A9 ", "A8 ", "A7 ", "A6 "}, "Color table base address register low"}, // R#3
	RD{{" 0 ", "A17", "A16", "A15", "A14", "A13", "A12", "A11"}, "Pattern generator table base address register"}, // R#4
	RD{{"A14", "A13", "A12", "A11", "A10", "A9 ", "A8 ", "A7 "}, "Sprite attribute table base address register low"}, // R#5
	RD{{" 0 ", "A17", "A16", "A15", "A14", "A13", "A12", "A11"}, "Sprite pattern generator table base address register"}, // R#6
	RD{{"TC3", "TC2", "TC1", "TC0", "BD3", "BD2", "BD1", "BD0"}, "Text color/Back drop color register"}, // R#7

	RD{{"MS ", "LP ", "TP ", "CB ", "VR ", " 0 ", "SPD", "BW "}, "Mode register 2"}, // R#8
	RD{{"LN ", " 0 ", "S1 ", "S2 ", "IL ", "EO ", "*NT", "DC "}, "Mode register 3"}, // R#9
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", "A17", "A16", "A15", "A14"}, "Color table base address register high"}, // R#10
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "A17", "A16", "A15"}, "Sprite attribute table base address register high"}, // R#11
	RD{{"T23", "T22", "T21", "T20", "BC3", "BC2", "BC1", "BC0"}, "Text color/Back color register"}, // R#12
	RD{{"ON3", "ON2", "ON1", "ON0", "OF3", "OF2", "OF1", "OF0"}, "Blinking period register"}, // R#13
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", "A17", "A16", "A15", "A14"}, "VRAM Access base address register"}, // R#14
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", "S3 ", "S2 ", "S1 ", "S0 "}, "Status register pointer"}, // R#15

	RD{{"C7 ", "C6 ", "C5 ", "C4 ", "C3 ", "C2 ", "C1 ", "C0 "}, "Color palette address register"}, // R#16
	RD{{"AII", " 0 ", "RS5", "RS4", "RS3", "RS2", "RS1", "RS0"}, "Control register pointer"}, // R#17
	RD{{"V3 ", "V2 ", "V1 ", "V0 ", "H3 ", "H2 ", "H1 ", "H0 "}, "Display adjust register"}, // R#18
	RD{{"IL7", "IL6", "IL5", "IL4", "IL3", "IL2", "IL1", "IL0"}, "Interrupt line register"}, // R#19
	RD{{"S16", "EVR","ECOM","EPAL", "SP3","ILNS","SVNS", "HS "}, "Ext mode register 1"}, // R#20
	RD{{"CEIE","FIL", " 1 ", " 1 ", " 1 ", " 0 ", " 1 ", "FID"}, "Ext mode register 2"}, // R#21
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 1 ", " 0 ", " 1 "}, "Color burst register 3"}, // R#22
	RD{{"DO7", "DO6", "DO5", "DO4", "DO3", "DO2", "DO1", "DO0"}, "Display offset register"}, // R#23

	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#24
	RD{{" 0 ", "CMD", "VDS", "YAE", "YJK", "WTE", "MSK", "SP2"}, "V9958 control register"}, // R#25
	RD{{" 0 ", " 0 ", "HO8", "HO7", "HO6", "HO5", "HO4", "HO3"}, "Horizontal scroll register high"}, // R#26
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "HO2", "HO1", "HO0"}, "Horizontal scroll register low"}, // R#27
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#28
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#29
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#30
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#31

	RD{{"SX7", "SX6", "SX5", "SX4", "SX3", "SX2", "SX1", "SX0"}, "Source X low register"}, // R#32
	RD{{" 0 ", " 0 ", " 0 ", " 0 ","SX11","SX10", "SX9", "SX8"}, "Source X high register"}, // R#33
	RD{{"SY7", "SY6", "SY5", "SY4", "SY3", "SY2", "SY1", "SY0"}, "Source Y low register"}, // R#34
	RD{{" 0 ", " 0 ", " 0 ","SY12","SY11","SY10","SY9", "SY8"}, "Source Y high register"}, // R#35
	RD{{"DX7", "DX6", "DX5", "DX4", "DX3", "DX2", "DX1", "DX0"}, "Destination X low register"}, // R#36
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "DX8"}, "Destination X high register"}, // R#37
	RD{{"DY7", "DY6", "DY5", "DY4", "DY3", "DY2", "DY1", "DY0"}, "Destination Y low register"}, // R#38
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "DY10","DY9", "DY8"}, "Destination Y high register"}, // R#39

	RD{{"NX7", "NX6", "NX5", "NX4", "NX3", "NX2", "NX1", "NX0"}, "Number of dots X low register"}, // R#40
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ","NX10", "NX9", "NX8"}, "Number of dots X high register"}, // R#41
	RD{{"NY7", "NY6", "NY5", "NY4", "NY3", "NY2", "NY1", "NY0"}, "Number of dots Y low register"}, // R#42
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "NY10","NY9", "NY8"}, "Number of dots Y high register"}, // R#43
	RD{{"CH3", "CH2", "CH1", "CH0", "CL3", "CL2", "CL1", "CL0"}, "Color register"}, // R#44
	RD{{"FG4", "XHR", "MXD", "MXS", "DIY", "DIX", "EQ ", "MAJ"}, "Argument register"}, // R#45
	RD{{"CM3", "CM2", "CM1", "CM0", "LO3", "LO2", "LO1", "LO0"}, "Command register"}, // R#46
	RD{{"VX7", "VX6", "VX5", "VX4", "VX3", "VX2", "VX1", "VX0"}, ""}, // R#47

	RD{{"VX15","VX14","VX13","VX12","VX11","VX10","VX9", "VX8"}, ""}, // R#48
	RD{{"VY7", "VY6", "VY5", "VY4", "VY3", "VY2", "VY1", "VY0"}, ""}, // R#49
	RD{{"VY15","VY14","VY13","VY12","VY11","VY10","VY9", "VY8"}, ""}, // R#50
	RD{{"WSX7","WSX6","WSX5","WSX4","WSX3","WSX2","WSX1","WSX0"}, ""}, // R#51
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", "WSX8"}, ""}, // R#52
	RD{{"WSY7","WSY6","WSY5","WSY4","WSY3","WSY2","WSY1","WSY0"}, ""}, // R#53
	RD{{" - ", " - ", " - ", " - ", " - ","WSY10","WSY9","WSY8"}, ""}, // R#54
	RD{{"WEX7","WEX6","WEX5","WEX4","WEX3","WEX2","WEX1","WEX0"}, ""}, // R#55

	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", "WEX8"}, ""}, // R#56
	RD{{"WEY7","WEY6","WEY5","WEY4","WEY3","WEY2","WEY1","WEY0"}, ""}, // R#57
	RD{{" - ", " - ", " - ", " - ", " - ","WEY10","WEY9","WEY8"}, ""}, // R#58
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#59
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#60
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#61
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#62
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#63

	// We put info on the status registers in the same table as the normal VDP registers,
	// (as-if they were registers R#64-R73, but that's nonsense of course)
	RD{{" F ", "5S ", " C ", "FS4", "FS3", "FS2", "FS1", "FS0"}, "Status register 0"}, // S#0
	RD{{"FL ", "LPS", "ID4", "ID3", "ID2", "ID1", "ID0", "FH "}, "Status register 1"}, // S#1
	RD{{"TR ", "VR ", "HR ", "BD ", " 1 ", " 1 ", "EO ", "CE "}, "Status register 2"}, // S#2
	RD{{"X7 ", "X6 ", "X5 ", "X4 ", "X3 ", "X2 ", "X1 ", "X0 "}, "Column register low"}, // S#3
	RD{{" 1 ", " 1 ", " 1 ", " 1 ", " 1 ", " 1 ", " 1 ", "X8 "}, "Column register high"}, // S#4
	RD{{"Y7 ", "Y6 ", "Y5 ", "Y4 ", "Y3 ", "Y2 ", "Y1 ", "Y0 "}, "Row register low"}, // S#5
	RD{{" 1 ", " 1 ", " 1 ", " 1 ", " 1 ", " 1 ", "EO ", "Y8 "}, "Row register high"}, // S#6
	RD{{"C7 ", "C6 ", "C5 ", "C4 ", "C3 ", "C2 ", "C1 ", "C0 "}, "Color register"}, // S#7

	RD{{"BX7", "BX6", "BX5", "BX4", "BX3", "BX2", "BX1", "BX0"}, "Border X register low"}, // S#8
	RD{{" 1 ", " 1 ", " 1 ", " 1 ", " 1 ", " 1 ", " 1 ", "BX8"}, "Border X register high"}, // S#9
};

static constexpr auto registerDescriptionsV9968_New = std::array{
	RD{{" 0 ", "DG ", "IE2", "IE1", "M5 ", "M4 ", "M3 ", " 0 "}, "Mode register 0"}, // R#0
	RD{{" 0 ", "BL ", "IE0", "M1 ", "M2 ", " 0 ", "SI ", "MAG"}, "Mode register 1"}, // R#1
	RD{{"A17", "A16", "A15", "A14", "A13", "A12", "A11", "A10"}, "Pattern name table base address register"}, // R#2
	RD{{"A13", "A12", "A11", "A10", "A9 ", "A8 ", "A7 ", "A6 "}, "Color table base address register low"}, // R#3
	RD{{" 0 ", "A17", "A16", "A15", "A14", "A13", "A12", "A11"}, "Pattern generator table base address register"}, // R#4
	RD{{"A14", "A13", "A12", "A11", "A10", "A9 ", "A8 ", "A7 "}, "Sprite attribute table base address register low"}, // R#5
	RD{{" 0 ", "A17", "A16", "A15", "A14", "A13", "A12", "A11"}, "Sprite pattern generator table base address register"}, // R#6
	RD{{"TC3", "TC2", "TC1", "TC0", "BD3", "BD2", "BD1", "BD0"}, "Text color/Back drop color register"}, // R#7

	RD{{"MS ", "LP ", "TP ", "CB ", "VR ", " 0 ", "SPD", "BW "}, "Mode register 2"}, // R#8
	RD{{"LN ", " 0 ", "S1 ", "S2 ", "IL ", "EO ", "*NT", "DC "}, "Mode register 3"}, // R#9
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", "A17", "A16", "A15", "A14"}, "Color table base address register high"}, // R#10
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "A17", "A16", "A15"}, "Sprite attribute table base address register high"}, // R#11
	RD{{"T23", "T22", "T21", "T20", "BC3", "BC2", "BC1", "BC0"}, "Text color/Back color register"}, // R#12
	RD{{"ON3", "ON2", "ON1", "ON0", "OF3", "OF2", "OF1", "OF0"}, "Blinking period register"}, // R#13
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", "A17", "A16", "A15", "A14"}, "VRAM Access base address register"}, // R#14
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", "S3 ", "S2 ", "S1 ", "S0 "}, "Status register pointer"}, // R#15

	RD{{"C7 ", "C6 ", "C5 ", "C4 ", "C3 ", "C2 ", "C1 ", "C0 "}, "Color palette address register"}, // R#16
	RD{{"AII", " 0 ", "RS5", "RS4", "RS3", "RS2", "RS1", "RS0"}, "Control register pointer"}, // R#17
	RD{{"V3 ", "V2 ", "V1 ", "V0 ", "H3 ", "H2 ", "H1 ", "H0 "}, "Display adjust register"}, // R#18
	RD{{"IL7", "IL6", "IL5", "IL4", "IL3", "IL2", "IL1", "IL0"}, "Interrupt line register"}, // R#19
	RD{{"S16", "CEIE","FIL","EPAL", "SP3","ILNS","SVNS", "HS "}, "Ext mode register 1"}, // R#20
	RD{{" 0 ", " 0 ", " 1 ", " 1 ", " 1 ", " 0 ", " 1 ", " 1 "}, "Color burst register 2"}, // R#21
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 1 ", " 0 ", " 1 "}, "Color burst register 3"}, // R#22
	RD{{"DO7", "DO6", "DO5", "DO4", "DO3", "DO2", "DO1", "DO0"}, "Display offset register"}, // R#23

	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#24
	RD{{" 0 ", "CMD", "VDS", "YAE", "YJK", "WTE", "MSK", "SP2"}, "V9958 control register"}, // R#25
	RD{{" 0 ", " 0 ", "HO8", "HO7", "HO6", "HO5", "HO4", "HO3"}, "Horizontal scroll register high"}, // R#26
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "HO2", "HO1", "HO0"}, "Horizontal scroll register low"}, // R#27
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", "CB3", "CB2", "CB1", "CB0"}, "CPU VRAM bank register"}, // R#28
	RD{{"SB3", "SB2", "SB1", "SB0", "BB3", "BB2", "BB1", "BB0"}, "Display VRAM bank register"}, // R#29
	RD{{"DB3", "DB2", "DB1", "DB0", "SB3", "SB2", "SB1", "SB0"}, "Command VRAM bank register"}, // R#30
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#31

	RD{{"SX7", "SX6", "SX5", "SX4", "SX3", "SX2", "SX1", "SX0"}, "Source X low register"}, // R#32
	RD{{" 0 ", " 0 ", " 0 ", " 0 ","SX11","SX10", "SX9", "SX8"}, "Source X high register"}, // R#33
	RD{{"SY7", "SY6", "SY5", "SY4", "SY3", "SY2", "SY1", "SY0"}, "Source Y low register"}, // R#34
	RD{{" 0 ", " 0 ", " 0 ","SY12","SY11","SY10","SY9", "SY8"}, "Source Y high register"}, // R#35
	RD{{"DX7", "DX6", "DX5", "DX4", "DX3", "DX2", "DX1", "DX0"}, "Destination X low register"}, // R#36
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "DX8"}, "Destination X high register"}, // R#37
	RD{{"DY7", "DY6", "DY5", "DY4", "DY3", "DY2", "DY1", "DY0"}, "Destination Y low register"}, // R#38
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "DY10","DY9", "DY8"}, "Destination Y high register"}, // R#39

	RD{{"NX7", "NX6", "NX5", "NX4", "NX3", "NX2", "NX1", "NX0"}, "Number of dots X low register"}, // R#40
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ","NX10", "NX9", "NX8"}, "Number of dots X high register"}, // R#41
	RD{{"NY7", "NY6", "NY5", "NY4", "NY3", "NY2", "NY1", "NY0"}, "Number of dots Y low register"}, // R#42
	RD{{" 0 ", " 0 ", " 0 ", " 0 ", " 0 ", "NY10","NY9", "NY8"}, "Number of dots Y high register"}, // R#43
	RD{{"CH3", "CH2", "CH1", "CH0", "CL3", "CL2", "CL1", "CL0"}, "Color register"}, // R#44
	RD{{"FG4", "XHR", "MXD", "MXS", "DIY", "DIX", "EQ ", "MAJ"}, "Argument register"}, // R#45
	RD{{"CM3", "CM2", "CM1", "CM0", "LO3", "LO2", "LO1", "LO0"}, "Command register"}, // R#46
	RD{{"VX7", "VX6", "VX5", "VX4", "VX3", "VX2", "VX1", "VX0"}, ""}, // R#47

	RD{{"VX15","VX14","VX13","VX12","VX11","VX10","VX9", "VX8"}, ""}, // R#48
	RD{{"VY7", "VY6", "VY5", "VY4", "VY3", "VY2", "VY1", "VY0"}, ""}, // R#49
	RD{{"VY15","VY14","VY13","VY12","VY11","VY10","VY9", "VY8"}, ""}, // R#50
	RD{{"WSX7","WSX6","WSX5","WSX4","WSX3","WSX2","WSX1","WSX0"}, ""}, // R#51
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", "WSX8"}, ""}, // R#52
	RD{{"WSY7","WSY6","WSY5","WSY4","WSY3","WSY2","WSY1","WSY0"}, ""}, // R#53
	RD{{" - ", " - ", " - ", " - ", " - ","WSY10","WSY9","WSY8"}, ""}, // R#54
	RD{{"WEX7","WEX6","WEX5","WEX4","WEX3","WEX2","WEX1","WEX0"}, ""}, // R#55

	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", "WEX8"}, ""}, // R#56
	RD{{"WEY7","WEY6","WEY5","WEY4","WEY3","WEY2","WEY1","WEY0"}, ""}, // R#57
	RD{{" - ", " - ", " - ", " - ", " - ","WEY10","WEY9","WEY8"}, ""}, // R#58
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#59
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#60
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#61
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#62
	RD{{" - ", " - ", " - ", " - ", " - ", " - ", " - ", " - "}, ""}, // R#63

	// We put info on the status registers in the same table as the normal VDP registers,
	// (as-if they were registers R#64-R73, but that's nonsense of course)
	RD{{" F ", "5S ", " C ", "FS4", "FS3", "FS2", "FS1", "FS0"}, "Status register 0"}, // S#0
	RD{{"FL ", "LPS", "ID4", "ID3", "ID2", "ID1", "ID0", "FH "}, "Status register 1"}, // S#1
	RD{{"TR ", "VR ", "HR ", "BD ", " 1 ", " 1 ", "EO ", "CE "}, "Status register 2"}, // S#2
	RD{{"X7 ", "X6 ", "X5 ", "X4 ", "X3 ", "X2 ", "X1 ", "X0 "}, "Column register low"}, // S#3
	RD{{" 1 ", " 1 ", " 1 ", " 1 ", " 1 ", " 1 ", " 1 ", "X8 "}, "Column register high"}, // S#4
	RD{{"Y7 ", "Y6 ", "Y5 ", "Y4 ", "Y3 ", "Y2 ", "Y1 ", "Y0 "}, "Row register low"}, // S#5
	RD{{" 1 ", " 1 ", " 1 ", " 1 ", " 1 ", " 1 ", "EO ", "Y8 "}, "Row register high"}, // S#6
	RD{{"C7 ", "C6 ", "C5 ", "C4 ", "C3 ", "C2 ", "C1 ", "C0 "}, "Color register"}, // S#7

	RD{{"BX7", "BX6", "BX5", "BX4", "BX3", "BX2", "BX1", "BX0"}, "Border X register low"}, // S#8
	RD{{" 1 ", " 1 ", " 1 ", " 1 ", " 1 ", " 1 ", " 1 ", "BX8"}, "Border X register high"}, // S#9
};

// The registers of the MSX VDP (see VDPRegisterViewer.hh).
struct MSXVDPRegisters {
	MSXVDPRegisters(VDP& vdp_, EmuTime time_)
		: vdp(vdp_), time(time_)
	{
		for (auto reg : xrange(64)) {
			values[reg] = vdp.peekRegister(reg, time);
		}
		for (auto reg : xrange(uint8_t(10))) {
			values[reg + 64] = vdp.peekStatusReg(reg, time);
		}
	}
	void write(uint8_t reg, uint8_t value) const { vdp.changeRegister(reg, value, time); }

	[[nodiscard]] uint8_t getMode() const { return uint8_t(((values[1] & 0x18) >> 3) | ((values[0] & 0x0E) << 1)); }
	[[nodiscard]] bool isText2Mode() const { return getMode() == 0b01010; } // Note: M1 and M2 swapped!
	[[nodiscard]] bool isGraph23Mode() const { return getMode() == one_of(0b00100, 0b01000); }
	[[nodiscard]] bool isSprite2Mode() const { return getMode() == one_of(0b01000, 0b01100, 0b10000, 0b10100, 0b11100); }
	[[nodiscard]] bool isBitmapMode() const { return getMode() >= 0x0C; }
	[[nodiscard]] bool isPlanarMode() const { return (getMode() & 0x14) == 0x14; }

	VDP& vdp;
	EmuTime time;
	std::array<uint8_t, 64 + 10> values; // R#0-R#63, followed by S#0-S#9
};

using Regs = MSXVDPRegisters;
using S = RegSubFunction;
using R = RegFunction<Regs>;
using namespace std::literals;
static TemporaryString noExplanation(uint32_t) { return TemporaryString{}; }
static TemporaryString spacing(uint32_t) { return TemporaryString("\n"); }

// Which VDPs show an explanation item.
static constexpr uint8_t VER_V9958     = 0x01; // also TMS99x8 and V9938
static constexpr uint8_t VER_V9968_OLD = 0x02;
static constexpr uint8_t VER_V9968_NEW = 0x04;
static constexpr uint8_t VER_V9968     = VER_V9968_OLD | VER_V9968_NEW;
static constexpr uint8_t VER_ALL       = VER_V9958 | VER_V9968;
struct VersionedFunction {
	uint8_t versions;
	R function;
};
using V = VersionedFunction;

static constexpr auto versionedFunctions = std::array{
	// mode registers
	V{VER_ALL, R{{S{0, 0}}, "", [](uint32_t) { return TemporaryString("screen: "); }}},

	V{VER_ALL, R{{S{1, 0x40}}, "screen display enable/disable",
	  [](uint32_t v) { return TemporaryString(v ? "enabled" : "disabled"); }}},

	V{VER_ALL, R{{S{0, 0}}, "", [](uint32_t) { return TemporaryString(", "); }}},

	V{VER_ALL, R{{S{1, 0x18}, S{0, 0x0E}}, "display mode",
	  [](uint32_t v) { return TemporaryString(modeName(v)); }}},

	V{VER_ALL, R{{S{9, 0}}, "", [](uint32_t) { return TemporaryString(", "); }}},

	V{VER_ALL, R{{S{9, 0x02}}, "select PAL or NTSC",
	  [](uint32_t v) { return TemporaryString(v ? "PAL (50Hz)" : "NTSC (60Hz)"); }}},

	V{VER_ALL, R{{S{0, 0}}, "", [](uint32_t) { return TemporaryString("\n"); }}},


	V{VER_ALL, R{{S{9, 0x80}}, "select 192 or 212 lines",
	  [](uint32_t v) { return TemporaryString(v ? "212 lines" : "192 lines"); }}},

	V{VER_ALL, R{{S{9, 0}}, "", [](uint32_t) { return TemporaryString(", "); }}},

	V{VER_ALL, R{{S{9, 0x08}}, "interlace enable/disable",
	  [](uint32_t v) { return TemporaryString(v ? "interlaced" : "non-interlaced"); }}},

	V{VER_ALL, R{{S{9, 0}}, "", [](uint32_t) { return TemporaryString(", "); }}},

	V{VER_ALL, R{{S{9, 0x04}}, "alternate odd/even pages enable/disable",
	  [](uint32_t v) { return tmpStrCat(v ? ""sv : "do not"sv, " alternate odd/even pages\n"); }}},


	V{VER_ALL, R{{S{1, 0}}, "", [](uint32_t) { return TemporaryString("sprites: "); }}},

	V{VER_ALL, R{{S{8, 0x02}}, "sprite enable/disable",
	  [](uint32_t v) { return TemporaryString(v ? "disabled" : "enabled"); }}},

	V{VER_ALL, R{{S{8, 0}}, "", [](uint32_t) { return TemporaryString(", "); }}},

	V{VER_ALL, R{{S{1, 0x02}}, "sprite size, 8x8 or 16x16",
	  [](uint32_t v) { return tmpStrCat("size=", v ? "16x16"sv : "8x8"sv); }}},

	V{VER_ALL, R{{S{1, 0}}, "", [](uint32_t) { return TemporaryString(", "); }}},

	V{VER_ALL, R{{S{1, 0x01}}, "sprite magnification enable/disable",
	  [](uint32_t v) { return TemporaryString(v ? "magnified\n" : "not-magnified\n"); }}},


	V{VER_ALL, R{{S{8, 0x20}}, "color 0 transparent or not",
	  [](uint32_t v) { return tmpStrCat("color 0 is ", v ? "a regular color\n"sv : "transparent\n"sv); }}},


	V{VER_ALL, R{{S{1, 0x20}}, "V-Blank interrupt enable/disable",
	  [](uint32_t v) { return tmpStrCat("V-Blank-IRQ: ", v ? "enabled"sv : "disabled"sv); }}},

	V{VER_ALL, R{{S{1, 0}}, "", [](uint32_t) { return TemporaryString(", "); }}},

	V{VER_ALL, R{{S{0, 0x10}}, "line interrupt enable/disable",
	  [](uint32_t v) { return tmpStrCat("line-IRQ: ", v ? "enabled"sv : "disabled"sv, '\n'); }}},


	V{VER_ALL, R{{S{0, 0x40}}, "digitize", &noExplanation}},

	V{VER_ALL, R{{S{0, 0x20}}, "light pen interrupt enable", &noExplanation}},

	V{VER_ALL, R{{S{1, 0x04}}, "fast blink mode", &noExplanation}},

	V{VER_ALL, R{{S{8, 0x80}}, "mouse", &noExplanation}},

	V{VER_ALL, R{{S{8, 0x40}}, "light pen", &noExplanation}},

	V{VER_ALL, R{{S{8, 0x10}}, "set color bus input/output", &noExplanation}},

	V{VER_ALL, R{{S{8, 0x08}}, "select VRAM type", &noExplanation}},

	V{VER_ALL, R{{S{8, 0x01}}, "select black&white output", &noExplanation}},

	V{VER_ALL, R{{S{9, 0x30}}, "simultaneous mode", &noExplanation}},

	V{VER_ALL, R{{S{9, 0x01}}, "set DLCLK input/output", &noExplanation}},

	V{VER_ALL, R{{S{0, 0}}, "", &spacing}},


	// Table base registers
	V{VER_V9958, R{{S{2, 0x7F}}, "name table address", [](uint32_t v, const Regs& regs) {
		if (regs.isText2Mode()) {
			v &= ~0x03;
		} else if (regs.isBitmapMode()) {
			v &= ~0x1F;
			if (regs.isPlanarMode()) {
				v *= 2;
			}
		}
		return tmpStrCat("name table:\t0x", hex_string<5>(v << 10), '\n');
	  }}},
	V{VER_V9968, R{{S{2, 0xFF}}, "name table address", [](uint32_t v, const Regs& regs) {
		if (regs.isText2Mode()) {
			v &= ~0x03;
		} else if (regs.isBitmapMode()) {
			v &= ~0x1F;
			if (regs.isPlanarMode()) {
				v *= 2;
			}
		}
		return tmpStrCat("name table:\t0x", hex_string<5>(v << 10), '\n');
	  }}},

	V{VER_V9958, R{{S{3, 0xFF}, S{10, 0x07}}, "color table address", [](uint32_t v, const Regs& regs) {
		if (regs.isText2Mode()) v &= ~0x07;
		if (regs.isGraph23Mode()) v &= ~0x7F;
		return tmpStrCat("color table:\t0x", hex_string<5>(v << 6), '\n');
	  }}},
	V{VER_V9968, R{{S{3, 0xFF}, S{10, 0x0F}}, "color table address", [](uint32_t v, const Regs& regs) {
		if (regs.isText2Mode()) v &= ~0x07;
		if (regs.isGraph23Mode()) v &= ~0x7F;
		return tmpStrCat("color table:\t0x", hex_string<5>(v << 6), '\n');
	  }}},

	V{VER_V9958, R{{S{4, 0x3F}}, "pattern table address", [](uint32_t v, const Regs& regs) {
		if (regs.isGraph23Mode()) v &= ~0x03;
		return tmpStrCat("pattern table:\t0x", hex_string<5>(v << 11), '\n');
	  }}},
	V{VER_V9968, R{{S{4, 0x7F}}, "pattern table address", [](uint32_t v, const Regs& regs) {
		if (regs.isGraph23Mode()) v &= ~0x03;
		return tmpStrCat("pattern table:\t0x", hex_string<5>(v << 11), '\n');
	  }}},

	V{VER_V9958, R{{S{5, 0xFF}, S{11, 0x03}}, "sprite attribute table address", [](uint32_t v, const Regs& regs) {
		if (regs.isSprite2Mode()) {
			v &= ~0x03; // note: '3' instead of '7' because we want to display 'addr + 512'
		}
		return tmpStrCat("sprite attribute table:\t0x", hex_string<5>(v << 7), '\n');
	  }}},
	V{VER_V9968, R{{S{5, 0xFF}, S{11, 0x07}}, "sprite attribute table address", [](uint32_t v, const Regs& regs) {
		if (regs.isSprite2Mode()) {
			v &= ~0x03; // note: '3' instead of '7' because we want to display 'addr + 512'
		}
		return tmpStrCat("sprite attribute table:\t0x", hex_string<5>(v << 7), '\n');
	  }}},

	V{VER_V9958, R{{S{6, 0x3F}}, "sprite pattern table address", [](uint32_t v) {
		return tmpStrCat("sprite pattern table:\t0x", hex_string<5>(v << 11), '\n');
	  }}},
	V{VER_V9968, R{{S{6, 0x7F}}, "sprite pattern table address", [](uint32_t v) {
		return tmpStrCat("sprite pattern table:\t0x", hex_string<5>(v << 11), '\n');
	  }}},

	V{VER_ALL, R{{S{2, 0}}, "", &spacing}},


	// Color registers
	V{VER_ALL, R{{S{13, 0}}, "", [](uint32_t) { return TemporaryString("text color:"); }}},

	V{VER_ALL, R{{S{7, 0xF0}}, "text color",
	  [](uint32_t v) { return tmpStrCat(" foreground=", v); }}},

	V{VER_ALL, R{{S{7, 0x0F}}, "background color",
	  [](uint32_t v) { return tmpStrCat(" background=", v, '\n'); }}},

	V{VER_ALL, R{{S{13, 0}}, "", [](uint32_t) { return TemporaryString("text blink color:"); }}},

	V{VER_ALL, R{{S{12, 0xF0}}, "text blink color",
	  [](uint32_t v) { return tmpStrCat(" foreground=", v); }}},

	V{VER_ALL, R{{S{12, 0x0F}}, "background blink color",
	  [](uint32_t v) { return tmpStrCat(" background=", v, '\n'); }}},

	V{VER_ALL, R{{S{13, 0}}, "", [](uint32_t) { return TemporaryString("blink period:"); }}},

	V{VER_ALL, R{{S{13, 0xF0}}, "blink period on",
	  [](uint32_t v) { return tmpStrCat(" on=", 10 * v); }}},

	V{VER_ALL, R{{S{13, 0x0F}}, "blink period off",
	  [](uint32_t v) { return tmpStrCat(" off=", 10 * v); }}},

	V{VER_ALL, R{{S{13, 0}}, "", [](uint32_t) { return TemporaryString(" frames\n"); }}},

	V{VER_V9968, R{{S{20, 0x01}}, "VDP command high speed mode", [](uint32_t v) { return tmpStrCat("command speed: ", v ? "high"sv : "normal"sv, '\n'); }}},
	V{VER_V9968, R{{S{20, 0x02}}, "sprite vertical position does not follow the scroll", [](uint32_t v) { return tmpStrCat("sprite vertical position: ", v ? "fixed"sv : "scrolled"sv, '\n'); }}},
	V{VER_V9968, R{{S{20, 0x04}}, "line interrupt position does not follow the scroll", [](uint32_t v) { return tmpStrCat("line interrupt position: ", v ? "fixed"sv : "scrolled"sv, '\n'); }}},
	V{VER_V9968, R{{S{20, 0x08}}, "sprite mode 3", [](uint32_t v) { return tmpStrCat("sprite mode: ", v ? "3"sv : "1/2"sv, '\n'); }}},
	V{VER_V9968, R{{S{20, 0x10}}, "extended palette", [](uint32_t v) { return tmpStrCat("palette: ", v ? "256 entries (5:5:5)"sv : "16 entries (3:3:3)"sv, '\n'); }}},
	V{VER_V9968_OLD, R{{S{20, 0x20}}, "extended commands", [](uint32_t v) { return tmpStrCat("extended commands: ", v ? "enabled"sv : "disabled"sv, '\n'); }}},
	V{VER_V9968_OLD, R{{S{20, 0x40}}, "VRAM size", [](uint32_t v) { return tmpStrCat("VRAM size: ", v ? "256kB"sv : "128kB"sv, '\n'); }}},
	V{VER_V9968, R{{S{20, 0x80}}, "16 sprites per line", [](uint32_t v) { return tmpStrCat("sprites per line: ", v ? "16"sv : "4/8"sv, '\n'); }}},
	V{VER_V9968_OLD, R{{S{21, 0x80}}, "command end interrupt enable", [](uint32_t v) { return tmpStrCat("command-end-IRQ: ", v ? "enabled"sv : "disabled"sv, '\n'); }}},
	V{VER_V9968_NEW, R{{S{20, 0x40}}, "command end interrupt enable", [](uint32_t v) { return tmpStrCat("command-end-IRQ: ", v ? "enabled"sv : "disabled"sv, '\n'); }}},
	V{VER_V9968_OLD, R{{S{21, 0x40}}, "flat interlace mode", [](uint32_t v) { return tmpStrCat("interlace: ", v ? "flat"sv : "interleaved"sv, '\n'); }}},
	V{VER_V9968_NEW, R{{S{20, 0x20}}, "flat interlace mode", [](uint32_t v) { return tmpStrCat("interlace: ", v ? "flat"sv : "interleaved"sv, '\n'); }}},
	V{VER_V9968_OLD, R{{S{21, 0x01}}, "fake chip ID", [](uint32_t v) { return tmpStrCat("chip ID: ", v ? "V9958"sv : "V9968"sv, '\n'); }}},
	V{VER_V9968_NEW, R{{S{21, 0x01}}, "V9958 compatible mode", [](uint32_t v) { return tmpStrCat("mode: ", v ? "V9958 compatible"sv : "V9968"sv, '\n'); }}},
	V{VER_ALL, R{{S{7, 0}}, "", &spacing}},


	// Display registers
	V{VER_ALL, R{{S{18, 0}}, "", [](uint32_t) { return TemporaryString("set-adjust:"); }}},

	V{VER_ALL, R{{S{18, 0x0F}}, "horizontal set-adjust",
	  [](uint32_t v) { return tmpStrCat(" horizontal=", int(v ^ 7) - 7); }}},

	V{VER_ALL, R{{S{18, 0xF0}}, "vertical set-adjust",
	  [](uint32_t v) { return tmpStrCat(" vertical=", int(v ^ 7) - 7, '\n'); }}},

	V{VER_ALL, R{{S{19, 0xFF}}, "line number for line-interrupt",
	  [](uint32_t v) { return tmpStrCat("line interrupt=", v, '\n'); }}},

	V{VER_ALL, R{{S{23, 0xFF}}, "vertical scroll (line number for 1st line)",
	  [](uint32_t v) { return tmpStrCat("vertical scroll=", v, '\n'); }}},

	V{VER_ALL, R{{S{18, 0}}, "", &spacing}},


	// Access registers
	V{VER_V9958, R{{S{14, 0x07}}, "VRAM access base address",
	  [](uint32_t v) { return tmpStrCat("VRAM access base address: ", hex_string<5>(v << 14)); }}},
	V{VER_V9968, R{{S{14, 0x0F}}, "VRAM access base address",
	  [](uint32_t v) { return tmpStrCat("VRAM access base address: ", hex_string<5>(v << 14)); }}},

	V{VER_ALL, R{{S{14, 0}}, "", [](uint32_t, const Regs& regs) {
		auto addr = (regs.values[14] << 14) | regs.vdp.getVramPointer();
		return tmpStrCat(", full address: ", hex_string<5>(addr), '\n');
	}}},

	V{VER_ALL, R{{S{15, 0x0F}}, "select status register",
	  [](uint32_t v) { return tmpStrCat("selected status register: ", v, '\n'); }}},

	V{VER_V9958, R{{S{16, 0x0F}}, "select palette entry",
	  [](uint32_t v) { return tmpStrCat("selected palette entry: ", v, '\n'); }}},
	V{VER_V9968, R{{S{16, 0xFF}}, "select palette entry",
	  [](uint32_t v) { return tmpStrCat("selected palette entry: ", v, '\n'); }}},

	V{VER_ALL, R{{S{17, 0x3F}}, "indirect register access",
	  [](uint32_t v) { return tmpStrCat("selected indirect register: ", v); }}},

	V{VER_ALL, R{{S{17, 0}}, "", [](uint32_t) { return TemporaryString(", "); }}},

	V{VER_ALL, R{{S{17, 0x80}}, "auto-increment",
	  [](uint32_t v) { return tmpStrCat(v ? "no "sv : ""sv, "auto-increment\n"); }}},

	V{VER_ALL, R{{S{14, 0}}, "", &spacing}},


	// V9958 registers
	V{VER_ALL, R{{S{27, 0x07}, S{26, 0x3F}}, "horizontal scroll", [](uint32_t v) {
		auto s = (v & ~7) - (v & 7);
		return tmpStrCat("horizontal scroll: ", s);
	}}},

	V{VER_ALL, R{{S{25, 0}}, "", [](uint32_t) { return TemporaryString(", "); }}},

	V{VER_ALL, R{{S{25, 0x01}}, "2-page scroll enable/disable",
	  [](uint32_t v) { return tmpStrCat(v + 1, "-page"); }}},

	V{VER_ALL, R{{S{25, 0}}, "", [](uint32_t) { return TemporaryString(", "); }}},

	V{VER_ALL, R{{S{25, 0x02}}, "mask 8 left dots",
	  [](uint32_t v) { return tmpStrCat(v ? ""sv : "not-"sv, "masked\n"); }}},

	V{VER_ALL, R{{S{25, 0x18}}, "YJK/YAE mode",
	  [](uint32_t v) { return tmpStrCat((v & 1) ? ((v & 2) ? "YJK+YAE"sv : "YJK"sv) : "RGB"sv, "-mode\n"); }}},

	V{VER_ALL, R{{S{25, 0x40}}, "expand command mode",
	  [](uint32_t v) { return tmpStrCat("commands ", (v ? "work in all "sv : "only work in bitmap-"sv), "modes\n"); }}},

	V{VER_ALL, R{{S{25, 0x20}}, "output select between CPUCLK and /VDS", &noExplanation}},

	V{VER_ALL, R{{S{25, 0x04}}, "enable/disable WAIT (not used on MSX)", &noExplanation}},

	V{VER_V9968, R{{S{25, 0x80}}, "sprite priority shuffle", [](uint32_t v) { return tmpStrCat("sprite priority shuffle: ", v ? "enabled"sv : "disabled"sv, '\n'); }}},
	V{VER_V9968_NEW, R{{S{28, 0x0F}}, "VRAM bank for CPU access", [](uint32_t v) { return tmpStrCat("VRAM banks: CPU=", v); }}},
	V{VER_V9968_NEW, R{{S{29, 0x0F}}, "VRAM bank for the background", [](uint32_t v) { return tmpStrCat(" background=", v); }}},
	V{VER_V9968_NEW, R{{S{29, 0xF0}}, "VRAM bank for the sprites", [](uint32_t v) { return tmpStrCat(" sprites=", v); }}},
	V{VER_V9968_NEW, R{{S{30, 0x0F}}, "VRAM bank for the source of VDP commands", [](uint32_t v) { return tmpStrCat(" command-source=", v); }}},
	V{VER_V9968_NEW, R{{S{30, 0xF0}}, "VRAM bank for the destination of VDP commands", [](uint32_t v) { return tmpStrCat(" command-destination=", v, '\n'); }}},
	V{VER_ALL, R{{S{25, 0}}, "", &spacing}},


	// Command registers
	V{VER_V9958, R{{S{46, 0xF0}}, "command code", [](uint32_t v) {
		static constexpr std::array<zstring_view, 16> COMMANDS = {
			" ABRT"," ????"," ????"," ????","POINT"," PSET"," SRCH"," LINE",
			" LMMV"," LMMM"," LMCM"," LMMC"," HMMV"," HMMM"," YMMM"," HMMC"
		};
		return TemporaryString(COMMANDS[v]);
	}}},
	V{VER_V9968, R{{S{46, 0xF0}}, "command code", [](uint32_t v) {
		static constexpr std::array<zstring_view, 16> COMMANDS = {
			" ABRT"," LFMM"," LFMC"," LRMM","POINT"," PSET"," SRCH"," LINE",
			" LMMV"," LMMM"," LMCM"," LMMC"," HMMV"," HMMM"," YMMM"," HMMC"
		};
		return TemporaryString(COMMANDS[v]);
	}}},

	V{VER_ALL, R{{S{46, 0}}, "", [](uint32_t) { return TemporaryString("-"); }}},

	V{VER_ALL, R{{S{46, 0x0F}}, "logical operation", [](uint32_t v) {
		static constexpr std::array<zstring_view, 16> OPS = {
			"IMP ","AND ","OR  ","XOR ","NOT ","NOP ","NOP ","NOP ",
			"TIMP","TAND","TOR ","TXOR","TNOT","NOP ","NOP ","NOP "
		};
		return TemporaryString(OPS[v]);
	}}},

	V{VER_ALL, R{{S{32, 0}}, "", [](uint32_t) { return TemporaryString("("); }}},

	V{VER_V9958, R{{S{32, 0xFF}, S{33, 0x01}}, "source X", [](uint32_t v) { return tmpStrCat(v); }}},
	V{VER_V9968, R{{S{32, 0xFF}, S{33, 0x0F}}, "source X", [](uint32_t v) { return tmpStrCat(v | ((v & 0x0800) ? ~0x07FF : 0x0000)); }}},

	V{VER_ALL, R{{S{32, 0}}, "", [](uint32_t) { return TemporaryString(","); }}},

	V{VER_V9958, R{{S{34, 0xFF}, S{35, 0x03}}, "source Y", [](uint32_t v) { return tmpStrCat(v); }}},
	V{VER_V9968, R{{S{34, 0xFF}, S{35, 0x1F}}, "source Y", [](uint32_t v) { return tmpStrCat(v | ((v & 0x1000) ? ~0x0FFF : 0x0000)); }}},

	V{VER_ALL, R{{S{32, 0}}, "", [](uint32_t) { return TemporaryString(")->("); }}},

	V{VER_ALL, R{{S{36, 0xFF}, S{37, 0x01}}, "destination X", [](uint32_t v) { return tmpStrCat(v); }}},

	V{VER_ALL, R{{S{32, 0}}, "", [](uint32_t) { return TemporaryString(","); }}},

	V{VER_V9958, R{{S{38, 0xFF}, S{39, 0x03}}, "destination Y", [](uint32_t v) { return tmpStrCat(v); }}},
	V{VER_V9968, R{{S{38, 0xFF}, S{39, 0x07}}, "destination Y", [](uint32_t v) { return tmpStrCat(v); }}},

	V{VER_ALL, R{{S{32, 0}}, "", [](uint32_t) { return TemporaryString("),"); }}},

	V{VER_ALL, R{{S{44, 0xFF}}, "color", [](uint32_t v) { return tmpStrCat(v); }}},

	V{VER_ALL, R{{S{32, 0}}, "", [](uint32_t) { return TemporaryString(" ["); }}},

	V{VER_ALL, R{{S{45, 0x04}}, "direction X", [](uint32_t v) { return TemporaryString(v ? "-" : "+"); }}},

	V{VER_V9958, R{{S{40, 0xFF}, S{41, 0x01}}, "number of dots X", [](uint32_t v) { return tmpStrCat(v); }}},
	V{VER_V9968, R{{S{40, 0xFF}, S{41, 0x07}}, "number of dots X", [](uint32_t v) { return tmpStrCat(v); }}},

	V{VER_ALL, R{{S{32, 0}}, "", [](uint32_t) { return TemporaryString(","); }}},

	V{VER_ALL, R{{S{45, 0x08}}, "direction Y", [](uint32_t v) { return TemporaryString(v ? "-" : "+"); }}},

	V{VER_V9958, R{{S{42, 0xFF}, S{43, 0x03}}, "number of dots Y", [](uint32_t v) { return tmpStrCat(v); }}},
	V{VER_V9968, R{{S{42, 0xFF}, S{43, 0x07}}, "number of dots Y", [](uint32_t v) { return tmpStrCat(v); }}},

	V{VER_ALL, R{{S{32, 0}}, "", [](uint32_t) { return TemporaryString("]\n"); }}},

	V{VER_V9968, R{{S{32, 0}}, "", [](uint32_t) { return TemporaryString("vector=("); }}},
	V{VER_V9968, R{{S{47, 0xFF}, S{48, 0xFF}}, "vector X", [](uint32_t v) { return tmpStrCat(int16_t(v)); }}},
	V{VER_V9968, R{{S{32, 0}}, "", [](uint32_t) { return TemporaryString(","); }}},
	V{VER_V9968, R{{S{49, 0xFF}, S{50, 0xFF}}, "vector Y", [](uint32_t v) { return tmpStrCat(int16_t(v)); }}},
	V{VER_V9968, R{{S{32, 0}}, "", [](uint32_t) { return TemporaryString(") window=("); }}},
	V{VER_V9968, R{{S{51, 0xFF}, S{52, 0x01}}, "window start X", [](uint32_t v) { return tmpStrCat(v); }}},
	V{VER_V9968, R{{S{32, 0}}, "", [](uint32_t) { return TemporaryString(","); }}},
	V{VER_V9968, R{{S{53, 0xFF}, S{54, 0x07}}, "window start Y", [](uint32_t v) { return tmpStrCat(v); }}},
	V{VER_V9968, R{{S{32, 0}}, "", [](uint32_t) { return TemporaryString(")-("); }}},
	V{VER_V9968, R{{S{55, 0xFF}, S{56, 0x01}}, "window end X", [](uint32_t v) { return tmpStrCat(v); }}},
	V{VER_V9968, R{{S{32, 0}}, "", [](uint32_t) { return TemporaryString(","); }}},
	V{VER_V9968, R{{S{57, 0xFF}, S{58, 0x07}}, "window end Y", [](uint32_t v) { return tmpStrCat(v); }}},
	V{VER_V9968, R{{S{32, 0}}, "", [](uint32_t) { return TemporaryString(")\n"); }}},


	V{VER_ALL, R{{S{45, 0x40}}, "expanded VRAM for CPU access", &noExplanation}},

	V{VER_ALL, R{{S{45, 0x20}}, "expanded VRAM for destination", &noExplanation}},

	V{VER_ALL, R{{S{45, 0x10}}, "expanded VRAM for source", &noExplanation}},

	V{VER_ALL, R{{S{45, 0x02}}, "select equal/not-equal for SRCH command", &noExplanation}},

	V{VER_ALL, R{{S{45, 0x01}}, "select major direction (X/Y) for LINE command", &noExplanation}},

	V{VER_ALL, R{{S{32, 0}}, "", &spacing}},


	// Status registers
	V{VER_ALL, R{{S{64, 0x80}}, "VBLANK interrupt pending",
	  [](uint32_t v) { return tmpStrCat("VBLANK-IRQ: ", v); }}},

	V{VER_ALL, R{{S{65, 0}}, "", [](uint32_t) { return TemporaryString(" "); }}},

	V{VER_ALL, R{{S{65, 0x01}}, "line interrupt pending",
	  [](uint32_t v) { return tmpStrCat("line-IRQ: ", v); }}},

	V{VER_ALL, R{{S{64, 0}}, "", [](uint32_t) { return TemporaryString("\n"); }}},


	V{VER_ALL, R{{S{64, 0x40}}, "5th/9th sprite detected",
	  [](uint32_t v) { return tmpStrCat(v ? ""sv : "no "sv, "5th/9th sprite per line"); }}},

	V{VER_ALL, R{{S{64, 0x1F}}, "5th/9th sprite number",
	  [](uint32_t v) { return tmpStrCat(" (sprite number=", v, ")\n"); }}},


	V{VER_ALL, R{{S{64, 0x20}}, "sprite collision",
	  [](uint32_t v) { return tmpStrCat(v ? ""sv : "no "sv, "sprite collision"); }}},

	V{VER_ALL, R{{S{67, 0}}, "", [](uint32_t) { return TemporaryString(" (at coordinate "); }}},

	V{VER_ALL, R{{S{67, 0xFF}, S{68, 0x01}}, "x-coordinate",
	  [](uint32_t v) { return tmpStrCat("x=", v); }}},

	V{VER_ALL, R{{S{69, 0xFF}, S{70, 0x03}}, "y-coordinate",
	  [](uint32_t v) { return tmpStrCat("y=", v); }}},

	V{VER_ALL, R{{S{67, 0}}, "", [](uint32_t) { return TemporaryString(")"); }}},

	V{VER_ALL, R{{S{64, 0}}, "", [](uint32_t) { return TemporaryString("\n"); }}},


	V{VER_ALL, R{{S{66, 0}}, "", [](uint32_t) { return TemporaryString("command: "); }}},

	V{VER_ALL, R{{S{66, 0x01}}, "command executing",
	  [](uint32_t v) { return tmpStrCat(v ? ""sv : "not "sv, "running"); }}},

	V{VER_ALL, R{{S{66, 0}}, "", [](uint32_t) { return TemporaryString(" "); }}},

	V{VER_ALL, R{{S{66, 0x80}}, "transfer ready flag",
	  [](uint32_t v) { return tmpStrCat(v ? ""sv : "not "sv, "ready to transfer\n"); }}},


	V{VER_ALL, R{{S{66, 0}}, "", [](uint32_t) { return TemporaryString("scan position: "); }}},

	V{VER_ALL, R{{S{66, 0x20}}, "horizontal border",
	  [](uint32_t v) { return tmpStrCat(v ? ""sv : "not "sv, "in horizontal border"); }}},

	V{VER_ALL, R{{S{66, 0}}, "", [](uint32_t) { return TemporaryString(" "); }}},

	V{VER_ALL, R{{S{66, 0x40}}, "vertical border",
	  [](uint32_t v) { return tmpStrCat(v ? ""sv : "not "sv, "in vertical border\n"); }}},


	V{VER_ALL, R{{S{65, 0x80}}, "light pen (not used on MSX)", &noExplanation}},

	V{VER_ALL, R{{S{65, 0x40}}, "light pen switch (not used on MSX)", &noExplanation}},

	V{VER_V9958, R{{S{65, 0x3E}}, "VDP identification (V9938 or V9958)", &noExplanation}},
	V{VER_V9968, R{{S{65, 0x3E}}, "VDP identification (V9938 or V9958 or V9968)", &noExplanation}},

	V{VER_ALL, R{{S{66, 0x10}}, "SRCH command detected border color", &noExplanation}},

	V{VER_ALL, R{{S{66, 0x02}}, "odd/even field", &noExplanation}},

	V{VER_ALL, R{{S{71, 0xFF}}, "result of POINT command", &noExplanation}},

	V{VER_ALL, R{{S{72, 0xFF}, S{73, 0x01}}, "result of SRCH command", &noExplanation}},

};

// The items of 'versionedFunctions' that the VDP version 'VER' shows.
template<uint8_t VER>
[[nodiscard]] static constexpr auto selectFunctions()
{
	constexpr auto count = size_t(std::ranges::count_if(versionedFunctions,
		[](const V& f) { return (f.versions & VER) != 0; }));
	constexpr auto indices = [] {
		std::array<size_t, count> result = {};
		size_t n = 0;
		for (auto i : xrange(versionedFunctions.size())) {
			if (versionedFunctions[i].versions & VER) result[n++] = i;
		}
		return result;
	}();
	return [&]<size_t... I>(std::index_sequence<I...>) {
		return std::array<R, count>{versionedFunctions[indices[I]].function...};
	}(std::make_index_sequence<count>{});
}
static constexpr auto regFunctions         = selectFunctions<VER_V9958>();
static constexpr auto regFunctionsV9968Old = selectFunctions<VER_V9968_OLD>();
static constexpr auto regFunctionsV9968New = selectFunctions<VER_V9968_NEW>();

// note:  0..63  regular register
//       64..73  status register
static constexpr VDPRegisterTables<Regs> vdpRegisters{registerDescriptions, regFunctions, 64};
static constexpr VDPRegisterTables<Regs> vdpRegistersV9968Old{registerDescriptionsV9968_Old, regFunctionsV9968Old, 64};
static constexpr VDPRegisterTables<Regs> vdpRegistersV9968New{registerDescriptionsV9968_New, regFunctionsV9968New, 64};

void ImGuiVdpRegs::paint(MSXMotherBoard* motherBoard)
{
	if (!show || !motherBoard) return;

	ImGui::SetNextWindowSize(gl::vec2{41, 29} * ImGui::GetFontSize(), ImGuiCond_FirstUseEver);
	im::Window("VDP registers", &show, [&]{
		auto* vdp = selectVDP(*motherBoard, vdpName);
		if (!vdp) return;
		auto time = motherBoard->getCurrentTime();
		const bool tms99x8 = vdp->isMSX1VDP();
		const bool v9958 = vdp->hasYJK();
		const bool v9968 = vdp->isV9968_Old() || vdp->isV9968_New();
		const auto& tables = vdp->isV9968_New() ? vdpRegistersV9968New
		                   : vdp->isV9968_Old() ? vdpRegistersV9968Old
		                   : vdpRegisters;

		Regs regs(*vdp, time);
		auto make_span = [](const auto& array) {
			return std::span<const uint8_t, std::dynamic_extent>(std::span(array));
		};
		drawVDPRegisters(tables, regs, hoveredFunction, explanation, manager.fontMono, [&](auto& viewer) {
			im::TreeNode("Control registers", &openControl, [&]{
				im::TreeNode("Mode registers", &openMode, [&]{
					static constexpr auto modeRegs1 = std::to_array<uint8_t>({0, 1});
					static constexpr auto modeRegs2 = std::to_array<uint8_t>({0, 1, 8, 9});
					auto modeRegs = tms99x8 ? make_span(modeRegs1) : make_span(modeRegs2);
					viewer.drawSection(modeRegs);
				});
				im::TreeNode("Table base registers", &openBase, [&]{
					static constexpr auto tableRegs1 = std::to_array<uint8_t>({2, 3, 4, 5, 6});
					static constexpr auto tableRegs2 = std::to_array<uint8_t>({2, 3, 10, 4, 5, 11, 6});
					auto tableRegs = tms99x8 ? make_span(tableRegs1) : make_span(tableRegs2);
					viewer.drawSection(tableRegs);
				});
				im::TreeNode(v9968 ? "Color/V9968 registers" : "Color registers", &openColor, [&]{
					static constexpr auto colorRegs1 = std::to_array<uint8_t>({7});
					static constexpr auto colorRegs2 = std::to_array<uint8_t>({7, 12, 13, 20, 21, 22});
					auto colorRegs = tms99x8 ? make_span(colorRegs1) : make_span(colorRegs2);
					viewer.drawSection(colorRegs);
				});
				if (!tms99x8) {
					im::TreeNode("Display registers", &openDisplay, [&]{
						static constexpr auto displayRegs = std::to_array<uint8_t>({18, 19, 23});
						viewer.drawSection(displayRegs);
					});
				}
				im::TreeNode("Access registers", &openAccess, [&]{
					if (tms99x8) {
						ImGui::StrCat("VRAM access address: 0x",
						              hex_string<4>(vdp->getVramPointer()), '\n');
					} else {
						static constexpr auto accessRegs = std::to_array<uint8_t>({14, 15, 16, 17});
						viewer.drawSection(accessRegs);
					}
				});
				if (v9958) {
					im::TreeNode(v9968 ? "V9958/V9968 registers" : "V9958 registers", &openV9958, [&]{
						static constexpr auto v9958Regs = std::to_array<uint8_t>({25, 26, 27});
						static constexpr auto v9968Regs = std::to_array<uint8_t>({25, 26, 27, 28, 29, 30});
						viewer.drawSection(vdp->isV9968_New() ? make_span(v9968Regs) : make_span(v9958Regs));
					});
				}
			});
			if (!tms99x8) {
				im::TreeNode("Command registers", &openCommand, [&]{
					static constexpr auto cmdRegs1 = std::to_array<uint8_t>({
						32, 33, 34, 35,  36, 37, 38, 39,  40, 41, 42, 43,  44, 45, 46
					});
					static constexpr auto cmdRegs2 = std::to_array<uint8_t>({
						32, 33, 34, 35,  36, 37, 38, 39,  40, 41, 42, 43,  44, 45, 46,
						47, 48, 49, 50,  51, 52, 53, 54,  55, 56, 57, 58
					});
					viewer.drawSection(v9968 ? make_span(cmdRegs2) : make_span(cmdRegs1));
				});
			}
			im::TreeNode("Status registers", &openStatus, [&]{
				static constexpr auto statusRegs1 = std::to_array<uint8_t>({64});
				static constexpr auto statusRegs2 = std::to_array<uint8_t>({
					64, 65, 66, 67, 68, 69, 70, 71, 72, 73
				});
				auto statusRegs = tms99x8 ? make_span(statusRegs1) : make_span(statusRegs2);
				viewer.drawSection(statusRegs);
			});
		});
	});
}

} // namespace openmsx
