// license:BSD-3-Clause
// copyright-holders:R. Belmont, Vubeatz
// Diagnostic Classic model; hardware wiring/LCD adapted from MAME mpc2000.cpp.
// NOT a verified hardware model. No firmware or ROM data embedded here.
// Original EXE executes unchanged; native OS must load SYS through the FDC.

#include "emu.h"
#include "bus/nscsi/devices.h"
#include "cpu/nec/v5x.h"
#include "imagedev/floppy.h"
#include "imagedev/snapquik.h"
#include "machine/input_merger.h"
#include "machine/mb87030.h"
#include "machine/mb89371.h"
#include "machine/timer.h"
#include "machine/upd765.h"
#include "sound/l7a1045_l6028_dsp_a.h"
#include "formats/hxchfe_dsk.h"
#include "formats/pc_dsk.h"
#include "util/hashing.h"
#include "emupal.h"
#include "output.h"
#include "screen.h"
#include "speaker.h"

#include <algorithm>
#include <array>
#include <deque>
#include <vector>

namespace {

class mpc2000cdiag_state : public driver_device
{
public:
	mpc2000cdiag_state(const machine_config &mconfig, device_type type, const char *tag)
		: driver_device(mconfig, type, tag), m_cpu(*this, "maincpu"),
		  m_fdc(*this, "fdc"), m_floppy(*this, "fdc:0"),
		  m_sio(*this, "sio"), m_dsp(*this, "dsp"), m_variation(*this, "VARIATION"),
		  m_shift_active(*this, "shift_active") { }
	void classic(machine_config &config);
	DECLARE_INPUT_CHANGED_MEMBER(panel_input);
	DECLARE_INPUT_CHANGED_MEMBER(shift_input);

protected:
	void machine_reset() override;

private:
	required_device<v53a_device> m_cpu;
	required_device<upd72069_device> m_fdc;
	required_device<floppy_connector> m_floppy;
	required_device<mb89371_device> m_sio;
	required_device<l7a1045_sound_device> m_dsp;
	required_ioport m_variation;
	output_finder<> m_shift_active;
	std::array<u8, 256 * 64> m_pixels{};
	std::array<u16, 2> m_x{};
	std::array<u8, 2> m_y{}, m_command{};
	std::deque<u8> m_panel_bytes;
	u16 m_serial_shift = 0;
	u8 m_serial_bits = 0, m_adc_control = 0;
	bool m_loaded = false;
	bool m_shift_held = false, m_shift_latched = false, m_shift_sent = false;
	int m_variation_sent = -1;
	u32 m_lcd_writes = 0;

	void memory_map(address_map &map);
	void io_map(address_map &map);
	void dsp_map(address_map &map);
	void dsp_rom_map(address_map &map) { } // no optional flash expansion
	u8 dma_read(offs_t offset) { return m_cpu->space(AS_PROGRAM).read_byte(offset); }
	void dma_write(offs_t offset, u8 data) { m_cpu->space(AS_PROGRAM).write_byte(offset, data); }
	u16 dma_read16(offs_t offset) { return m_cpu->space(AS_PROGRAM).read_word(offset << 1); }
	void dma_write16(offs_t offset, u16 data) { m_cpu->space(AS_PROGRAM).write_word(offset << 1, data); }
	u8 disk_change();
	u8 lcd_status() { return 0; } // HLE: ready immediately, like upstream XL.
	template <int bank> void lcd_write(offs_t offset, u8 data);
	u32 screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect);
	void palette(palette_device &palette) const;
	void panel_pair(u8 status, u8 data);
	void update_shift();
	void sync_variation();
	TIMER_DEVICE_CALLBACK_MEMBER(panel_tick);
	DECLARE_QUICKLOAD_LOAD_MEMBER(load_original);
	static void floppy_types(device_slot_interface &device);
	static void floppy_formats(format_registration &formats);
};

