# AGENTS.md

---

## 🚀 Build, Upload, Lint, and Test Workflow

This repository contains both Arduino/ESP32 C++ firmware and Python asyncio-based client code for interacting with a Wyoming ASR server. Use the following practices when building, testing, or extending this codebase.

### 1. Building & Uploading Arduino/ESP32 Firmware
- **Open `wyoming_esp32_transcription.ino` in Arduino IDE or PlatformIO.**
- Select the correct ESP32 board ("ESP32 Dev Module" or similar).
- Attach your target device and choose the correct port.
- Click **Upload** to compile and flash.
- The default Serial Monitor baud rate is **115200**.

#### Running a single C++ test:
- There are no automated tests; to test a function (e.g., `test_file_io`), call it from `setup()` in the .ino file and observe the Serial console.
- Example:
    ```cpp
    void setup() {
      Serial.begin(115200);
      ...
      test_file_io("/testfile.txt");
    }
    ```
- Remove or disable such calls after validation.

### 2. Python Client: Running, Linting, and Testing
- **Install dependencies:**
    ```sh
    pip install -r requirements.txt  # if present
    pip install wyoming aiofiles     # if not present
    ```
- **Lint code:**
    ```sh
    pylint ha_wyoming.py
    flake8 ha_wyoming.py
    ```
  (add `black ha_wyoming.py` for auto-formatting if desired)
- **Run the Python transcription client:**
    ```sh
    python ha_wyoming.py
    ```
- No automated tests are included for Python; to test specific logic, add calls under `if __name__ == "__main__":` and observe console output.

---

## 🛠️ Code Style & Quality Guidelines

### Imports and Includes
#### Arduino/C++:
- Use `#include` syntax for all headers. User/local headers: double quotes, STL/system: angle brackets.
- Guard all `.h` files with `#ifndef/define/endif` macro.
- Prefer this order: standard library, Arduino libraries, then local headers.
#### Python:
- Use absolute imports relative to project root.
- Standard library imports at the top, followed by third-party, then local modules.
- Group imports as per [PEP8](https://pep8.org/#imports).

### File Layout & Structure
- **C++:** Keep header files for declarations. Source files implement logic. Place main code in `.ino`.
- **Python:** Each module should be <500 lines. Use `async def` for I/O operations and event loops.

### Formatting
- **Indentation:** 2 spaces or tabs for C++; stick to file convention. Python: 4 spaces per PEP8.
- **Braces:** C++: Braces on next line after `if`, functions, etc.
- **Whitespace:** Add blank lines between functions and logic units.
- **Maximum line length:** C++: 120 (soft), Python: 88 (black) or 120 (pylint suggestion).

### Types & Best Practices
#### C++:
- Prefer explicit typing (`uint8_t`, `const char*`, `String`, `size_t`).
- Use `const` where possible for safety.
- Functions returning a result should use explicit types (e.g., `bool`, `size_t`).
- Use `String` for Arduino APIs, `std::list` if STL is needed and supported.
#### Python:
- Use type hints for all function arguments and return types (Python 3.8+).
- Use built-in `async`/`await` for operations with the Wyoming server.

### Naming Conventions
- **C++:**
    - Functions: snake_case or camelCase; stay consistent within a file/module.
    - Local variables: camelCase; constants/macros: ALL_CAPS.
    - Structs: PascalCase.
- **Python:**
    - Functions, variables: `snake_case`
    - Classes: `PascalCase`
    - Constants: `ALL_CAPS`

### Error Handling
- **C++:**
    - No exceptions. Use Serial logging (`Serial.println(...)`) on error, return on error/failure when possible.
    - Always log and return early on fatal errors.
- **Python:**
    - Use idiomatic `raise` or `return None`/`False` for expected error; use logging/print for information.
    - Catch and log exceptions at the outermost async layer.

### Comments & Documentation
- Add file/module docblocks at the top of `.h`/`.py` files where possible.
- For C++ header files, document each struct/function declaration (purpose, args, return values).
- For Python, use docstrings on each function and class. One-liners for small helpers, full block for public API.
- Comment tricky protocol details or edge cases inline.

### Function Design and Complexity
- **C++:** Keep functions short, single-purpose, avoid passing ambiguous states. Split complex logic into multiple statics if needed.
- **Python:** Keep coroutines simple, use helpers for code reuse.

### Testing New Code
- **C++:** Add temporary direct calls to new functions in setup(); validate via Serial output. Remove afterward.
- **Python:** Add calls under `if __name__ == "__main__"`, run the script, and validate terminal output.

### Adding New Files
- New modules: add both `.h` and `.cpp` for C++ code. Use header guards. Avoid namespaces unless necessary.
- Python: favor one class/script per file unless very small helpers. Use main-guard.

### Platform/Env Compatibility
- **C++:** Stick to ESP32-compatible Arduino libraries. Avoid C++17+ features.
- **Python:** Use only stdlib and widely available PyPI libs. Avoid OS-specific features; ASGI is not required.

### Serial Output and Debugging
- C++: Use `Serial.println`/`Serial.printf` for debug. Remove debug prints before merge, or wrap in preprocessor guards.
- Python: Use `print` or `logging` for IO and errors; use logging module if you add more modules.

---

## AI Agent & Editor Instructions
- No `.cursor/rules/`, `.cursorrules`, or `.github/copilot-instructions.md` detected as of this version. If these are introduced, add a summary to this document.

---

**Summary/Checklist:**
- [ ] Build ESP32 code with Arduino IDE/PlatformIO, monitor at 115200 baud.
- [ ] Manually test functions by adding code in `setup()`; verify in Serial Monitor.
- [ ] Lint Python code with flake8/pylint; run with python3.
- [ ] Document all new significant code and protocol interactions.
- [ ] Add/remove temporary tests promptly after use.
- [ ] No automatic testing pipeline present.
- [ ] Update agent/code editor rules here if added in the future.

---

> Last updated January 2026 by AI code agent. Please update if code or conventions change.
