/*
 * The dlfl Python module, built into TopMod. These calls need no Python
 * header, so that only the files that run Python include it.
 */

#ifndef _DLFL_MODULE_HH_
#define _DLFL_MODULE_HH_

#include <string>

namespace DLFL { class DLFLObject; }

namespace PyDLFL {

  // Starts Python, with the dlfl module built in. Python then stays until the
  // program ends; a second call does nothing. If Python can't start, returns
  // false and puts the reason in *error.
  bool start(std::string *error = nullptr);

  // In the window, load() asks the window for the file, and the module never
  // creates or deletes the window's model.
  void useGUI(bool gui);

  // The model the commands change. A null pointer means none.
  void setObject(DLFL::DLFLObject *obj);
  DLFL::DLFLObject *object();

} // namespace PyDLFL

#endif // _DLFL_MODULE_HH_
