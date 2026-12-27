# Contributing to PortPilot

For a bug report, include the version, Windows build, steps to reproduce, expected behavior and observed result. Replace usernames, private paths, process names and addresses in shared logs with examples. Report truncated text with the display scaling percentage and window size.

For changes, keep Windows collection separate from the CLI and desktop UI. Add a repeatable test for any changed behavior. Follow the build and test commands in [README.md](README.md). Local Windows testing uses temporary sockets on 127.0.0.1. It does not require MySQL.

Please keep pull requests focused. Include the test command and result, and a screenshot for visible UI changes. Leave binaries and local event logs out of commits.
