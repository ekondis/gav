#ifndef GAV_MENU_GAMEPLAY_H
#define GAV_MENU_GAMEPLAY_H
#include "MenuItem.h"
#include "globals.h"
class MenuItemGameplay : public MenuItem {
public:
  std::string getLabel() { return configuration.originalGameplay ? "Gameplay: Original DOS (1v1 local)" : "Gameplay: GAV"; }
  int execute(std::stack<Menu *> &) { configuration.originalGameplay=!configuration.originalGameplay; return 0; }
};
#endif
