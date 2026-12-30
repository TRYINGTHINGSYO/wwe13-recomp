// Windows host regression. Compile with the port's flags (assertions enabled),
// controller_prompt_mouse.cpp, text_entry_keyboard.cpp and the port runtime libraries.
#include "../src/menu_navigation_mouse.cpp"

#include <Windows.h>
#include <cassert>

#ifdef NDEBUG
#error This test requires assertions.
#endif

REXCVAR_DEFINE_BOOL(wwe13_pause_menu_mouse, true, "WWE13", "Test");
extern "C" REX_FUNC(__imp__sub_82784590) {}
extern "C" REX_FUNC(__imp__sub_82780ED0) {}
extern "C" REX_FUNC(__imp__sub_8276DC40) {}
extern "C" REX_FUNC(__imp__sub_82832090) {}
extern "C" REX_FUNC(sub_828330A8) {}
// Feed the A glyph through the normal prompt hit test.
extern "C" REX_FUNC(__imp__sub_82AB9CF8) {
  ctx.r4.u64 = 0xe013;
  ctx.r6.u64 = 1;
  sub_82AB97D8(ctx, base);
}
extern "C" REX_FUNC(__imp__sub_82AB97D8) {}
extern "C" REX_FUNC(__imp__sub_82B9B2E0) {}
extern "C" REX_FUNC(sub_827983B0) {}

extern "C" REX_FUNC(__imp__sub_82367730) {}
extern "C" REX_FUNC(__imp__sub_82367348) {}
extern "C" REX_FUNC(__imp__sub_82367798) {}
extern "C" REX_FUNC(__imp__sub_82B77A68) {
  auto* pad = base + ctx.r4.u32 + 4;
  pad[0] = 0x40;
  pad[1] = 0x08;
  pad[4] = 0x76;
  ctx.r3.u64 = 0;
}

// Simulate the guest's per-player marker write through the real grid hook.
extern "C" REX_FUNC(__imp__sub_82775178) {
  Store(base, ctx.r3.u32 + 0x10fac + 32 * ctx.r4.u32, Load(base, ctx.r7.u32));
}

extern "C" REX_FUNC(sub_82794F90) {
  const auto cursor = ctx.r3.u32;
  ctx.r3.u64 = Load(base, Load(base, cursor + 0x108) + 0xddc8);
  ctx.r4.u64 = Load(base, cursor + 0x114);
  ctx.r7.u64 = cursor + 0x50;
  ctx.r8.u64 = cursor + 0x40;
  sub_82775178(ctx, base);
  ctx.r3.u64 = 3;
}

