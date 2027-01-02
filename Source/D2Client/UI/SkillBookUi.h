#pragma once
// Redivivus: the Skill Book, a page on the left of the screen that lists the skills the player has learned from books, with the level
// and the experience of each. A skill is drawn as its icon, its name and short description, its level and an experience bar.

#include "Source/D2Headers/d2_platform.h"

struct D2UIMouseMsgStrc;
struct D2UnitStrc;
struct D2SkillStrc;

namespace D2Client::UI::SkillBookUi {

int32_t IsOpen();
void Toggle();
// bSetBorder: also tell the world the left panel is gone (it moves back). Pass 0 when another panel takes the place and sets it itself.
void Close(int32_t bSetBorder);
// Drawn in the left region of the screen.
void Draw();
// The experience bar of a skill of the player: how far the skill is from its next level, 0 to 100, or -1 for a skill without one.
int32_t GetExperiencePercent(D2UnitStrc * pUnit, D2SkillStrc * pSkill);

} // namespace D2Client::UI::SkillBookUi
