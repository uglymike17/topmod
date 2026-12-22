/*
 * The dlfl Python module, built into TopMod. These calls need no Python
 * header, so that only the files that run Python include it.
 */

#ifndef _DLFL_MODULE_HH_
#define _DLFL_MODULE_HH_

#include <functional>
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

  // In the window, load() reads the file through this call: first with read
  // false, to check the file, then with read true. It gives why the file
  // can't be read, or an empty text. The file name and the text are UTF-8.
  using Loader = std::function<std::string(const std::string &fileName, bool read)>;
  void setLoader(Loader loader);

  // In the window: called once, just before a command first changes the
  // window's model, and then forgotten. The window keeps an undo step there
  // and clears its selection; each run of a script sets the hook again.
  void setChangeHook(std::function<void()> hook);

} // namespace PyDLFL

#endif // _DLFL_MODULE_HH_
