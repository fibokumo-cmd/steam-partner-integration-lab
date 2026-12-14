# Software factory workflow

The repository's software-factory workflow turns the two standalone C++ demonstrations into a tested, downloadable Linux package.

## Run it

1. Open the repository's **Actions** tab.
2. Select **Software factory — build, test and package**.
3. Select **Run workflow** on the `main` branch.
4. Wait for both CMake builds and both CTest suites to pass.
5. Open the completed run and download the `steam-partner-integration-lab-linux-<commit>` artifact.

The workflow also runs when a version tag matching `v*` is pushed.

## What it does

- Checks out the exact source commit.
- Configures and builds the root C++17 diagnostics project.
- Runs its CTest suite.
- Configures and builds the C++ platform-adapter demo.
- Runs its CTest suite.
- Packages both Linux executables with the repository README and a build manifest.
- Generates SHA-256 checksums and uploads a 30-day GitHub Actions artifact.

## Reproducibility and scope

The manifest records the source commit and workflow run so the artifact can be traced to its inputs. The checksum file detects accidental changes to packaged files. Re-running the workflow for the same commit uses the same source revision, but bit-for-bit reproducibility is not yet guaranteed because the runner image and compiler toolchain are not pinned to immutable digests.

These executables are educational diagnostics and mock-platform demonstrations. The package does not include the Steamworks SDK, authenticate Steam users, or contact Valve services. It is a build artifact, not a hosted Partner Support Desk deployment.

## Next engineering increments

- Pin compiler/toolchain versions and build container images by digest.
- Add Windows and macOS package jobs.
- Generate an SBOM and scan dependencies.
- Sign release artifacts and publish versioned GitHub Releases.
- Add an isolated demo deployment only after the API's production security gaps are addressed.
