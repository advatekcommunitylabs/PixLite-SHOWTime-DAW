# Contributing to PixLite Mk3

Report reproducible bugs in GitHub Issues. Include the plug-in version,
operating system, host, steps and expected result. Remove personal details,
device identifiers and credentials from any examples before posting.

Start with the [build guide](docs/development/BUILD.md). Keep format-specific
changes in the AU or VST3 entry point. Use the shared code for behaviour,
state and interface changes. Preserve existing host IDs, parameter order
and English automation names. Follow the [language checklist](LOCALISATION.md)
when changing editor text.

Add a regression test for behaviour changes. Run CTest and record the commit,
platform and host used. Distinguish fixtures, host tests and physical output.
Keep private protocol references, credentials, builds, DAW sessions and logs
outside Git. Use the [Mac](MACOS_TEST_PLAN.md) and [Windows](WINDOWS_TEST_PLAN.md)
checklists for host testing.