void mpc2000cdiag_state::memory_map(address_map &map)
{
	// Diagnostic post-ROM RAM environment, not a claim about reset-time decoding.
	// EXE stages at C0000, copies 256 KiB to 00000 and later clears 5A000..FFFFF.
	map(0x000000, 0x0fffff).ram();
}

void mpc2000cdiag_state::io_map(address_map &map)
{
	// Boot input is a floppy. The empty SCSI bus permits controller initialization.
	// No ATA substitute or host filesystem hooks.
	map(0x0000, 0x001f).m("spc", FUNC(mb89352_device::map)).umask16(0x00ff);
	map(0x0020, 0x0023).m(m_fdc, FUNC(upd72069_device::map)).umask16(0x00ff);
	map(0x0060, 0x0063).rw(FUNC(mpc2000cdiag_state::lcd_status), FUNC(mpc2000cdiag_state::lcd_write<0>)).umask16(0x00ff);
	map(0x0080, 0x008f).m(m_dsp, FUNC(l7a1045_sound_device::map));
	map(0x00a0, 0x00a3).nopw(); // optional effects not modeled
	map(0x00c0, 0x00c0).lrw8(NAME([this]() { return m_adc_control; }), NAME([this](u8 data) { m_adc_control = data; }));
	map(0x0100, 0x0103).rw(FUNC(mpc2000cdiag_state::lcd_status), FUNC(mpc2000cdiag_state::lcd_write<1>)).umask16(0x00ff);
	map(0x0120, 0x0121).nopw(); // aligned 16-bit bus range; LED model deferred
	map(0x0140, 0x017f).nopw();
	map(0x0180, 0x0187).m(m_sio, FUNC(mb89371_device::map<0>)).umask16(0x00ff);
	map(0x01a0, 0x01a7).m(m_sio, FUNC(mb89371_device::map<1>)).umask16(0x00ff);
}

void mpc2000cdiag_state::dsp_map(address_map &map)
{
	map(0, 0x001fffff).ram(); // baseline 2 MiB sample RAM; audio not validated
}

void mpc2000cdiag_state::machine_reset()
{
	m_loaded = false;
	m_shift_held = m_shift_latched = m_shift_sent = false;
	m_shift_active = 0;
	m_variation_sent = -1;
	m_pixels.fill(0);
	m_x.fill(0); m_y.fill(0); m_command.fill(0);
	m_lcd_writes = 0;
	m_panel_bytes.clear();
	m_serial_bits = 0; m_serial_shift = 0; m_adc_control = 0;
	m_cpu->suspend(SUSPEND_REASON_DISABLE, true);
	m_cpu->rxd_w(1);
	m_sio->write_cts<0>(CLEAR_LINE);
	m_sio->write_cts<1>(CLEAR_LINE);
	m_fdc->ready_w(CLEAR_LINE);
	logerror("CLASSIC DIAG: waiting for exact original EXE; CPU suspended, no boot ROM executed\n");
}

