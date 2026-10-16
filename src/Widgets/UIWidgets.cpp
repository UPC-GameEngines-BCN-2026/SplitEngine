#include "UIWidgets.h"

#include "Utility/FileSystem.h"

bool UIWidgets::showingScene = false;
char UIWidgets::filterBuf[128] = {};
fs::path UIWidgets::selected{};
std::vector<Asset> UIWidgets::assetsFromFiles{};
std::vector<Asset> UIWidgets::assetsFromScene{};
std::vector<int> UIWidgets::visible{};