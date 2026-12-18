Diskview
A lightweight, Linux-first disk usage analyzer built with C and Rust. Diskview aims to make it easy to discover where storage is being consumed, identify the largest files and directories across an entire filesystem tree, and explore results through a clean, configurable terminal interface.
Project status: Planning / pre-implementation. The architecture, commands, configuration and features described below are proposed targets, not currently available functionality.

Goals
- Provide an alternative to traditional disk usage tools such as ncdu.
- Scan a directory recursively and identify storage-heavy files and directories, regardless of their nesting depth.
- Separate data collection from presentation so filters do not require repeated filesystem scans.
- Offer a minimal, keyboard-driven terminal user interface (TUI).
- Explore interoperability between C and Rust while keeping the application lightweight and maintainable.
- Integrate naturally with Linux environments, including Arch Linux and CachyOS.
Planned features
View	Purpose
Explorer	Navigate immediate children of the selected directory, ordered by size.
Largest directories	Rank directories recursively by their cumulative size.
Largest files	Rank individual files across the entire scanned tree.
Direct directory usage	Rank directories by the size of their immediate files, excluding descendants.
Storage summary	Display scanned totals, counts, skipped entries and scan errors.
Directory rankings may contain overlapping totals: a parent includes its descendants. These rankings must never be summed to calculate overall storage usage. Direct directory usage provides a complementary, non-overlapping view under the selected accounting policy.
Filters
Filters should be combinable and available through both the CLI and, eventually, the TUI.
Filter	Example
Minimum / maximum size	Between 100 MiB and 10 GiB
Entry type	Files, directories or both
Extension	.iso, .mp4, .gguf
Name or path	node_modules, ~/Projects
Depth	Three levels or unlimited
Hidden entries	Show or hide dotfiles
Result limit	Top 10, 20, 50 or all
Sort order	Size ascending or descending; name
Exclusion patterns	.git, target, .venv
Size metric	Apparent size or allocated disk space
Display filters operate on an existing scan snapshot. Hiding a directory does not remove its contribution to its parent's total. Depth and result limits are display-only unless an explicit scan option is selected.

Scan exclusions prevent traversal of matching paths. They change the scope and totals of the analysis and must be clearly reported. Exclusions should be opt-in; large development caches are often precisely what users need to discover.
Filter profiles
Planned reusable profiles include general, development, multimedia, ai-models, caches, large-files and backups. Profiles are presets, not automatic deletion policies. Explicit CLI options override profile defaults.
Architecture
```mermaid
flowchart TD
    FS[Linux filesystem] --> C[C scanner]
    C --> FFI[C ABI / FFI boundary]
    FFI --> R[Rust scan snapshot and data model]
    R --> Q[Filters and rankings]
    Q --> CLI[Command-line interface]
    Q --> TUI[Ratatui interface]
    CFG[TOML configuration] --> Q
    CFG --> TUI
```
C: filesystem scanning
Use POSIX filesystem APIs to enumerate entries, inspect metadata and compute directory totals in post-order. The scanner owns traversal, error reporting and low-level filesystem accounting. It must not contain UI logic.
Rust: application layer
Rust owns the application model, CLI parsing, sorting, filtering, profiles and terminal interface. A scan snapshot is reused when switching views or changing display filters.
FFI contract
- Expose a small, versioned C ABI through a public header and fixed-width integer types.
- Use an opaque scan-result handle and explicit accessors or batched records.
- Allocate and free C-owned memory through matching C functions; wrap the handle in a Rust RAII type with Drop.
- Copy path bytes into Rust-owned values before releasing the C result. Linux paths need not be valid UTF-8; preserve their bytes using OsString and escape unsafe terminal characters when displaying them.
- Return explicit status codes and error details; never unwind across the ABI boundary.
- Keep unsafe Rust isolated in the FFI wrapper and validate lengths, pointers and ownership assumptions.
The hybrid design is an educational and architectural choice, not a claim that C is inherently faster than Rust. Benchmark before introducing additional complexity.
Proposed project structure
diskview/
├── Cargo.toml
├── build.rs
├── README.md
├── c/
│   ├── include/
│   │   └── scanner.h
│   ├── src/
│   │   └── scanner.c
│   └── tests/
├── src/
│   ├── main.rs
│   ├── lib.rs
│   ├── ffi.rs
│   ├── model.rs
│   ├── cli.rs
│   ├── filters.rs
│   ├── ranking.rs
│   ├── config.rs
│   └── ui/
│       └── mod.rs
└── tests/
    ├── scanner_integration.rs
    └── ranking_integration.rs
