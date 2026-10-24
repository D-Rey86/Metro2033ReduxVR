# Experimental local launcher

`launch_metro_isolated.py --config <local-config.json>` starts a separate game
copy with a persistent private save/settings profile. It needs Windows, Python
3.11 or newer, and Frida. The example JSON describes the required paths; copy
it outside the repository and point both seed folders at verified backups of
the corresponding `4A Games/Metro 2033` folders. Game binaries and personal
saves remain local. An optional `fridaDirectory` can supply a private dependency
folder without changing the system Python installation.

The launcher checks the executable SHA-256 and optionally `modSha256`, refuses
to launch while another Metro process exists, and seeds each profile once.
Switch versions by exiting the game and using the other launcher's config.
Existing profiles are never reseeded. Each launch writes a receipt and bounded
file-path evidence under `logDirectory`.

The Frida supervisor redirects shell folders, Win32 file paths, and native NT
opens/queries/renames for Metro's original Documents/AppData game folders. A
Windows job closes the owned child if the supervisor exits or loses its session;
an isolation-script error also closes the child. Keep the launcher running for
the game session. It does not change Windows folder settings or Steam branches.

The user's selected OpenVR runtime is used by default. `runtimeRegistry` is an
optional **autonomous-test-only** override; omit it from normal user shortcuts.
No simulator, pose injection, gameplay latch, or diagnostic render hook is
installed by this launcher. Keep a verified original-profile hash manifest and
audit it after local trials, as the porting notes describe.