int main() {
  constexpr uint32_t roster = 0x40001000, grid = 0x40011000, markers = 0x40021000;
  constexpr uint32_t left = 0x40041000, right = 0x40051000;
  auto* base = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x83600000, MEM_RESERVE, PAGE_NOACCESS));
  assert(base);
  auto* data = VirtualAlloc(base + roster, 0x60000, MEM_COMMIT, PAGE_READWRITE);
  assert(data);
  auto* dialog = VirtualAlloc(base + (kDialogSlot & ~0xfffu), 4096, MEM_COMMIT, PAGE_READWRITE);
  assert(dialog);
  Store(base, roster + 0x2c, left);
  Store(base, roster + 0x30, right);
  Store(base, roster + 0xddc8, markers);
  Store(base, markers + 0x10, roster);
  Store(base, grid + 0x30, 4);
  Store(base, grid + 0x34, 1);
  Store(base, grid + 0x38, grid + 0x100);
  Store(base, grid + 0x100, grid + 0x200);
  for (auto cursor : {left, right}) {
    Store(base, cursor + 0x108, roster);
    Store(base, cursor + 0x1b0c, 4);
  }
  Store(base, right + 0x114, 1);
  constexpr uint32_t match = grid + 0x1000;
  constexpr uint32_t leftPad = match + 1024 + 152 + 44;
  constexpr uint32_t rightPad = leftPad + 144;
  Store(base, 0x835ae830, match);
  Store(base, match + 10240, 1);
  Store(base, rightPad, 1);
  PPCContext ctx{};
  const auto update = [&] { UpdateRoster(ctx, base, roster, grid); };
  const auto click = [&](int column) {
    assert(Wwe13RecordMenuPointer(-442 + 44 * column, 41, MenuMouseAction::kConfirm));
    update();
  };
  const auto poll = [](uint32_t user, uint8_t buttons) {
    PPCContext input{};
    uint8_t state[20]{};
    input.r3.u64 = user;
    input.r4.u64 = 4;
    sub_82B77A68(input, state);
    auto* pad = state + 8;
    assert(pad[0] == (0x40 | buttons) && pad[1] == 8 && pad[4] == 0x76);
  };
  const auto check = [&](int owner, unsigned first, unsigned second) {
    assert(Load(base, markers + 0x10fac) == first && Load(base, markers + 0x10fcc) == second);
    const uint32_t other = owner == 0 ? 1 : 0;
    poll(other, 0);  // A different pad cannot consume the queued press.
    poll(1 - other, owner >= 0 ? 0x10 : 0);
    poll(other, 0);  // Nor can it inherit the held press.
    Wwe13ClearControllerPromptClick();
  };
  const auto prompt = [&] {
    constexpr uint32_t font = grid + 0x400;
    Store(base, font + 0xe0, std::bit_cast<uint32_t>(640.f));
    Store(base, font + 0xe4, std::bit_cast<uint32_t>(360.f));
    Store(base, font + 0xf0, std::bit_cast<uint32_t>(660.f));
    Store(base, font + 0xf4, std::bit_cast<uint32_t>(380.f));
    Store(base, font + 0x100, 0xe0130000);
    PPCContext draw{};
    draw.r3.u64 = font;
    draw.r4.u64 = font + 0x100;
    draw.r5.u64 = 1;
    sub_82AB9CF8(draw, base);
    Wwe13PublishControllerPrompts();
    assert(Wwe13ClickControllerPrompt(10, 10));
    Wwe13CancelMenuTarget();
  };
  update();
  click(1);
  check(0, 1, 0);
  Store(base, left + 0x1b0c, 5);
  update();
  click(2);
  check(-1, 1, 0);
  Store(base, left + 0x1b0c, 21);  // Observed with two human players.
  update();
  check(-1, 1, 0);
  click(2);
  check(1, 1, 2);

  Store(base, right + 0x1b0c, 9);  // READY prompt after choosing a portrait.
  update();
  prompt();
  check(1, 1, 2);
  assert(Wwe13RecordMenuPointer(0, 0, MenuMouseAction::kBack));
  update();
  poll(0, 0);
  poll(1, 0x20);
  Wwe13ClearControllerPromptClick();
  Store(base, right + 0x1b0c, 4);
  update();
  prompt();
  check(1, 1, 2);

  // A delayed click must yield to a physical move, even if the button becomes idle.
  assert(Wwe13TryMenuMouseButton(kBack));
  click(3);
  Store(base, right + 0x50, 1);
  Store(base, markers + 0x10fcc, 1);
  Wwe13ClearControllerPromptClick();
  update();
  check(-1, 1, 1);
  // Reverting P1 to selection invalidates even a pending P2 click.
  assert(Wwe13RecordMenuPointer(-310, 41, MenuMouseAction::kConfirm));
  Store(base, left + 0x1b0c, 4);
  update();
  check(-1, 1, 1);
  prompt();
  check(0, 1, 1);
  click(2);
  check(0, 2, 1);

  // Live COM has the same phase and cursor flags as human P2, but no assigned pad.
  Store(base, left + 0x1b0c, 21);
  Store(base, rightPad, UINT32_MAX);
  update();
  click(3);
  check(0, 2, 3);
  Store(base, right + 0x1b0c, 9);
  update();
  prompt();
  check(0, 2, 3);
  Store(base, right + 0x1b0c, 4);
  update();
  assert(Wwe13RecordMenuPointer(-310, 41, MenuMouseAction::kConfirm));
  Store(base, rightPad, 1);
  update();
  check(-1, 2, 3);
  click(2);
  check(1, 2, 2);

  Store(base, left + 0x1b0c, 20);
  Store(base, rightPad, UINT32_MAX);
  Store(base, right + 0x120, 2);
  update();
  click(3);
  check(0, 2, 3);
  // Swap controller assignments without moving either side's marker record.
  Store(base, rightPad, 0);
  Store(base, leftPad, 1);
  Store(base, right + 0x120, 0);
  Store(base, left + 0x1b0c, 4);
  update();
  click(1);
  check(0, 2, 1);
  Store(base, right + 0x1b0c, 9);
  update();
  prompt();
  check(0, 2, 1);
  Store(base, right + 0x1b0c, 21);
  update();
  click(3);
  check(1, 3, 1);
  Store(base, left + 0x1b0c, 9);
  update();
  prompt();
  check(1, 3, 1);
  Store(base, right + 0x1b0c, 4);
  update();
  click(2);
  check(0, 3, 2);
  Store(base, right + 0x1b0c, 21);
  Store(base, left + 0x1b0c, 4);
  Store(base, leftPad, UINT32_MAX);
  update();
  click(1);
  check(0, 1, 2);
  VirtualFree(base, 0, MEM_RELEASE);
}