QUICKLOAD_LOAD_MEMBER(mpc2000cdiag_state::load_original)
{
	auto fail = [](const char *message) {
		return std::make_pair(std::make_error_condition(std::errc::invalid_argument), std::string(message));
	};
	if (m_loaded)
		return fail("Start a fresh emulator process before loading another EXE");
	// DEV MODE: with env MPC2000_DEV_EXE set, accept a custom MZ image (own entry/header),
	// skipping the stock CRC/size/contract locks. Stock path is unchanged when unset.
	const bool dev = (getenv("MPC2000_DEV_EXE") != nullptr);
	const u64 exe_len = image.length();
	if (!dev && exe_len != 196404)
		return fail("Expected the inspected MPC2000.EXE OS 1.72 loader");
	if (dev && (exe_len < 0x20 || exe_len > 0x100000))
		return fail("DEV: custom EXE size out of range (0x20..0x100000)");
	std::vector<u8> file(static_cast<size_t>(exe_len));
	if (image.fread(file.data(), file.size()) != file.size())
		return fail("Short EXE read");
	const u32 exe_crc = util::crc32_creator::simple(file.data(), file.size());
	if (!dev && exe_crc != 0x039465a3)
		return fail("EXE identity mismatch: expected stock OS 1.72; the launcher also verifies SHA-256");
	auto word = [&file](size_t offset) { return u16(file[offset] | (u16(file[offset + 1]) << 8)); };
	const u32 header = u32(word(8)) * 16;
	if (!dev && (word(0) != 0x5a4d || header != 0xe00 || word(0x14) != 0x215 || word(0x16) != 0))
		return fail("Unexpected original MZ entry contract");
	if (dev && word(0) != 0x5a4d)
		return fail("DEV: custom image needs an MZ header (0x5A4D)");
	// Native EXE reload (file 1074D..107C4) skips MZ header, stages at C000:0000
	// and jumps to C000:0215 WITHOUT adding C000 to MZ relocations.
	// The payload's interrupt vectors and far pointers are linked for 0000.
	// SYS relocation/loading is intentionally left to original guest code.
	auto &memory = m_cpu->space(AS_PROGRAM);
	for (u32 address = 0; address < 0x100000; ++address)
		memory.write_byte(address, 0);
	for (u32 i = header; i < file.size(); ++i)
		memory.write_byte(0xc0000 + i - header, file[i]);
	// 48 bytes inherited from ROM are text fields in the examined EXE.
	// Preserve the original EXE's blank/default fields as a provisional handoff.
	// They are NOT a captured boot ROM state.
	if (!dev)
		for (u32 i = 0; i < 0x30; ++i)
			memory.write_byte(0x7f000 + i, file[0x20bd3 + i]);
	// The guest temporarily leaves XA to read the page table for DMA addresses,
	// then BRKXA re-enables it. A reset CPU has no ROM-initialized page table.
	// Provide identity mapping for the diagnostic first MiB before that handoff.
	for (u16 page = 0; page < 64; ++page)
		m_cpu->space(AS_IO).write_word(0xff00 + page * 2, page);
	m_cpu->set_state_int(NEC_XA, 1);
	m_cpu->set_state_int(NEC_AW, 0); // boot device zero: floppy; preserved in BP by EXE
	m_cpu->set_state_int(NEC_BW, 0); m_cpu->set_state_int(NEC_CW, 0); m_cpu->set_state_int(NEC_DW, 0);
	m_cpu->set_state_int(NEC_BP, 0); m_cpu->set_state_int(NEC_IX, 0); m_cpu->set_state_int(NEC_IY, 0);
	m_cpu->set_state_int(NEC_DS0, 0x7f00);
	m_cpu->set_state_int(NEC_DS1, 0);
	m_cpu->set_state_int(NEC_SS, 0x6000); m_cpu->set_state_int(NEC_SP, 0xfffe);
	m_cpu->set_state_int(NEC_PSW, m_cpu->state_int(NEC_PSW) & ~0x0600); // IF=DF=0; retain native NEC mode
	m_cpu->set_state_int(NEC_PS, 0xc000);
	// NEC_PC is the actual IP register. The pinned core's GENPC entry has no
	// callimport flag, so setting that debugger mirror alone would not set IP.
	m_cpu->set_state_int(NEC_PC, dev ? word(0x14) : 0x0215);  // DEV: honor custom EXE entry IP
	m_loaded = true;
	m_cpu->resume(SUSPEND_REASON_DISABLE);
	logerror("CLASSIC DIAG: %s EXE staged (CRC %08X); entry C000:%04X, floppy boot, panel HLE\n", dev ? "DEV custom" : "inspected", exe_crc, dev ? word(0x14) : 0x0215);
	return std::make_pair(std::error_condition(), std::string());
}

