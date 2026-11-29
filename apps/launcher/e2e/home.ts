// A test's PAPERBOAT_HOME: a fresh folder, by its real path, short enough for the runtimes' sockets.
// macOS: tmpdir() is /var/folders/…/T/, long enough that a kernel's <home>/state/leases/<id>/ipc/runtime.sock
// passes sun_path's 104 bytes (python: "AF_UNIX path too long"), so /tmp there; and /tmp and /var are links to
// /private/…, which paperboatd shows resolved, so the tests expect paths as it shows them.
import {mkdtempSync, realpathSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';

export const tempHome = (prefix: string) => realpathSync(mkdtempSync(join(process.platform === 'darwin' ? '/tmp' : tmpdir(), prefix)));
