// Exercise the actual input pump and key-definition menu with short taps.
#define main gav_application_main
#include "../main.cpp"
#undef main
#include <cassert>
static void event(Uint32 type, SDL_Keycode key, bool repeat = false) {
  SDL_Event e = {};
  e.type = type;
  e.key.keysym.sym = key;
  e.key.repeat = repeat;
  assert(SDL_PushEvent(&e) == 1);
}
int main(int argc, char **argv) {
  assert(argc == 2);
  configuration.configPath = argv[1];
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK) == 0);
  configuration.sound = false;
  setThemeDir("themes");
  controlsArray = new ControlsArray();
  applyConfiguration();
  SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
  InputState input;
  Menu parent;
  MenuKeys keys(0);
  std::stack<Menu *> menus;
  menus.push(&parent);
  menus.push(&keys);
  // Entry through Return release must not become a binding.
  event(SDL_KEYUP, SDLK_RETURN);
  input.getInput();
  keys.execute(&input, menus);
  const SDL_Keycode bindings[] = {SDLK_a, SDLK_d, SDLK_w, SDLK_j, SDLK_l, SDLK_i};
  for (int i = 0; i < 6; ++i) {
    // Down/up and unrelated events all happen before the slower menu draw.
    event(SDL_KEYDOWN, bindings[i]);
    input.getInput();
    event(SDL_KEYDOWN, bindings[i], true);
    input.getInput();
    event(SDL_KEYUP, bindings[i]);
    input.getInput();
    SDL_Event motion = {};
    motion.type = SDL_MOUSEMOTION;
    SDL_PushEvent(&motion);
    input.getInput();
    keys.execute(&input, menus);
    controls_t c = controlsArray->getControls(i / 3);
    int actual = i % 3 == 0 ? c.left_key : (i % 3 == 1 ? c.right_key : c.jump_key);
    if (actual != bindings[i]) {
      fprintf(stderr, "FAIL: short tap %d was missed\n", i + 1);
      return 1;
    }
  }
  assert(menus.size() == 1);
  // A fresh controls array and configuration load simulate the next launch.
  delete controlsArray;
  controlsArray = new ControlsArray();
  if (configuration.loadConfiguration() != 0) {
    fprintf(stderr, "FAIL: key definitions were not saved\n");
    return 1;
  }
  for (int i = 0; i < 6; ++i) {
    controls_t c = controlsArray->getControls(i / 3);
    int actual = i % 3 == 0 ? c.left_key : (i % 3 == 1 ? c.right_key : c.jump_key);
    if (actual != bindings[i]) {
      fprintf(stderr, "FAIL: binding %d was not restored\n", i + 1);
      return 1;
    }
  }
  menus.push(&keys);
  // Several complete taps may arrive between menu draws; preserve their order.
  for (int i = 0; i < 6; ++i) {
    event(SDL_KEYDOWN, bindings[i]);
    event(SDL_KEYUP, bindings[i]);
  }
  input.getInput();
  keys.execute(&input, menus);
  assert(menus.size() == 1);
  // Idle input must not replay the previous press on entering again.
  menus.push(&keys);
  input.getInput();
  keys.execute(&input, menus);
  assert(menus.size() == 2);
  // Enter through the real MenuRoot dispatch, with old navigation presses queued.
  class MenuInput : public InputState {
  public:
    Uint8 held[SDL_NUM_SCANCODES];
    MenuInput() { memset(held, 0, sizeof(held)); }
    const Uint8 *getKeyState() { return held; }
  } menuInput;
  MenuRoot root;
  Menu entry;
  MenuKeys redefine(0);
  MenuItemSubMenu define(&redefine, "Define keys");
  entry.add(&define);
  root.add(&entry);
  event(SDL_KEYDOWN, SDLK_DOWN);
  event(SDL_KEYUP, SDLK_DOWN);
  event(SDL_KEYDOWN, SDLK_RETURN);
  menuInput.getInput();
  menuInput.held[SDL_SCANCODE_RETURN] = 1;
  root.execute(&menuInput);
  event(SDL_KEYUP, SDLK_RETURN);
  menuInput.getInput();
  menuInput.held[SDL_SCANCODE_RETURN] = 0;
  root.execute(&menuInput);
  controls_t original = controlsArray->getControls(0);
  for (int i = 0; i < 10; ++i) {
    menuInput.getInput();
    root.execute(&menuInput);
  }
  assert(controlsArray->getControls(0).left_key == original.left_key);
  // Each single tap advances exactly one binding after entry.
  event(SDL_KEYDOWN, SDLK_q);
  event(SDL_KEYUP, SDLK_q);
  menuInput.getInput();
  root.execute(&menuInput);
  assert(controlsArray->getControls(0).left_key == SDLK_q);
  assert(controlsArray->getControls(0).right_key == original.right_key);
  puts("Short taps, repeats, batched bindings and real menu-entry input clearing passed");
  return 0;
}
