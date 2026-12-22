# PasswordZ

[![License: MIT](https://img.shields.io/github/license/alexandernoahsky/PasswordZ)](LICENSE) ![C++17](https://img.shields.io/badge/C%2B%2B17-00599C?logo=cplusplus&logoColor=white) ![Qt 6](https://img.shields.io/badge/Qt_6-41CD52?logo=qt&logoColor=white)

A fast, cross-platform desktop password generator built with C++17 and Qt 6.

PasswordZ creates strong random passwords using your operating system's cryptographically secure random number generator. It shows you how strong each password is, and it keeps passwords out of your clipboard history.

<p align="center"><img src="docs/images/passwordz.png" alt="PasswordZ showing a generated password, its strength and the options" width="490"></p>

## Features

- **Secure randomness:**
  - Every character comes from `QRandomGenerator::system()`, the OS cryptographic random source (`getrandom` on Linux, `BCryptGenRandom` on Windows, `SecRandomCopyBytes` on macOS).
  - Characters are chosen uniformly, with no modulo bias.
- **Full control:**
  - Length from 4 to 256.
  - Uppercase, lowercase, numbers and symbols, each switchable on or off.
  - An option to exclude any characters you choose.
  - An option to avoid look-alike characters (`I l 1 O 0`).
- **Guaranteed variety:** you can require at least one character of every selected type. Those characters are shuffled into random positions so they don't follow a predictable pattern.
- **Strength meter:** estimated entropy in bits, with a Weak / Fair / Strong / Very strong rating.
- **Clipboard safety:**
  - Copied passwords are marked as secrets, so KDE Klipper, Windows clipboard history and Windows cloud clipboard sync skip them.
  - The clipboard is cleared automatically after 30 seconds, but only if it still holds your password.
- **Nothing written to disk:** passwords are never saved or logged. Only your option preferences are remembered.
- **Keyboard shortcuts:** Refresh (F5) to regenerate, Ctrl+C / Cmd+C to copy.

## Building

Requirements: CMake 3.19+, a C++17 compiler, Qt 6.5+ (Core, Gui, Widgets; Test for unit tests).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/PasswordZ
```

On Windows and macOS, install Qt 6 from the Qt installer and pass `-DCMAKE_PREFIX_PATH=<path-to-Qt>/6.x.x/<compiler>` to the first command.

## Testing

```bash
ctest --test-dir build --output-on-failure
```

The test suite covers:
- length limits and input validation
- character set rules and exclusions
- the guarantee of at least one character per type
- regression tests for re-enabling options
- uniqueness of generated passwords
- a statistical check that characters are evenly distributed

## Project structure

```
src/
  passwordgenerator.*   Core generation logic (Qt Core only, no GUI)
  secureclipboard.*     Clipboard copy with history hints and auto-clear
  mainwindow.*          User interface
  main.cpp
tests/
  tst_passwordgenerator.cpp
```

## Security notes

- Entropy is estimated as `length × log2(pool size)`. Requiring every character type lowers this very slightly.
- Clipboard history hints are respected by KDE and Windows. Other clipboard managers may ignore them.
- Passwords are held in normal process memory while displayed. Like most desktop apps, PasswordZ cannot prevent the toolkit or OS from keeping temporary copies.

## License

MIT. See [LICENSE](LICENSE).

## Contributing

Pull requests are welcome. For major changes, please open an issue first to discuss your ideas.
