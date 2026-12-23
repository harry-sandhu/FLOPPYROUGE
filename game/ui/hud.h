#pragma once
#include "../player/player.h"
#include "../bosses/boss.h"

class Dungeon;
struct Room;

namespace HUD {
    void DrawHealthBar(const Player& player, float time);
    void DrawRunStatus(const Dungeon& dungeon, const Player& player, const Room& room, const Boss* boss);
    void DrawTitleScreen();
    void DrawFloorTransition(int floor, int maxFloors, const char* treasureLine, bool canContinue);
    void DrawGameOverBanner(int floorReached, int coinsCollected);
    void DrawRoomClearedBanner();
    void DrawBossHealthBar(const Boss& boss, const char* bossName, float time);
    void DrawFloorMap(const Dungeon& dungeon, const Player& player);
    void DrawItemPreview(const char* name, const char* desc);
    void DrawPauseScreen(const Player& player);
}
