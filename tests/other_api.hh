// A graphics API that this system never has, for the tests of what the program says then

#ifndef OTHER_API_HH
#define OTHER_API_HH

#include <QRhiWidget>

// Not Direct3D on macOS: Qt gives a window for that nothing to paint on there, and
// then crashes.
inline QRhiWidget::Api otherApi() {
#ifdef Q_OS_MACOS
  return QRhiWidget::Api::Vulkan;
#else
  return QRhiWidget::Api::Metal;
#endif
}

#endif
