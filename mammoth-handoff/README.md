# Mammoth Windows 7 handoff

The Codex patch targets upstream commit `097a2c3a077df104c771fd85e4707ed8030b0579` (tag `rust-v0.174.0-alpha.17`). It records the locally built Codex state that reached a working Work conversation on Windows 7. Local PowerShell execution still fails with `0xC0000142`.

VxKex compatibility source is on the `mammoth-compat` branch of this repository. The tested VxKex revision was `bab47c98dc7719b0878e73ba7b905bc9137d66eb`.

Build on a Windows machine with Rust 1.99.1, MSVC and the Windows SDK. The laptop can take the compiled executable for a test while its local command runner is being fixed.

```powershell
git config --global core.longpaths true
$env:CARGO_NET_GIT_FETCH_WITH_CLI = 'true'
git clone --branch codex-device-auth-diagnostics https://github.com/AtamanM1/VxKex-NEXT.git mammoth-handoff
git -c core.longpaths=true clone --depth 1 --branch rust-v0.174.0-alpha.17 https://github.com/openai/codex.git codex
$patch = (Resolve-Path .\mammoth-handoff\mammoth-handoff\codex-win7.patch).Path
git -C codex apply --check $patch
if ($LASTEXITCODE -ne 0) { throw 'Patch check failed' }
git -C codex apply $patch
if ($LASTEXITCODE -ne 0) { throw 'Patch application failed' }
Set-Location .\codex\codex-rs
cargo +1.99.1 build --profile dev-small --target x86_64-pc-windows-msvc -p codex-cli --bin codex
```

With the default Cargo output directory, the executable is `target\x86_64-pc-windows-msvc\dev-small\codex.exe`. The desktop app and its account data are supplied separately.