Technology stack
Technology	Responsibility
C (C17) / POSIX	Filesystem traversal and metadata
Rust / Cargo	Application and build orchestration
cc crate	Compile and link the C scanner from build.rs
clap	CLI arguments
ratatui / crossterm	Terminal interface and input
serde / toml	Configuration and profiles
tempfile	Isolated filesystem test fixtures
Dependencies should be introduced only when their corresponding development phase requires them.
Getting started
Prerequisites (Arch Linux / CachyOS)
sudo pacman -S --needed base-devel git rustup
rustup default stable
rustup component add rustfmt clippy
rustc --version
cargo --version
cc --version
If a working Rust toolchain is already installed, keep it rather than installing a conflicting package.
Bootstrap a new project
Run these commands only if the project has not already been initialized:
cargo new diskview --bin
cd diskview
mkdir -p c/include c/src c/tests tests
cargo add cc --build
Create the scanner header and implementation, then configure build.rs to compile the C source using the cc crate. Add the Rust FFI wrapper before exposing scanner results through the CLI.
Build and validate
Once the corresponding source files and tests exist:
cargo build
cargo test
cargo fmt --all -- --check
cargo clippy --all-targets --all-features -- -D warnings
cargo build --release
The release binary will be located at target/release/diskview. After the CLI is implemented, it can be installed locally with cargo install --path . --locked (commit Cargo.lock first).
Planned CLI usage
The following examples define the intended interface. They will not work until the relevant features have been implemented.
# Explore a directory
diskview "$HOME"

# Find the 20 largest files recursively
diskview "$HOME" --files --top 20

# Find the largest directories
diskview ~/Projects --directories --top 20

# Rank directories by direct file usage
diskview ~/Projects --directories --directory-size direct

# Combine filters
diskview "$HOME" --files --min-size 500MiB --extension iso --extension mp4 --top 20

# Hide small or unwanted entries without changing scan totals
diskview ~/Projects --hide-pattern node_modules --min-size 100MiB

# Explicitly exclude a path pattern from scanning
diskview ~/Projects --exclude-scan .git

# Select a profile or size metric
diskview "$HOME" --profile development
diskview "$HOME" --metric allocated

# Launch the terminal interface
diskview "$HOME" --tui
The proposed default is to scan the current directory when no path is supplied, include hidden entries, stay on the starting filesystem and sort by descending size. Multiple extension filters use OR semantics; different filter categories combine with AND. Size suffixes use explicit binary units (KiB, MiB, GiB) or decimal units (KB, MB, GB).
Terminal interface
The interface should prioritize meaningful storage information instead of displaying unnecessary metadata by default.
╭─ Diskview ──────────────────────────────────────────────╮
│ ~/Projects                       Allocated: 48.20 GiB  │
│ [Explorer] [Directories] [Files] [Summary]             │
├─────────────────────────────────────────────────────────┤
│ Name                         Usage               Size  │
│ > project-a                  ████████████    24.10 GiB  │
│   project-b                  ███████         14.20 GiB  │
│   project-c                  ████             8.90 GiB  │
│   Other entries              ▌                1.00 GiB  │
├─────────────────────────────────────────────────────────┤
│ j/k Navigate  Enter Open  / Search  f Filter  q Quit   │
╰─────────────────────────────────────────────────────────╯
Illustrative data only. Planned navigation includes arrow keys and Vim-style keys, view switching, search, filter editing, refresh and scan cancellation. Grouping small entries under “Other entries” must not hide their contribution to the total.
Configuration and themes
Proposed configuration location: ${XDG_CONFIG_HOME:-$HOME/.config}/diskview/config.toml.
[display]
max_entries = 20
minimum_size = "0B"
show_hidden = true
sort = "size-desc"
metric = "allocated"

