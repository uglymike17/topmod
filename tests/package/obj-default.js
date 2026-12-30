// Says which program macOS chooses for .obj files, and which copies of TopMod27 it
// knows. It checks nothing. To find out what makes TopMod27 the default on macOS 15:
//   osascript -l JavaScript tests/package/obj-default.js cube.obj "after the build"
ObjC.import('AppKit');
function run(argv) {
  const ws = $.NSWorkspace.sharedWorkspace;
  const url = $.NSURL.fileURLWithPath(argv[0]);
  const apps = ws.URLsForApplicationsToOpenURL(url);
  const names = [];
  for (let i = 0; i < apps.count; i++) names.push(apps.objectAtIndex(i).path.js);
  const standard = ws.URLForApplicationToOpenURL(url);
  const ours = names.filter(name => name.endsWith('/TopMod27.app'));
  return 'DEFAULT ' + argv[1] + ': ' + (standard.isNil() ? 'none' : standard.path.js) + '; of ' + names.length
    + ' programs, first ' + names[0] + '; TopMod27: ' + (ours.join(', ') || 'none');
}
