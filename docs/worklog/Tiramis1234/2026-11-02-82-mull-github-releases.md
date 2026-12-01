# chore(ci): install Mull from GitHub Releases

- **Date:** 2026-11-02
- **Author:** @Tiramis1234
- **Issue:** #82
- **PR:** #83

## What was done

- The `mutation` job failed in every code PR because Mull's Cloudsmith repository started returning `402 Payment Required`.
- The job now installs the pinned Mull 0.36.0 `.deb` packages from GitHub Releases. Decision in ADR-0016.

## Interesting code

`.github/workflows/ci.yml` — the pinned packages that replaced the Cloudsmith setup script.

```bash
base=https://github.com/mull-project/mull/releases/download/0.36.0
curl -fsSLO "$base/Mull-0.36.0-ubuntu-amd64-24.04.deb"
curl -fsSLO "$base/Mull-18-0.36.0-LLVM-18.1.3-ubuntu-amd64-24.04.deb"
sudo apt-get install -y ./Mull-0.36.0-ubuntu-amd64-24.04.deb ./Mull-18-0.36.0-LLVM-18.1.3-ubuntu-amd64-24.04.deb
```
