#ifndef IMGUI_PALETTE_HH
#define IMGUI_PALETTE_HH

#include "ImGuiCpp.hh"
#include "ImGuiPart.hh"

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace openmsx {

class VDP;

class ImGuiPalette final : public ImGuiPart
{
public:
	explicit ImGuiPalette(ImGuiManager& manager_);

	[[nodiscard]] zstring_view iniName() const override { return "Palette editor"; }
	void save(ImGuiTextBuffer& buf) override;
	void loadLine(std::string_view name, zstring_view value) override;
	void paint(MSXMotherBoard* motherBoard) override;

	std::array<uint32_t, 256> getPalette(const VDP* vdp) const;
	std::array<uint32_t, 4 * 256> getPaletteWithTP(const VDP* vdp) const;

	// For the viewers that use this palette: a combo box to select the
	// palette, and a button to open the palette editor.
	// The editor then shows the VDP with this name.
	void drawSelector(std::string_view vdpName);

	// The VDP that is selected in the palette editor.
	[[nodiscard]] VDP* getVDP(MSXMotherBoard& motherBoard) const;

public:
	im::WindowStatus window;
	int whichPalette = PALETTE_VDP;

private:
	static constexpr int PALETTE_VDP = 0;
	static constexpr int PALETTE_CUSTOM = 1;
	static constexpr int PALETTE_FIXED = 2;
	int selectedColor = 0;
	std::string editorVdpName = "VDP"; // which VDP to edit

	std::array<uint16_t, 256> customPalette; // palette in V9938 format (also for a V9968): 0GRB nibbles

	static constexpr auto persistentElements = std::tuple{
		PersistentElement   {"show",    &ImGuiPalette::window},
		PersistentElement   {"vdp",     &ImGuiPalette::editorVdpName},
		PersistentElementMax{"palette", &ImGuiPalette::whichPalette, 3}
		// manually handle "customPalette"
	};
};

} // namespace openmsx

#endif
