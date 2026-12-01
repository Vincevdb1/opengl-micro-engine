// Makes engine::executableDirectory() return "/".
Module.preRun = Module.preRun || [];
Module.preRun.push(() => FS.symlink('/index', '/proc/self/exe'));