template <int bank> void mpc2000cdiag_state::lcd_write(offs_t offset, u8 data)
{
	if (!offset) { m_command[bank] = data; return; }
	switch (m_command[bank])
	{
	case 0x20:
		if (m_x[bank] <= 248 && m_y[bank] < 64)
		{
			for (int i = 0; i < 8; ++i)
				m_pixels[m_y[bank] * 256 + m_x[bank] + i] = BIT(data, 7 - i);
			++m_y[bank];
			if (++m_lcd_writes == 1)
				logerror("CLASSIC DIAG: first guest LCD data write; this is not proof of MAIN\n");
		}
		break;
	case 0x21: m_x[bank] = (u16(data) << 3) + bank * 160; break;
	// The guest sets a nonzero row for partial updates (including status
	// popups). Resetting to row zero overwrites the top of the screen.
	case 0x22: m_y[bank] = data; break;
	default: break; // contrast/drive setup follows the upstream diagnostic LCD model
	}
}

u32 mpc2000cdiag_state::screen_update(screen_device &screen, bitmap_ind16 &bitmap, const rectangle &cliprect)
{
	for (int y = cliprect.min_y; y <= cliprect.max_y; ++y)
		for (int x = cliprect.min_x; x <= cliprect.max_x; ++x)
			bitmap.pix(y, x) = m_pixels[y * 256 + x];
	return 0;
}

void mpc2000cdiag_state::palette(palette_device &palette) const
{
	palette.set_pen_color(0, rgb_t(179, 194, 164));
	palette.set_pen_color(1, rgb_t(32, 42, 30));
}

u8 mpc2000cdiag_state::disk_change()
{
	auto *drive = m_floppy->get_device();
	return drive ? drive->dskchg_r() : 1;
}

void mpc2000cdiag_state::panel_pair(u8 status, u8 data)
{
	if (!m_loaded) return;
	if (m_panel_bytes.size() > 254) { logerror("CLASSIC DIAG: panel queue full\n"); return; }
	m_panel_bytes.push_back(status); m_panel_bytes.push_back(data & 0x7f);
}

INPUT_CHANGED_MEMBER(mpc2000cdiag_state::panel_input)
{
	if (oldval == newval) return;
	// Send the latest fader position before a pad strike in the same input frame.
	sync_variation();
	const u32 code = param;
	if (code < 0x100)
		panel_pair(newval ? 0x84 : 0x85, code);
	else if (code < 0x200)
	{
		if (newval) panel_pair(code == 0x100 ? 0x80 : 0x81, 1);
	}
	else
		panel_pair(0x90 | (code & 15), newval ? 0x76 : 0);
}

void mpc2000cdiag_state::sync_variation()
{
	if (!m_loaded || m_panel_bytes.size() > 250) return;
	// XL reference: NOTE VARIATION is an adjuster read by panel ADC AN4.
	// Classic EXE file 10EE3..10EEB receives 86 vv into DS:0D2A; its
	// file 1703..1716 dispatches changes. Preserve that guest serial path.
	const int value = (std::min<u32>(m_variation->read(), 100) * 127 + 50) / 100;
	if (value != m_variation_sent)
	{
		panel_pair(0x86, value);
		m_variation_sent = value;
	}
}

void mpc2000cdiag_state::update_shift()
{
	const bool active = m_shift_held || m_shift_latched;
	m_shift_active = active;
	if (m_loaded && active != m_shift_sent)
	{
		panel_pair(active ? 0x84 : 0x85, 0x13);
		m_shift_sent = active;
	}
}

INPUT_CHANGED_MEMBER(mpc2000cdiag_state::shift_input)
{
	if (oldval == newval) return;
	if (!param) m_shift_held = bool(newval);
	else if (newval) m_shift_latched = !m_shift_latched;
	update_shift();
}

