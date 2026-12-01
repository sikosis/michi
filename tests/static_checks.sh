#!/bin/sh
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)

for file in Constants.h Project.h Project.cpp MainWindow.cpp DeskbarView.cpp MichiApp.cpp; do
	test -f "$root/src/$file"
done

grep -q -- '-std=c++17' "$root/Makefile"
grep -q '^NAME = michi$' "$root/Makefile"
awk '
	/hey application\/x-vnd\.michi quit/ { quit = NR }
	/^[[:space:]]*make clean([[:space:]]|$)/ { clean = NR }
	END { exit !(quit && clean && quit < clean) }
' "$root/build.sh"
grep -q 'application/x-vnd.michi' "$root/resources/Michi.rdef"
grep -q 'MCHI:created' "$root/src/Project.cpp"
grep -q 'MCHI:modified' "$root/src/Project.cpp"
grep -q 'B_USER_NONPACKAGED_DATA_DIRECTORY' "$root/src/Project.cpp"
grep -q 'B_SECONDARY_MOUSE_BUTTON' "$root/src/DeskbarView.cpp"
grep -q 'FillRoundRect' "$root/src/DeskbarView.cpp"
grep -q 'B_ENTERED_VIEW' "$root/src/DeskbarView.cpp"
grep -q 'project%s' "$root/src/DeskbarView.cpp"
grep -q 'B_TRASH_DIRECTORY' "$root/src/Project.cpp"
grep -q 'SetAppHint' "$root/src/MichiApp.cpp"
grep -q 'deskbar.AddItem(&info.ref)' "$root/src/MichiApp.cpp"
grep -q 'deskbar.RemoveItem(kDeskbarItemName)' "$root/src/MichiApp.cpp"
grep -q '_EXPORT BView\* instantiate_deskbar_item' "$root/src/DeskbarView.h"
grep -Fqx '#define MICHI_VERSION "0.45"' "$root/src/Constants.h"
grep -Fqx 'PACKAGE_VERSION ?= 0.45' "$root/Makefile"
grep -Fq 'short_info = "michi v0.45"' "$root/resources/Michi.rdef"
grep -q 'major = 0' "$root/resources/Michi.rdef"
grep -q 'middle = 4' "$root/resources/Michi.rdef"
grep -q 'minor = 5,' "$root/resources/Michi.rdef"
grep -q 'src/AboutWindow.cpp' "$root/Makefile"
grep -q 'fEmptyStateInitialised' "$root/src/MainWindow.cpp"
grep -q 'Random Colour' "$root/src/ProjectEditor.cpp"
grep -q 'kMsgFilterProjects' "$root/src/MainWindow.cpp"
grep -q 'SetModificationMessage(new BMessage(kMsgSearchProjects))' "$root/src/MainWindow.cpp"
grep -A 4 'case kMsgClearSearch:' "$root/src/MainWindow.cpp" | grep -Fq 'fSearch->SetText("");'
grep -Fq 'button->SetIcon(icon.get(), 0)' "$root/src/MainWindow.cpp"
grep -Fq 'import "clear-search.png"' "$root/resources/Michi.rdef"
test -s "$root/resources/clear-search.png"
grep -Fq 'MatchesProjectFilter(project, fFilter, query)' "$root/src/MainWindow.cpp"
grep -Fq 'MatchesProjectFilter(project, fFilter, fQuery)' "$root/src/ProjectReplicantView.cpp"
grep -Fq 'AddString("project_query"' "$root/src/ProjectReplicantView.cpp"
grep -Fq 'FindString("project_query"' "$root/src/ProjectReplicantView.cpp"
grep -q 'kFilterUnfinished' "$root/src/MainWindow.cpp"
grep -q 'kFilterNewest' "$root/src/MainWindow.cpp"
grep -q 'kFilterToday' "$root/src/MainWindow.cpp"
grep -q 'StartOfToday' "$root/src/ProjectFilter.h"
grep -q 'src/ProjectReplicantView.cpp' "$root/Makefile"
grep -q 'new ProjectReplicantView' "$root/src/MainWindow.cpp"
grep -q 'BDragger' "$root/src/ProjectReplicantView.cpp"
grep -q 'B_WATCH_DIRECTORY | B_WATCH_CHILDREN' "$root/src/ProjectReplicantView.cpp"
grep -q 'B_WATCH_ATTR | B_WATCH_STAT' "$root/src/ProjectReplicantView.cpp"
grep -q 'kRefreshInterval = 30 \* 1000000' "$root/src/ProjectReplicantView.cpp"
grep -q 'fRefreshRunner.reset()' "$root/src/ProjectReplicantView.cpp"
grep -q 'B_TRANSPARENT_COLOR' "$root/src/ProjectReplicantView.cpp"
grep -q 'background.alpha = 215' "$root/src/ProjectReplicantView.cpp"
grep -q '^include $(DEVEL_DIRECTORY)/etc/makefile-engine$' "$root/Makefile"
grep -q '^all: default$' "$root/Makefile"
grep -q '^INSTALL_DIR ?= $(shell finddir B_USER_NONPACKAGED_DIRECTORY)/apps$' "$root/Makefile"
grep -q '^install ::$' "$root/Makefile"
grep -q 'mimeset -f "$(INSTALL_DIR)/$(NAME)"' "$root/Makefile"
grep -q '^hpkg: default$' "$root/Makefile"
grep -q 'install -m 755 "$(TARGET)"' "$root/Makefile"
grep -q '^PACKAGE_STAGE := $(CURDIR)/package$' "$root/Makefile"
if grep -Eq '\$\((APP_NAME|SOURCE_DIRECTORY|BUILD_DIRECTORY)\)' "$root/Makefile"; then
	echo "error: Makefile references variables not supplied by the makefile engine" >&2
	exit 1
fi
test -f "$root/packaging/PackageInfo.in"
grep -q 'version @VERSION@-@REVISION@' "$root/packaging/PackageInfo.in"
grep -q 'architecture @ARCH@' "$root/packaging/PackageInfo.in"
grep -q 'DrawString("projects"' "$root/src/ProjectReplicantView.cpp"
grep -q 'About michi' "$root/src/DeskbarView.cpp"
grep -q 'B_SECONDARY_MOUSE_BUTTON' "$root/src/MainWindow.cpp"
grep -q 'Small — 2 projects' "$root/src/MainWindow.cpp"
grep -q 'Medium — 5 projects' "$root/src/MainWindow.cpp"
grep -q 'Replicant" B_UTF8_ELLIPSIS' "$root/src/MainWindow.cpp"
grep -q 'FindByName' "$root/src/Project.cpp"
grep -q 'Edit Existing' "$root/src/MichiApp.cpp"
grep -q 'B_NAME_IN_USE' "$root/src/Project.cpp"
grep -q 'ProgressButton("25%"' "$root/src/ProjectEditor.cpp"
grep -q 'ProgressButton("+20"' "$root/src/ProjectEditor.cpp"
grep -q 'std::clamp' "$root/src/ProjectEditor.cpp"
grep -q 'SettingsWindow::QuitRequested' "$root/src/SettingsWindow.cpp"
grep -q 'window->SetSettings' "$root/src/MichiApp.cpp"

echo "Michi static checks passed"
