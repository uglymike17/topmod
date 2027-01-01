/*
 * The dlfl Python module, built into TopMod27. These calls need no Python
 * header, so that only the files that run Python include it.
 */

#ifndef _DLFL_MODULE_HH_
#define _DLFL_MODULE_HH_

#include <Description.hh>

#include <functional>
#include <string>

namespace DLFL { class DLFLObject; }

namespace PyDLFL {

  // Starts Python, with the dlfl module built in. Python then stays until the
  // program ends; a second call does nothing. If Python can't start, returns
  // false and puts the reason in *error.
  //
  // With a home folder, Python runs only from there: its library is the
  // archive bundledLibrary() names, and its extension modules are those in
  // that folder. On Windows the archive is in the home folder itself, as in
  // python.org's embeddable package; on macOS the home folder is
  // TopMod27.app/Contents: <home>/Resources/python3XY.zip, and the extension
  // modules in <home>/Frameworks/python/lib-dynload; elsewhere the home
  // folder is a prefix, as /usr is: <home>/lib/python3XY.zip, and the
  // extension modules in <home>/lib/python3.Y/lib-dynload. Python then reads no environment
  // variables (PYTHONHOME, PYTHONPATH and the others), no registry and no
  // user site-packages. Without one, Python finds itself as it is installed.
  bool start(std::string *error = nullptr, const std::wstring &home = std::wstring());

  // The library archive of a Python that comes with the program, as in
  // python.org's embeddable package: python312.zip for Python 3.12
  // (see start())
  std::wstring bundledLibrary();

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

  // In the window: gives one of the texts of DLFLOpenEdges.hh, as UTF-8, in
  // the language of the window
  using Translator = std::function<std::string(const char *text)>;
  void setTranslator(Translator translate);

  // In the window: called once, just before a command first changes the
  // window's model, and then forgotten. The window keeps an undo step there
  // and clears its selection; each run of a script sets the hook again. It
  // gives why the window can't keep that step, or an empty text: then the
  // command raises dlfl.error and changes nothing. The text is UTF-8.
  using ChangeHook = std::function<std::string()>;
  void setChangeHook(ChangeHook hook);

  // In the window: createMesh() asks it before it makes a model with this many
  // faces. False stops the script there, and nothing changes.
  void setMeshHook(std::function<bool(size_t faces)> hook);

  // What values() gives a script in place of the defaults, until it is set
  // again. A null pointer means the defaults.
  void setValues(const Shapes::Settings *settings);

} // namespace PyDLFL

#endif // _DLFL_MODULE_HH_
