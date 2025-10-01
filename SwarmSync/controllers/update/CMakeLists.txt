add_library(footbot MODULE footbot.h footbot.cpp)
target_link_libraries(footbot
  argos3core_simulator
  argos3plugin_simulator_footbot
  argos3plugin_simulator_genericrobot)

add_library(updater MODULE updater.h updater.cpp)
target_link_libraries(updater
  argos3core_simulator
  argos3plugin_simulator_footbot
  argos3plugin_simulator_genericrobot)

add_library(eyebot MODULE eyebot.h eyebot.cpp)
target_link_libraries(eyebot
  argos3core_simulator
  argos3plugin_simulator_eyebot
  argos3plugin_simulator_genericrobot)