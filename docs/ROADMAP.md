# GalaxyCTR Development Roadmap

This file tracks the work planned for GalaxyCTR. It gives contributors a shared view of the areas that need attention; it does not set release dates or promise that every item will ship.

## Project status

GalaxyCTR is a public beta for the New Nintendo 3DS family. The current performance target is 30 FPS, although demanding areas may run below it.

## Stability and compatibility

The game needs more testing across galaxies and gameplay situations. Work in this area includes:

- Reproducing and fixing reported crashes and gameplay bugs.
- Checking menus, saves, loading and transitions.
- Testing different galaxies and missions on real hardware.
- Checking fixes against earlier bugs so they don't return.

## Graphics and rendering

The 3DS version still differs visually from the Wii game. The work here is to identify those differences and address them where the hardware and current renderer allow it.

- Investigate rendering errors and visual inconsistencies.
- Improve lighting, shadows, transparency and visual effects.
- Look into effects or rendering features that are missing or simplified.
- Test changes in more than one area of the game.

## Performance and memory

The 30 FPS target remains a work in progress. Before changing code, contributors should identify where a slowdown comes from.

- Profile CPU and GPU workload.
- Check performance in demanding galaxies and scenes.
- Review resource loading and memory use.
- Reduce avoidable work in the rendering and game loops.

## Gameplay and missing features

Some parts of the original game may still behave differently or be absent in the port.

- Record differences from the Wii version.
- Reproduce issues in specific missions or situations.
- Investigate missing or simplified gameplay, audio and visual behavior.
- Test proposed fixes in the areas they affect.

## Builder and development tools

Contributors should be able to build and test the project without unnecessary setup problems.

- Fix builder errors and improve diagnostic output.
- Check the build process on supported desktop platforms.
- Review asset conversion and packaging.
- Improve the instructions for setting up a development environment.

## Testing and documentation

Good reports save development time. Include the console model, game area, steps to reproduce an issue and relevant logs or screenshots whenever possible.

- Expand the test checklist.
- Keep setup and troubleshooting instructions up to date.
- Document technical findings and known limitations.
- Triage reports and link work to the relevant issues.

## Contributing

You don't need to be a programmer to help. Testing, research, graphics investigation, documentation and builder feedback are all useful contributions. AI-assisted development is welcome, but contributors should review and test the changes they submit.

Before opening a contribution, read [CONTRIBUTING.md](CONTRIBUTING.md) and check the existing issues so work doesn't overlap.

---

The order above reflects broad areas of work, not a fixed schedule. Priorities can change as testing uncovers problems and contributors take on tasks.
