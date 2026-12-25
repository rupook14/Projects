#pragma once

enum class Sound { Move, Tile, Cheese, Trap, GameOver };
bool setupGameAudio();
void playSound(Sound sound);

void SetDashboardVolume(int percent);
int GetDashboardVolume();
