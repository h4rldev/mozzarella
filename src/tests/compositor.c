/***********************************/

#include <assert.h>
#include <string.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/compositor.h>
#include <mozzarella/types.h>

/***********************************/

int main(void) {
  arena_t *arena = arena_new(MiB(1), KiB(64));
  mozzarella_compositor_t comp = {0};
  string err = {0};
  const u8 *out = null;

  assert(mozzarella_compositor_init(arena, 2, 2, &comp, &err));
  assert(comp.width == 2 && comp.height == 2);
  assert(out == null);

  mozzarella_compositor_t bad = {0};
  err = (string){0};
  assert(!mozzarella_compositor_init(arena, 0, 2, &bad, &err));
  assert(bad.canvas == null && err.len > 0);

  const u8 red[] = {255, 0, 0, 255};
  const u8 green[] = {0, 255, 0, 255};
  const u8 blue[] = {0, 0, 255, 255};
  const u8 yellow[] = {255, 255, 0, 255};

  mozzarella_raw_frame_t frame = {
      .pixels = red,
      .width = 1,
      .height = 1,
      .delay_den = 1,
      .disposal = MOZZARELLA_DISPOSAL_NONE,
      .blend = MOZZARELLA_BLEND_SOURCE,
  };

  assert(mozzarella_compositor_draw(&comp, &frame, &out, &err));
  assert(out == comp.canvas);
  assert(memcmp(out, red, 4) == 0);
  for (u32 i = 4; i < 16; i++)
    assert(out[i] == 0);

  frame = (mozzarella_raw_frame_t){
      .pixels = green,
      .x = 1,
      .width = 1,
      .height = 1,
      .delay_den = 1,
      .disposal = MOZZARELLA_DISPOSAL_NONE,
      .blend = MOZZARELLA_BLEND_SOURCE,
  };
  assert(mozzarella_compositor_draw(&comp, &frame, &out, &err));
  assert(memcmp(out, red, 4) == 0);
  assert(memcmp(out + 4, green, 4) == 0);
  assert(out[8] == 0 && out[12] == 0);

  frame = (mozzarella_raw_frame_t){
      .pixels = blue,
      .width = 1,
      .height = 1,
      .delay_den = 1,
      .disposal = MOZZARELLA_DISPOSAL_BACKGROUND,
      .blend = MOZZARELLA_BLEND_SOURCE,
  };
  assert(mozzarella_compositor_draw(&comp, &frame, &out, &err));
  assert(memcmp(out, blue, 4) == 0);

  frame = (mozzarella_raw_frame_t){
      .pixels = yellow,
      .x = 1,
      .y = 1,
      .width = 1,
      .height = 1,
      .delay_den = 1,
      .disposal = MOZZARELLA_DISPOSAL_NONE,
      .blend = MOZZARELLA_BLEND_SOURCE,
  };
  assert(mozzarella_compositor_draw(&comp, &frame, &out, &err));
  for (u32 i = 0; i < 4; i++)
    assert(out[i] == 0);
  assert(memcmp(out + 4, green, 4) == 0);
  assert(out[8] == 0 && out[9] == 0 && out[10] == 0 && out[11] == 0);
  assert(memcmp(out + 12, yellow, 4) == 0);

  comp = (mozzarella_compositor_t){0};
  err = (string){0};
  assert(mozzarella_compositor_init(arena, 2, 1, &comp, &err));
  frame = (mozzarella_raw_frame_t){
      .pixels = red,
      .width = 1,
      .height = 1,
      .delay_den = 1,
      .blend = MOZZARELLA_BLEND_SOURCE,
  };
  assert(mozzarella_compositor_draw(&comp, &frame, &out, &err));
  frame = (mozzarella_raw_frame_t){
      .pixels = green,
      .x = 1,
      .width = 1,
      .height = 1,
      .delay_den = 1,
      .disposal = MOZZARELLA_DISPOSAL_PREVIOUS,
      .blend = MOZZARELLA_BLEND_SOURCE,
  };
  assert(mozzarella_compositor_draw(&comp, &frame, &out, &err));
  assert(memcmp(out, red, 4) == 0 && memcmp(out + 4, green, 4) == 0);
  frame = (mozzarella_raw_frame_t){
      .pixels = blue,
      .x = 1,
      .width = 1,
      .height = 1,
      .delay_den = 1,
      .blend = MOZZARELLA_BLEND_SOURCE,
  };
  assert(mozzarella_compositor_draw(&comp, &frame, &out, &err));
  assert(memcmp(out, red, 4) == 0 && memcmp(out + 4, blue, 4) == 0);

  comp = (mozzarella_compositor_t){0};
  err = (string){0};
  assert(mozzarella_compositor_init(arena, 2, 1, &comp, &err));
  const u8 backdrop[] = {255, 0, 0, 255, 0, 0, 0, 0};
  const u8 overlay[] = {0, 0, 255, 128, 0, 255, 0, 128};
  frame = (mozzarella_raw_frame_t){
      .pixels = backdrop,
      .width = 2,
      .height = 1,
      .delay_den = 1,
      .blend = MOZZARELLA_BLEND_SOURCE,
  };
  assert(mozzarella_compositor_draw(&comp, &frame, &out, &err));
  frame = (mozzarella_raw_frame_t){
      .pixels = overlay,
      .width = 2,
      .height = 1,
      .delay_den = 1,
      .blend = MOZZARELLA_BLEND_OVER,
  };
  assert(mozzarella_compositor_draw(&comp, &frame, &out, &err));
  const u8 blended[] = {127, 0, 128, 255, 0, 255, 0, 128};
  assert(memcmp(out, blended, 8) == 0);

  frame = (mozzarella_raw_frame_t){
      .pixels = red,
      .x = 2,
      .width = 1,
      .height = 1,
      .delay_den = 1,
      .blend = MOZZARELLA_BLEND_SOURCE,
  };
  err = (string){0};
  assert(!mozzarella_compositor_draw(&comp, &frame, &out, &err));
  assert(out == null && err.len > 0);

  frame.width = 0;
  frame.x = 0;
  err = (string){0};
  assert(!mozzarella_compositor_draw(&comp, &frame, &out, &err));
  assert(out == null && err.len > 0);

  frame.width = 1;
  frame.delay_den = 0;
  err = (string){0};
  assert(!mozzarella_compositor_draw(&comp, &frame, &out, &err));
  assert(out == null && err.len > 0);

  frame.delay_den = 1;
  frame.disposal = (mozzarella_disposal_t)9;
  err = (string){0};
  assert(!mozzarella_compositor_draw(&comp, &frame, &out, &err));
  assert(out == null && err.len > 0);

  frame.disposal = MOZZARELLA_DISPOSAL_NONE;
  frame.blend = (mozzarella_blend_t)9;
  err = (string){0};
  assert(!mozzarella_compositor_draw(&comp, &frame, &out, &err));
  assert(out == null && err.len > 0);

  err = (string){0};
  assert(!mozzarella_compositor_draw(&comp, null, &out, &err));
  assert(out == null && err.len > 0);

  arena_free(arena);
  return 0;
}
