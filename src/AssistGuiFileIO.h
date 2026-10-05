#pragma once

#include <string>

namespace assist::app::gui {

void loadModel(const std::string & filename);
void loadView(const std::string & scene);
void loadFromFile(const std::string & filename);

bool saveModel(const std::string & filename);
bool saveView(const std::string & scene);
void saveToFile(const std::string & filename);

} // namespace assist::app::gui