[scan]
follow_symlinks = false
cross_filesystems = false

[theme]
background = "#09090B"
panel = "#30232B"
accent = "#FFC5D3"
text = "#E8DDE2"
muted = "#A69AA1"

[profiles.large-files]
entry_type = "file"
minimum_size = "1GiB"
max_entries = 50
Pink Noir is the proposed initial theme. Custom themes should support terminal-default backgrounds and configurable colors.
Filesystem correctness and safety
- Distinguish apparent file size (st_size) from allocated space (st_blocks * 512 on Linux). Define how directory metadata is included and label the metric consistently.
- Do not follow symbolic links by default. Avoid directory cycles and cross-filesystem traversal unless explicitly enabled.
- Identify hard links by device and inode; count shared allocations once in global totals and document the attribution policy for directory rankings. Use deterministic attribution for repeatable results.
- Report permission failures, vanished entries and incomplete scans rather than silently treating them as zero-byte files.
- Handle deep directory trees, integer overflow, non-UTF-8 paths, sparse files and concurrent filesystem changes.
- Treat results as a best-effort snapshot, not an atomic filesystem inventory. Allocated size is not necessarily reclaimable space on compressed, deduplicated or copy-on-write filesystems such as Btrfs.
- Keep the MVP read-only. No automatic cleanup, deletion or privilege escalation. Any future deletion feature requires separate design, confirmation and safeguards.
Development roadmap
Phase	Deliverable	Acceptance criteria
01	C scanner	Recursive traversal, metadata, directory totals and explicit errors verified against fixtures.
02	Rust FFI integration	Safe wrapper returns results and releases all C-owned memory correctly.
03	Global rankings	CLI reports largest files and directories with complete paths, configurable limits and direct/cumulative modes.
04	CLI filters	Combined filters operate on one snapshot; scan exclusions are separately reported.
05	Ratatui interface	Keyboard navigation, view switching and readable size bars.
06	Interactive filters and profiles	Change display filters without rescanning; load and validate TOML presets.
07	Themes and configuration	Pink Noir and custom colors, configurable display settings.
08	Performance and distribution	Benchmark, optimize, add progress/cancellation and document Linux installation.
First milestone
Implement phases 01–03 before expanding the interface. Given a test directory, Diskview must scan it once, return a structured snapshot to Rust, and print the 20 largest files and 20 largest directories (or fewer if unavailable). The user must be able to change the result limit. No files may be modified.
Testing strategy
Use deterministic temporary directory fixtures rather than personal files. Cover empty and nested directories, equal-size entries, hidden files, sparse files, hard links, symlinks, inaccessible paths, non-UTF-8 names and exclusions. Verify ordering, direct and cumulative totals, filter combinations and ownership across the FFI boundary. Permission tests should run without root privileges.

Use C compiler warnings and AddressSanitizer/UndefinedBehaviorSanitizer in a dedicated compatible test build. Compare results against du only with equivalent size metrics, traversal and hard-link policies. Benchmark cold and warm scans separately and record elapsed time, peak memory, entry count and filesystem type before considering parallel traversal.
Contributing
Keep changes focused on one milestone. Add tests for new behavior, document changes to the CLI or ABI, and run formatting, linting and tests before submitting a pull request. Avoid committing generated binaries, personal scan results or private filesystem paths.
License
Not selected yet. Choose a license before publishing or accepting external contributions.