TIMER_DEVICE_CALLBACK_MEMBER(mpc2000cdiag_state::panel_tick)
{
	// Native EXE: BRC=8, SCU mode=4F, clock 32 MHz -> 31250 baud, 8N1.
	// Send to V53 RX; guest IRQ4 decoder/queues execute normally (no RAM injection).
	if (!m_loaded) return;
	if (!m_serial_bits)
	{
		// Coalesce continuous fader motion while retaining the final position.
		if (m_panel_bytes.empty()) sync_variation();
		if (m_panel_bytes.empty()) { m_cpu->rxd_w(1); return; }
		m_serial_shift = (u16(m_panel_bytes.front()) << 1) | 0x200;
		m_panel_bytes.pop_front(); m_serial_bits = 10;
	}
	m_cpu->rxd_w(m_serial_shift & 1);
	m_serial_shift >>= 1;
	--m_serial_bits;
}

void mpc2000cdiag_state::floppy_types(device_slot_interface &device)
{
	device.option_add("35hd", FLOPPY_35_HD);
}

void mpc2000cdiag_state::floppy_formats(format_registration &formats)
{
	formats.add(FLOPPY_HFE_FORMAT);
	formats.add(FLOPPY_PC_FORMAT);
}

void mpc2000cdiag_state::classic(machine_config &config)
{
	V53A(config, m_cpu, 32_MHz_XTAL);
	m_cpu->set_addrmap(AS_PROGRAM, &mpc2000cdiag_state::memory_map);
	m_cpu->set_addrmap(AS_IO, &mpc2000cdiag_state::io_map);
	m_cpu->out_hreq_cb().set(m_cpu, FUNC(v53a_device::hack_w));
	m_cpu->in_memr_cb().set(FUNC(mpc2000cdiag_state::dma_read));
	m_cpu->out_memw_cb().set(FUNC(mpc2000cdiag_state::dma_write));
	m_cpu->in_mem16r_cb().set(FUNC(mpc2000cdiag_state::dma_read16));
	m_cpu->out_mem16w_cb().set(FUNC(mpc2000cdiag_state::dma_write16));
	m_cpu->in_ior_cb<0>().set("spc", FUNC(mb89352_device::dma_r));
	m_cpu->out_iow_cb<0>().set("spc", FUNC(mb89352_device::dma_w));
	m_cpu->in_ior_cb<1>().set(m_fdc, FUNC(upd72069_device::dma_r));
	m_cpu->out_iow_cb<1>().set(m_fdc, FUNC(upd72069_device::dma_w));
	m_cpu->out_eop_cb().set(m_fdc, FUNC(upd72069_device::tc_line_w)).invert();
	m_cpu->in_io16r_cb<3>().set(m_dsp, FUNC(l7a1045_sound_device::dma_r16_cb));
	m_cpu->out_io16w_cb<3>().set(m_dsp, FUNC(l7a1045_sound_device::dma_w16_cb));
	m_cpu->set_tclk(4'000'000); // inherited diagnostic approximation; compare with Classic
	m_cpu->tout_handler<0>().set_inputline(m_cpu, INPUT_LINE_IRQ1);
	m_cpu->tout_handler<1>().set_inputline(m_cpu, INPUT_LINE_IRQ5);
	m_cpu->rxrdy_handler_cb().set("irq4", FUNC(input_merger_device::in_w<0>));
	INPUT_MERGER_ANY_HIGH(config, "irq4").output_handler().set_inputline(m_cpu, INPUT_LINE_IRQ4);

	MB89371(config, m_sio, 32_MHz_XTAL / 4);
	m_sio->rxrdy_handler<0>().set("irq4", FUNC(input_merger_device::in_w<1>));
	m_sio->rxrdy_handler<1>().set("irq4", FUNC(input_merger_device::in_w<2>));
	m_sio->txrdy_handler<0>().set_inputline(m_cpu, INPUT_LINE_IRQ7);
	m_sio->txrdy_handler<1>().set_inputline(m_cpu, INPUT_LINE_IRQ6);
	UPD72069(config, m_fdc, 32_MHz_XTAL / 2);
	m_fdc->set_ready_line_connected(false);
	m_fdc->set_ts_line_connected(false);
	m_fdc->intrq_wr_callback().set_inputline(m_cpu, INPUT_LINE_IRQ3);
	m_fdc->drq_wr_callback().set(m_cpu, FUNC(v53a_device::dreq_w<1>));
	m_fdc->ts_rd_callback().set(FUNC(mpc2000cdiag_state::disk_change));
	FLOPPY_CONNECTOR(config, m_floppy, mpc2000cdiag_state::floppy_types, "35hd", mpc2000cdiag_state::floppy_formats).enable_sound(false);
	auto &scsi(NSCSI_BUS(config, "scsi"));
	auto &spc(MB89352(config, "spc", 32_MHz_XTAL / 4));
	scsi.set_external_device(7, spc);
	spc.out_irq_callback().set_inputline(m_cpu, INPUT_LINE_IRQ2);
	spc.out_dreq_callback().set(m_cpu, FUNC(v53a_device::dreq_w<0>));

	auto &screen(SCREEN(config, "screen"));
	screen.set_lcd(); screen.set_refresh_hz(80);
	screen.set_size(248, 60); screen.set_visarea(0, 247, 0, 59);
	screen.set_screen_update(FUNC(mpc2000cdiag_state::screen_update));
	screen.set_palette("palette");
	PALETTE(config, "palette", FUNC(mpc2000cdiag_state::palette), 2);
	SPEAKER(config, "speaker", 2).front();
	L7A1045(config, m_dsp, 33.8688_MHz_XTAL);
	m_dsp->set_addrmap(AS_DATA, &mpc2000cdiag_state::dsp_map);
	m_dsp->set_addrmap(AS_IO, &mpc2000cdiag_state::dsp_rom_map);
	m_dsp->drq_handler_cb().set(m_cpu, FUNC(v53a_device::dreq_w<3>));
	m_dsp->add_route(l7a1045_sound_device::L6028_LEFT, "speaker", 1.0, 0);
	m_dsp->add_route(l7a1045_sound_device::L6028_RIGHT, "speaker", 1.0, 1);
	TIMER(config, "paneltx").configure_periodic(FUNC(mpc2000cdiag_state::panel_tick), attotime::from_hz(31250));
	QUICKLOAD(config, "quickload", "exe", attotime::from_msec(100)).set_load_callback(FUNC(mpc2000cdiag_state::load_original));
}

