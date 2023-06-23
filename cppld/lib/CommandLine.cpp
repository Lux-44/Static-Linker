
#include <string>
/*
- `-o <output>`/`--output=<output>` – set the output file name, default to `a.out`
- `-e <symbol>`/`--entry=<symbol>` – set entry symbol, default to `_start`.
- `<file>` – link against `<file>`.
- `-l <namespec>`/`--library=<namespec>` – if shared linking is enabled, try linking against `lib<namespec>.so`, if this fails or otherwise, link against `lib<namespec>.a`; search the library path in the order specified on the command line.
- `-L <path>`/`--library-path=<path>` – add `<path>` to the library search path. All `-L` options apply to all `-l` options.
- `-Bstatic`/`-dn`/`-non_shared`/`-static` – disable linking against shared libraries *for subsequently following `-l` options*.
- `-Bdynamic`/`-dy`/`-call_shared` – enable linking against shared libraries *for subsequently following `-l` options*.
- `--push-state`/`--pop-state` – store/restore the state of `-Bstatic`/`-Bdynamic` to/from an internal stack.
- `--eh-frame-hdr`/`--no-eh-frame-hdr` – enable/disable generation of `.eh_frame_hdr` section (default to no).
- `--build-id`/`--build-id=none` – check that only the supported build id type (`none`) is used, ignore otherwise.
- `-z <keyword>`
    - `now` – ignore.
    - `noexecstack` – ignore. (You should never generate executables with executable stack.)
    - You do not need to support other keywords (error when unsupported).
- `--start-group`/`--end-group` – ignore. (We relax the GNU semantics and treat all specified options as if they were in a group. The order of arguments does not matter with regard to back references now.)
- `--plugin`/`--plugin-opt` – ignore.
- `--add-needed`/`--no-add-needed` – ignore.
- `--as-needed`/`--no-as-needed` – ignore.
- `--dynamic-linker=<file>`/`--no-dynamic-linker` – ignore.
- `-nostdlib` – ignore. Do not add default library paths in any case.
- `-m` – ignore.
- `--hash-style` – ignore.*/

struct Settings {
    std::string outFile{"a.out"};
    std::string entrySymbol{"_start"};
};

int main(int argc, const char* argv[]) {
    Settings settings;
    for (int i{1}; i < argc; ++i) {
    }
}