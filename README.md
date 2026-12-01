# Michi

Michi is a small native Haiku project-progress tracker with a Deskbar replicant.

Projects are stored as individual files with BFS attributes. The application is
written against the Haiku API in C++17.

## Build

On Haiku, run:

```sh
make
make install
```

`make install` copies `michi` into the user's non-packaged applications
directory and refreshes its MIME metadata. Set `INSTALL_DIR` to override the
destination. `make hpkg` builds `michi-<version>-<revision>-<arch>.hpkg` in the
source directory, using the architecture reported by `getarch`.

The interactive build script, `build.sh`, asks any running copy of michi to
quit before running `make clean`.

Launch `michi` once to install its Deskbar item. Closing the main window leaves
the Deskbar item installed; hovering over it shows the current project count.
Choose **Quit** from its context menu to remove it.

## Project data

Michi keeps one file per project in the user's Haiku non-packaged data directory
under `Michi/Projects`. Notes are the UTF-8 file contents; the name, progress,
colour, created time, and modified time use `MCHI:*` BFS attributes. Settings
are stored as a flattened `BMessage` in the user's settings directory. Project
names are unique regardless of letter case; entering an existing name offers to
open that project for editing instead.

The default ordering is modified time, oldest first. Settings can switch
between created or modified time and reverse the direction. The main window can
filter projects by completion, by whether they were modified today, or by
whether they were modified within the last 30 days.
The **Search** field narrows the list by project name as you type. It ignores
letter case and works alongside the selected filter. Click the trash icon
beside Search to clear the text and see all projects allowed by that filter.

Double-click a project to edit it, or right-click it for Edit and Delete actions.
The bottom-right **Replicant** button offers two-project, five-project, and large
read-only displays. Enable **Show Replicants** in Deskbar, then drag the display's
corner handle onto the Desktop. Each replicant keeps the Search text and Filter
selected when its preview was opened. Replicants refresh when projects are added,
edited, or removed, and also check for changes every 30 seconds.

The SVG in `artwork/` is the editable icon source. The Deskbar item draws the
same winding-path mark with native Haiku drawing calls so it remains sharp at
any Deskbar size.

The search button uses `resources/clear-search.png`, bundled in the executable.
After editing `artwork/clear-search.svg`, regenerate the PNG with
`rsvg-convert -o resources/clear-search.png artwork/clear-search.svg`.