static INPUT_PORTS_START(mpc2000cdiag)
	// Process modifiers before digits when both become active in one frame.
	PORT_START("MODIFIERS")
	PORT_BIT(0x01, IP_ACTIVE_HIGH, IPT_KEYBOARD) PORT_NAME("SHIFT held")
		PORT_CODE(KEYCODE_LSHIFT) PORT_CODE(KEYCODE_RSHIFT)
		PORT_CHANGED_MEMBER(DEVICE_SELF, FUNC(mpc2000cdiag_state::shift_input), 0)
	PORT_BIT(0x02, IP_ACTIVE_HIGH, IPT_OTHER) PORT_NAME("SHIFT latch")
		PORT_CHANGED_MEMBER(DEVICE_SELF, FUNC(mpc2000cdiag_state::shift_input), 1)
	PORT_START("KEYS")
#define CLASSIC_KEY(mask, keycode, label, id) PORT_BIT(mask, IP_ACTIVE_HIGH, IPT_KEYBOARD) PORT_CODE(keycode) PORT_NAME(label) PORT_CHANGED_MEMBER(DEVICE_SELF, FUNC(mpc2000cdiag_state::panel_input), id)
	CLASSIC_KEY(0x0001, KEYCODE_F1, "F1", 1)
	CLASSIC_KEY(0x0002, KEYCODE_F2, "F2", 2)
	CLASSIC_KEY(0x0004, KEYCODE_F3, "F3", 3)
	CLASSIC_KEY(0x0008, KEYCODE_F4, "F4", 4)
	CLASSIC_KEY(0x0010, KEYCODE_F5, "F5", 5)
	CLASSIC_KEY(0x0020, KEYCODE_F6, "F6", 6)
	CLASSIC_KEY(0x0040, KEYCODE_MINUS, "Data wheel -", 0x100) PORT_CODE(KEYCODE_MINUS_PAD)
	CLASSIC_KEY(0x0080, KEYCODE_EQUALS, "Data wheel +", 0x101) PORT_CODE(KEYCODE_PLUS_PAD)
	CLASSIC_KEY(0x0100, KEYCODE_HOME, "MAIN", 0x0b) PORT_CODE(KEYCODE_M)
	CLASSIC_KEY(0x0200, KEYCODE_END, "OPEN WINDOW", 0x0c) PORT_CODE(KEYCODE_H)
	CLASSIC_KEY(0x0400, KEYCODE_LEFT, "Cursor left", 0x23)
	CLASSIC_KEY(0x0800, KEYCODE_RIGHT, "Cursor right", 0x22)
	CLASSIC_KEY(0x1000, KEYCODE_UP, "Cursor up", 0x24)
	CLASSIC_KEY(0x2000, KEYCODE_DOWN, "Cursor down", 0x21)
	CLASSIC_KEY(0x4000, KEYCODE_ENTER, "ENTER", 0x08) PORT_CODE(KEYCODE_ENTER_PAD)
	PORT_START("NUMBERS")
	// EXE DS:0D52 maps these panel IDs to digit events 08..11 (hex).
	CLASSIC_KEY(0x001, KEYCODE_0, "0", 0x14) PORT_CODE(KEYCODE_0_PAD)
	CLASSIC_KEY(0x002, KEYCODE_1, "1 / SONG", 0x0f) PORT_CODE(KEYCODE_1_PAD)
	CLASSIC_KEY(0x004, KEYCODE_2, "2 / MISC", 0x0e) PORT_CODE(KEYCODE_2_PAD)
	CLASSIC_KEY(0x008, KEYCODE_3, "3 / LOAD", 0x09) PORT_CODE(KEYCODE_3_PAD)
	CLASSIC_KEY(0x010, KEYCODE_4, "4 / SAMPLE", 0x11) PORT_CODE(KEYCODE_4_PAD)
	CLASSIC_KEY(0x020, KEYCODE_5, "5 / TRIM", 0x10) PORT_CODE(KEYCODE_5_PAD)
	CLASSIC_KEY(0x040, KEYCODE_6, "6 / PROGRAM", 0x0a) PORT_CODE(KEYCODE_6_PAD)
	CLASSIC_KEY(0x080, KEYCODE_7, "7 / MIXER", 0x12) PORT_CODE(KEYCODE_7_PAD)
	CLASSIC_KEY(0x100, KEYCODE_8, "8 / OTHER", 0x0d) PORT_CODE(KEYCODE_8_PAD)
	CLASSIC_KEY(0x200, KEYCODE_9, "9 / MIDI SYNC", 0x07) PORT_CODE(KEYCODE_9_PAD)
	PORT_START("EXTRAS")
	// Classic panel matrix: six rows per column, then BANK/FULL/16 LEVELS
	// and the two extra transport keys. Do not reuse XL-only button IDs.
	CLASSIC_KEY(0x00001, KEYCODE_O, "AFTER", 0x15)
	CLASSIC_KEY(0x00002, KEYCODE_B, "TAP TEMPO / NOTE REPEAT", 0x16)
	CLASSIC_KEY(0x00004, KEYCODE_DEL, "UNDO / REDO", 0x17)
	CLASSIC_KEY(0x00008, KEYCODE_BACKSLASH, "ERASE", 0x18)
	CLASSIC_KEY(0x00010, KEYCODE_COLON, "STEP <", 0x19)
	CLASSIC_KEY(0x00020, KEYCODE_QUOTE, "STEP >", 0x1a)
	CLASSIC_KEY(0x00040, KEYCODE_G, "GO TO", 0x1b)
	CLASSIC_KEY(0x00080, KEYCODE_F10, "REC", 0x1c) PORT_CODE(KEYCODE_J)
	CLASSIC_KEY(0x00100, KEYCODE_F11, "OVER DUB", 0x1d) PORT_CODE(KEYCODE_K)
	CLASSIC_KEY(0x00200, KEYCODE_BACKSPACE, "STOP", 0x1e)
	CLASSIC_KEY(0x00400, KEYCODE_SPACE, "PLAY", 0x1f)
	CLASSIC_KEY(0x00800, KEYCODE_PGUP, "BAR <<", 0x20)
	CLASSIC_KEY(0x01000, KEYCODE_F7, "PAD BANK", 0x25) PORT_CODE(KEYCODE_N)
	CLASSIC_KEY(0x02000, KEYCODE_F8, "FULL LEVEL", 0x26) PORT_CODE(KEYCODE_COMMA)
	CLASSIC_KEY(0x04000, KEYCODE_F9, "16 LEVELS", 0x27) PORT_CODE(KEYCODE_STOP)
	CLASSIC_KEY(0x08000, KEYCODE_PGDN, "BAR >>", 0x28)
	CLASSIC_KEY(0x10000, KEYCODE_F12, "PLAY START", 0x29) PORT_CODE(KEYCODE_P)
	PORT_START("VARIATION")
	PORT_ADJUSTER(0, "NOTE VARIATION")
	PORT_START("PADS")
	CLASSIC_KEY(0x0001, KEYCODE_Z, "Pad 1", 0x200)
	CLASSIC_KEY(0x0002, KEYCODE_X, "Pad 2", 0x201)
	CLASSIC_KEY(0x0004, KEYCODE_C, "Pad 3", 0x202)
	CLASSIC_KEY(0x0008, KEYCODE_V, "Pad 4", 0x203)
	CLASSIC_KEY(0x0010, KEYCODE_A, "Pad 5", 0x204)
	CLASSIC_KEY(0x0020, KEYCODE_S, "Pad 6", 0x205)
	CLASSIC_KEY(0x0040, KEYCODE_D, "Pad 7", 0x206)
	CLASSIC_KEY(0x0080, KEYCODE_F, "Pad 8", 0x207)
	CLASSIC_KEY(0x0100, KEYCODE_Q, "Pad 9", 0x208)
	CLASSIC_KEY(0x0200, KEYCODE_W, "Pad 10", 0x209)
	CLASSIC_KEY(0x0400, KEYCODE_E, "Pad 11", 0x20a)
	CLASSIC_KEY(0x0800, KEYCODE_R, "Pad 12", 0x20b)
	CLASSIC_KEY(0x1000, KEYCODE_T, "Pad 13", 0x20c)
	CLASSIC_KEY(0x2000, KEYCODE_Y, "Pad 14", 0x20d)
	CLASSIC_KEY(0x4000, KEYCODE_U, "Pad 15", 0x20e)
	CLASSIC_KEY(0x8000, KEYCODE_I, "Pad 16", 0x20f)
#undef CLASSIC_KEY
INPUT_PORTS_END

ROM_START(mpc2000cdiag)
ROM_END

} // anonymous namespace

CONS(1997, mpc2000cdiag, 0, 0, classic, mpc2000cdiag, mpc2000cdiag_state, empty_init,
	"Akai", "MPC2000 Classic (diagnostic EXE handoff, unverified)", MACHINE_NOT_WORKING | MACHINE_IMPERFECT_SOUND)
