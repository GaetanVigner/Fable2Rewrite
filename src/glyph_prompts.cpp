// Fable II's button prompts follow the player's bindings (docs/GLYPHS.md in Any360, mechanism C), behind
// --fable2_glyph_prompts (off by default).
//
// The GUI draws a prompt through sub_82817748 (an image by name): the name plus ".tex" goes through sub_82BFD780, which
// returns the texture id (FNV-1, 32 bits, over the lower-case path) the sprite is queued with. The wrapper on
// sub_82BFD780 lets it run, and when the id is one of the controller textures', asks Any360 which control of an Xbox pad
// the player's binding puts there and returns that texture's id instead. Only the textures whose control is certain are
// declared: A, B, X, Y (icon_button_*), and Start, Back, the shoulders and the triggers (24x24\*).
#include <rex/cvar.h>
#include <rex/logging.h>

#include <atomic>
#include <cstdint>

#include "any360/host/prompts.h"
#include "any360/host/rexglue.h"

REXCVAR_DEFINE_BOOL(fable2_glyph_prompts, false, "Fable II",
                    "Draw the controller prompts for the control the player's bindings put there");

extern "C" void __imp__sub_82BFD780(PPCContext& __restrict ctx, uint8_t* base);

namespace {

constexpr uint32_t PathId(const char* path) {
  uint32_t h = 0x811C9DC5u;
  for (; *path; ++path) h = (h * 0x01000193u) ^ uint8_t(*path);
  return h;
}

struct Texture {
  uint32_t prompt;  // the id in kPrompts
  uint32_t id;      // the texture id
};

constexpr Texture kTextures[] = {
    {1, PathId("art\\gui\\controller\\icon_button_a.tex")},
    {2, PathId("art\\gui\\controller\\icon_button_b.tex")},
    {3, PathId("art\\gui\\controller\\icon_button_x.tex")},
    {4, PathId("art\\gui\\controller\\icon_button_y.tex")},
    {5, PathId("art\\gui\\controller\\24x24\\start.tex")},
    {6, PathId("art\\gui\\controller\\24x24\\back.tex")},
    {7, PathId("art\\gui\\controller\\24x24\\leftbutton.tex")},
    {8, PathId("art\\gui\\controller\\24x24\\rightbutton.tex")},
    {9, PathId("art\\gui\\controller\\24x24\\lefttrigger.tex")},
    {10, PathId("art\\gui\\controller\\24x24\\righttrigger.tex")},
};
static_assert(kTextures[0].id == 0x448CC960u && kTextures[1].id == 0xB5E328DFu && kTextures[2].id == 0xD50C2A71u &&
              kTextures[3].id == 0xD712D1A8u && kTextures[4].id == 0xB35466BAu && kTextures[6].id == 0xB14A750Fu &&
              kTextures[7].id == 0xF5E723C8u && kTextures[8].id == 0x619B5E77u);

constexpr const char kPromptsJson[] = R"({"version": 1,
  "controls": {"1": "a", "2": "b", "3": "x", "4": "y", "5": "start", "6": "back", "7": "lb", "8": "rb",
               "9": "lt", "10": "rt"},
  "art": {"xenon": ["xbox360", "xbox_one"]}})";

const any360::sys::PromptTable& Prompts() {
  static const any360::sys::PromptTable table = any360::sys::PromptTable::Parse(kPromptsJson);
  return table;
}

std::atomic<uint32_t> g_logged{0};

}  // namespace

extern "C" void sub_82BFD780(PPCContext& __restrict ctx, uint8_t* base) {
  __imp__sub_82BFD780(ctx, base);
  if (!REXCVAR_GET(fable2_glyph_prompts)) return;
  const uint32_t id = ctx.r3.u32;
  for (const Texture& t : kTextures) {
    if (t.id != id) continue;
    const any360::sys::PromptChoice c = any360::host::rexglue::ChoosePromptFor(Prompts(), 0, t.prompt);
    if (c.art != any360::sys::PromptChoice::Art::kTitle || c.art_set != 0 || c.id == t.prompt) return;
    for (const Texture& drawn : kTextures) {
      if (drawn.prompt != c.id) continue;
      ctx.r3.u64 = drawn.id;
      if (g_logged.fetch_add(1, std::memory_order_relaxed) < 16)
        REXLOG_INFO("Fable II glyphs: prompt {} drawn as {} ({:08X} -> {:08X})", t.prompt, c.id, id, drawn.id);
      return;
    }
    return;
  }
}
